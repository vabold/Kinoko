#include "KartCollide.hh"

#include "game/kart/CollisionGroup.hh"
#include "game/kart/KartAction.hh"
#include "game/kart/KartBody.hh"
#include "game/kart/KartDynamics.hh"
#include "game/kart/KartHalfPipe.hh"
#include "game/kart/KartMove.hh"
#include "game/kart/KartPhysics.hh"
#include "game/kart/KartState.hh"

#include "game/field/CollisionDirector.hh"
#include "game/field/CollisionInfo.hh"
#include "game/field/CourseColMgr.hh"
#include "game/field/ObjectCollisionKart.hh"
#include "game/field/ObjectDirector.hh"
#include "game/field/obj/ObjectCollidable.hh"

namespace Kinoko::Kart {

/// @addr{0x8056E56C}
/// @brief Constructor
/// @details Initializes @ref m_boundingRadius to `100.0f` and zeroes all @ref m_surfaceFlags.
KartCollide::KartCollide() {
    m_boundingRadius = 100.0f;
    m_surfaceFlags.makeAllZero();
}

/// @addr{0x80573FF0}
/// @brief Default virtual destructor
KartCollide::~KartCollide() = default;

/// @addr{0x8056E624}
/// @brief Initializes the collision state for the kart
/// @details Initializes @ref m_pullPath via @ref KartPullPath::init(). Calls @ref
/// calcBoundingRadius(). Initializes all collision-related members to zero.
void KartCollide::init() {
    m_pullPath.init();
    calcBoundingRadius();
    m_floorMomentScalar = 0.8f;
    m_surfaceFlags.makeAllZero();
    m_respawnTimer = 0;
    m_solidOobTimer = 0;
    m_shrinkTimer = 0;
    m_smoothedBack = 0.0f;
    m_sumFloorBottomHeight = 0.0f;
    m_sumSoftwallBottomHeight = 0.0f;
    m_numFloorOnlyCollisions = 0;
    m_numSoftWallCollisions = 0;
    m_poleAngVelTimer = 0;
    m_poleYaw = 0.0f;
    m_colPerpendicularity = 0.0f;
}

/// @addr{0x805730D4}
/// @brief Updates the last position for each hitbox in the kart's collision group
/// @details For each hitbox, calls @ref Hitbox::setLastPos() to update its last position.
void KartCollide::setHitboxLastPos() {
    CollisionGroup *hitboxGroup = physics()->hitboxGroup();
    for (u16 idx = 0; idx < hitboxGroup->hitboxCount(); ++idx) {
        hitboxGroup->hitbox(idx).setLastPos(scale(), pose());
    }
}

/// @addr{0x80572C20}
/// @brief Handles collisions for the kart's body and responds accordingly
/// @details Evaluates kart body collisions via @ref calcBodyCollision() and updates the kart's @ref
/// CollisionData state accordingly. Applies the necessary external velocity and rotation due to
/// floor and wall collisions via @ref calcRebound().
void KartCollide::findCollision() {
    bool wasHalfPipe = status().onBit(eStatus::EndHalfPipe, eStatus::ActionMidZipper);
    const EGG::Quatf &rot = wasHalfPipe ? mainRot() : fullRot();
    calcBodyCollision(move()->totalScale(), body()->sinkDepth(), rot, scale());

    auto &colData = collisionData();
    bool existingWallCollision = colData.bWall || colData.bWall3;
    bool newWallCollision =
            m_surfaceFlags.onBit(eSurfaceFlags::ObjectWall, eSurfaceFlags::ObjectWall3);
    if (existingWallCollision || newWallCollision) {
        if (!existingWallCollision) {
            colData.wallNrm = m_totalReactionWallNrm;
            if (m_surfaceFlags.onBit(eSurfaceFlags::ObjectWall)) {
                colData.bWall = true;
            } else if (m_surfaceFlags.onBit(eSurfaceFlags::ObjectWall3)) {
                colData.bWall3 = true;
            }
        } else if (newWallCollision) {
            colData.wallNrm += m_totalReactionWallNrm;
            if (m_surfaceFlags.onBit(eSurfaceFlags::ObjectWall)) {
                colData.bWall = true;
            } else if (m_surfaceFlags.onBit(eSurfaceFlags::ObjectWall3)) {
                colData.bWall3 = true;
            }
        }

        colData.wallNrm.normalise();
    }

    calcRebound();
}

/// @addr{0x80572F4C}
/// @brief Calculates the rebound effect for collisions with floors and walls
/// @details While on a zipper or half-pipe or boosting, the kart will not rebound. Otherwise,
/// applies an additional rebound effect when colliding with walls. If the kart has been in the air
/// for more than 20 frames and is falling fast, then the relative X and Z position of the collision
/// will be reset to 0.
void KartCollide::calcRebound() {
    f32 reboundVelAdd;

    auto &status = KartObjectProxy::status();

    if (isPostRespawn() ||
            status.onBit(eStatus::Boost, eStatus::OverZipper, eStatus::ZipperInvisibleWall,
                    eStatus::NoSparkInvisibleWall, eStatus::HalfPipeRamp)) {
        reboundVelAdd = 0.0f;
    } else {
        reboundVelAdd = 0.05f;
    }

    bool resetXZ = reboundVelAdd > 0.0f && status.onBit(eStatus::AirtimeOver20) &&
            dynamics()->velocity().y < -50.0f;

    applyRebound(status.onBit(eStatus::InAction) ? 0.3f : 0.01f, reboundVelAdd, resetXZ,
            status.offBit(eStatus::JumpPadDisableYsusForce));
}

/// @addr{0x80571634}
/// @brief Calculates the effect the colliding floor has on the kart
/// @details Calls @ref calcLeanCollision() to check for @ref Field::KCLMask::NON_DIRECTIONAL
/// collisions. If the player has been colliding with @ref eSurfaceFlags::SolidOOB for 3 or more
/// frames and is not also colliding with a @ref eSurfaceFlags::Wall, then triggers the
/// out-of-bounds via @ref activateOob(). Next, calls @ref calcLeanCollision() again, this time
/// checking for @ref Field::KCLMask::DIRECTIONAL collisions. Increments or resets @ref
/// m_solidOobTimer based on whether the kart is colliding with @ref eSurfaceFlags::SolidOOB.
/// Performs a @ref Field::KColType::FallBoundary check if the vehicle is colliding with a wall in
/// order to handle fall boundaries that may be placed directly behind walls. If a fall boundary
/// collision is detected, it calls @ref calcFallBoundary() to handle it.
void KartCollide::calcFloorEffect() {
    m_sumFloorBottomHeight = 0.0f;
    m_surfaceFlags.resetBit(eSurfaceFlags::Wall, eSurfaceFlags::SolidOOB, eSurfaceFlags::BoostRamp,
            eSurfaceFlags::Offroad, eSurfaceFlags::Trickable, eSurfaceFlags::NotTrickable,
            eSurfaceFlags::EndHalfPipe);
    m_sumSoftwallBottomHeight = 0.0f;
    m_numFloorOnlyCollisions = 0;
    m_numSoftWallCollisions = 0;

    Field::KCLTypeMask mask;
    calcLeanCollision(&mask, pos(), false);

    auto *colDir = Field::CollisionDirector::Instance();

    if (m_solidOobTimer >= 3 && m_surfaceFlags.onBit(eSurfaceFlags::SolidOOB) &&
            m_surfaceFlags.offBit(eSurfaceFlags::Wall)) {
        activateOob(true, &mask, false, false);
    }

    mask.makeAllZero();
    calcLeanCollision(&mask, pos(), true);

    m_solidOobTimer =
            m_surfaceFlags.onBit(eSurfaceFlags::SolidOOB) ? std::min(3, m_solidOobTimer + 1) : 0;

    if (status().onBit(eStatus::Wall3Collision, eStatus::WallCollision)) {
        Field::KCLTypeMask maskOut;

        if (colDir->checkSphereCachedPartialPush(m_boundingRadius, pos(), EGG::Vector3f::inf,
                    Field::KCLTypeMask(Field::KColType::FallBoundary), nullptr, &maskOut, 0)) {
            calcFallBoundary(&maskOut, true);
        }
    }
}

/// @addr{0x8056F510}
/// @brief Checks for collisions with triggers and processes them accordingly
/// @param mask The collision type mask from the preceding collision check
/// @details Checks for both fall boundary OOBs (via @ref calcFallBoundary()) and cannon entries
/// (via @ref processCannon()). If the kart is colliding with an effect trigger
/// (@ref Field::KColType::EffectTrigger) having variant `4` (representing half-pipe cancellations),
/// ends the half-pipe state by calling @ref KartHalfPipe::end(), resetting the @ref
/// eStatus::EndHalfPipe @ref Status flag, and clearing the @ref eSurfaceFlags::EndHalfPipe bit in
/// @ref m_surfaceFlags.
void KartCollide::calcTriggers(Field::KCLTypeMask *mask) {
    calcFallBoundary(mask, false);
    processCannon();

    if (mask->onBit(Field::KColType::EffectTrigger)) {
        auto *colDir = Field::CollisionDirector::Instance();
        const auto *entry = colDir->findClosestCollisionEntry(
                Field::KCLTypeMask(Field::KColType::EffectTrigger));
        if (entry && entry->variant() == 4) {
            halfPipe()->end(true);
            status().setBit(eStatus::EndHalfPipe);
            m_surfaceFlags.setBit(eSurfaceFlags::EndHalfPipe);
        }
    }
}

/// @addr{0x80571D98}
/// @brief Checks for collisions with fall boundaries and activates OOB if necessary
/// @param mask The collision type mask from the preceding collision check
/// @param shortBoundary If `true`, the function will only check for short fall boundaries
/// @details If the @ref Field::KColType::FallBoundary bit of `maskOut` is set and either
/// `shortBoundary` is `false` or the closest fall boundary entry has variant `7` (which represents
/// a short fall), the function will activate the out-of-bounds state by calling @ref activateOob().
void KartCollide::calcFallBoundary(Field::KCLTypeMask *mask, bool shortBoundary) {
    if (mask->offBit(Field::KColType::FallBoundary)) {
        return;
    }

    if (shortBoundary) {
        auto *colDir = Field::CollisionDirector::Instance();
        const auto *entry = colDir->findClosestCollisionEntry(
                Field::KCLTypeMask(Field::KColType::FallBoundary));
        if (!entry || entry->variant() != 7) {
            return;
        }
    }

    activateOob(false, mask, false, false);
}

/// @addr{0x80573ED4}
/// @brief Checks if the kart is out of bounds and handles respawn and shrinking
/// @details If the kart's Y-position is negative, unconditionally triggers a respawn. If the kart
/// is in the @ref eStatus::BeforeRespawn state, decrements @ref m_respawnTimer and respawns the
/// player when it reaches 0. Also decrements @ref m_shrinkTimer if it is greater than 0.
void KartCollide::calcBeforeRespawnAndShrink() {
    if (pos().y < 0.0f) {
        activateOob(true, nullptr, false, false);
    }

    auto &status = KartObjectProxy::status();

    if (status.onBit(eStatus::BeforeRespawn)) {
        if (--m_respawnTimer > 0) {
            return;
        }

        status.resetBit(eStatus::BeforeRespawn);
        m_respawnTimer = 0;
        move()->triggerRespawn();
    }

    m_shrinkTimer = std::max(0, m_shrinkTimer - 1);
}

/// @addr{0x80573B00}
/// @brief Activates the out-of-bounds state for the kart and sets the respawn timer
/// @param detachCamera Whether the camera should continue to follow the player or detach (unused)
/// @param mask The collision type mask from the preceding collision check (unused)
/// @param somethingCPU Unknown (unused)
/// @param somethingBullet Unknown (unused)
/// @details If the kart is already in the @ref eStatus::BeforeRespawn state, this function early
/// returns. Otherwise, calls @ref KartMove::initOob(), sets @ref m_respawnTimer to `130`, and sets
/// the @ref eStatus::BeforeRespawn bit in the kart's @ref Status.
void KartCollide::activateOob(bool /*detachCamera*/, Field::KCLTypeMask * /*mask*/,
        bool /*somethingCPU*/, bool /*somethingBullet*/) {
    constexpr s16 RESPAWN_TIME = 130;

    auto &status = KartObjectProxy::status();

    if (status.onBit(eStatus::BeforeRespawn)) {
        return;
    }

    move()->initOob();

    m_respawnTimer = RESPAWN_TIME;
    status.setBit(eStatus::BeforeRespawn);
}

/// @addr{0x805B6F4C}
/// @brief Checks wheel hitbox collision and stores position/velocity info
/// @param wheelIdx Index of the wheel (unused)
/// @param hitboxGroup The wheel's collision information
/// @param colVel The wheel's velocity. In the base game, it is always \f$\vec{v} = \begin{bmatrix}
/// 0 \\ -13 \\ 0 \end{bmatrix}\f$
/// @param center The wheel's position
/// @param radius The wheel's size
/// @details Sets the @ref BSP::Hitbox radius to the provided `radius` and the wheel's @ref Hitbox
/// world position to the provided `center`. Performs a collision check against
/// @ref Field::KCLMask::VEHICLE_COLLIDABLE. If no collision occurred, the `hitboxGroup`'s collision
/// data will have its @ref CollisionData::speedFactor and @ref CollisionData::rotFactor reset to
/// `1.0f` and the function early returns.
///
/// If a collision occurred, then the collision data has its @ref CollisionData::tangentOff set to
/// the collision's tangent offset. If a no-bounce wall collision occurred, the tangent offset from
/// the no-bounce wall is added to @ref CollisionData::tangentOff, the wall's face normal is saved
/// to @ref CollisionData::noBounceWallNrm, and @ref CollisionData::bSoftWall is set to `true`. If
/// the collision involved @ref Field::KCLMask::FLOOR, then @ref CollisionData::bFloor is set to
/// `true` and the floor's normal is stored in @ref CollisionData::floorNrm. Computes the relative
/// position between the kart and the wheel's hitbox and stores it to @ref CollisionData::relPos.
/// The wheel's velocity is stored in @ref CollisionData::vel. If the collision involved a moving
/// road, then @ref CollisionData::bHasRoadVel is set to `true` and the moving road's velocity is
/// stored in @ref CollisionData::roadVelocity. Calls @ref processWheel() to handle moving water and
/// floor effects.
void KartCollide::calcWheelCollision(u16 /*wheelIdx*/, CollisionGroup *hitboxGroup,
        const EGG::Vector3f &colVel, const EGG::Vector3f &center, f32 radius) {
    Hitbox &hitbox = hitboxGroup->hitbox(0);
    BSP::Hitbox *bspHitbox = const_cast<BSP::Hitbox *>(hitbox.bspHitbox());
    bspHitbox->radius = radius;
    hitboxGroup->resetCollision();
    hitbox.setWorldPos(center);

    Field::CollisionInfo colInfo;
    colInfo.bbox.setZero();
    Field::KCLTypeMask mask;
    Field::CourseColMgr::NoBounceWallColInfo noBounceWallInfo;
    Field::CourseColMgr::Instance()->setNoBounceWallInfo(&noBounceWallInfo);

    bool collided = Field::CollisionDirector::Instance()->checkSphereCachedFullPush(hitbox.radius(),
            hitbox.worldPos(), hitbox.lastPos(), Field::KCLMask::VEHICLE_COLLIDABLE, &colInfo,
            &mask, 0);

    CollisionData &colData = hitboxGroup->collisionData();

    if (!collided) {
        colData.speedFactor = 1.0f;
        colData.rotFactor = 1.0f;
        return;
    }

    colData.tangentOff = colInfo.tangentOff;

    if (noBounceWallInfo.dist > std::numeric_limits<f32>::min()) {
        colData.tangentOff += noBounceWallInfo.tangentOff;
        colData.noBounceWallNrm = noBounceWallInfo.fnrm;
        colData.bSoftWall = true;
    }

    if (mask.on(Field::KCLMask::FLOOR)) {
        colData.bFloor = true;
        colData.floorNrm = colInfo.floorNrm;
    }

    colData.relPos = hitbox.worldPos() - pos();
    colData.vel = colVel;

    if (colInfo.movingFloorDist > -std::numeric_limits<f32>::min()) {
        colData.bHasRoadVel = true;
        colData.roadVelocity = colInfo.roadVelocity;
    }

    processWheel(colData, hitbox, mask);
}

/// @addr{0x8056E70C}
/// @brief Calculates the bounding radius for the kart based off the collision group's bounding
/// radius and the kart's current hitbox scale.
/// @details Sets @ref m_boundingRadius equal to the collision group's @ref
/// CollisionGroup::m_boundingRadius times the kart's @ref KartMove::m_hitboxScale.
void KartCollide::calcBoundingRadius() {
    m_boundingRadius = collisionGroup()->boundingRadius() * move()->hitboxScale();
}

/// @addr{0x80571F10}
/// @brief Checks for collisions with objects and applies the appropriate response
/// @details For each object collision, runs the appropriate collision handler function. Based off
/// the returned @ref Action type, either applies shrinking via @ref KartMove::activateShrink() or
/// induces movement away from the object while starting an action via @ref KartAction::start().
void KartCollide::calcObjectCollision() {
    constexpr f32 COS_PI_OVER_4 = 0.707f;
    constexpr s32 DUMMY_POLE_ANG_VEL_FRAMES = 3;
    constexpr f32 DUMMY_POLE_ANG_VEL = 0.005f;
    constexpr s32 SHRINK_DURATION = 60;

    m_totalReactionWallNrm = EGG::Vector3f::zero;
    m_surfaceFlags.resetBit(eSurfaceFlags::ObjectWall, eSurfaceFlags::ObjectWall3);

    auto *objColKart = objectCollisionKart();
    size_t collisionCount = objColKart->checkCollision(pose(), velocity());

    const auto *objectDirector = Field::ObjectDirector::Instance();

    for (size_t i = 0; i < collisionCount; ++i) {
        Reaction reaction = objectDirector->reaction(i);
        if (reaction != Reaction::None && reaction != Reaction::UNK_7) {
            size_t handlerIdx = static_cast<std::underlying_type_t<Reaction>>(reaction);
            Action newAction = (this->*OBJECT_COLLISION_HANDLERS[handlerIdx])(i);

            if (reaction == Reaction::SpinShrink && (m_shrinkTimer == 0)) {
                m_shrinkTimer = SHRINK_DURATION;
                move()->activateShrink();
                move()->applyForce(30.0f, objColKart->GetHitDirection(i), false);
            } else if (reaction != Reaction::SmallBump && reaction != Reaction::BigBump) {
                const EGG::Vector3f &hitDepth = objectDirector->hitDepth(i);
                m_tangentOff += hitDepth;
                m_movement += hitDepth;

                if (newAction != Action::None) {
                    action()->setHitDepth(objectDirector->hitDepth(i));
                    action()->start(newAction);
                }
            }
        }

        if (objectDirector->collidingObject(i)->id() == Field::ObjectId::DummyPole) {
            EGG::Vector3f hitDirection = objectCollisionKart()->GetHitDirection(i);
            const EGG::Vector3f &lastDir = move()->lastDir();

            if (lastDir.dot(hitDirection) < -COS_PI_OVER_4) {
                EGG::Vector3f angVel = hitDirection.cross(lastDir);
                f32 sign = angVel.y > 0.0f ? -1.0f : 1.0f;

                m_poleAngVelTimer = DUMMY_POLE_ANG_VEL_FRAMES;
                m_poleYaw = DUMMY_POLE_ANG_VEL * sign;
            }
        }
    }

    calcPoleTimer();
}

/// @addr{0x805B7928}
/// @brief Applies external and angular velocity based on the collision with the floor
/// @param down Always 0.1f
/// @param rate Downward velocity? Related to suspension stiffness
/// @param hitboxGroup The wheel's hitbox and collision info
/// @param forward Current world facing direction of the kart
/// @param nextDir Updated facing direction of the kart
/// @param speed Tire speed
/// @param shouldApplyVelXZ Whether the floor moment affects the kart's XZ external velocity
/// @param shouldApplyVelY Whether the floor moment affects the kart's Y external velocity
/// @param shouldApplyAngVel Whether the floor moment affects the kart's angular velocity
/// @details If the wheel is moving away from the floor, then this function early returns. Builds an
/// inverse inertia tensor and uses it to compute the impulse magnitude required to cancel the
/// velocity of the wheel colliding into the floor. Rejects the wheel's velocity onto the floor's
/// tangent plane, scales it by impulse magnitude and the provided `speed`, and splits it into
/// forward and sideways components. The components' magnitude is clamped by `down` and `rate`
/// respectively. These components are then recombined and and added to the kart's @ref
/// KartDynamics::m_extVel. If `shouldApplyAngVel` is `true`, then also computes torque and adds it
/// to @ref KartDynamics::m_angVel0.
void KartCollide::applySomeFloorMoment(f32 down, f32 rate, CollisionGroup *hitboxGroup,
        const EGG::Vector3f &forward, const EGG::Vector3f &nextDir, const EGG::Vector3f &speed,
        bool shouldApplyVelXZ, bool shouldApplyVelY, bool shouldApplyAngVel) {
    CollisionData &colData = hitboxGroup->collisionData();
    if (!colData.bFloor) {
        return;
    }

    f32 velDotFloorNrm = colData.vel.dot(colData.floorNrm);

    if (velDotFloorNrm >= 0.0f) {
        return;
    }

    EGG::Vector3f crossVec = colData.relPos.cross(colData.floorNrm);
    crossVec = m_worldInvInertiaTensor.multVector(crossVec);
    crossVec = crossVec.cross(colData.relPos);

    f32 scalar = -velDotFloorNrm / (1.0f + colData.floorNrm.dot(crossVec));
    EGG::Vector3f negSpeed = -speed;
    crossVec = colData.floorNrm.cross(negSpeed);
    crossVec = crossVec.cross(colData.floorNrm);

    if (std::numeric_limits<f32>::epsilon() >= crossVec.squaredLength()) {
        return;
    }

    crossVec.normalise();
    f32 speedDot = std::min(0.0f, speed.dot(crossVec));
    crossVec *= ((scalar * speedDot) / velDotFloorNrm);

    auto [proj, rej] = crossVec.projAndRej(forward);

    f32 projNorm = proj.length();
    f32 rejNorm = rej.length();
    f32 projNorm_ = projNorm;
    f32 rejNorm_ = rejNorm;

    f32 dVar7 = down * EGG::Mathf::abs(scalar);
    if (dVar7 < EGG::Mathf::abs(projNorm)) {
        projNorm_ = dVar7;
        if (projNorm < 0.0f) {
            projNorm_ = -down * EGG::Mathf::abs(scalar);
        }
    }

    f32 dVar5 = rate * EGG::Mathf::abs(scalar);
    if (EGG::Mathf::abs(rejNorm) > dVar5) {
        rejNorm_ = dVar5;
        if (rejNorm < 0.0f) {
            rejNorm_ = -rate * EGG::Mathf::abs(scalar);
        }
    }

    // OPT: Reuse the lengths computed above rather than recomputing them in normalise(). This saves
    // 2 square root calls.
    if (proj.squaredLength() > std::numeric_limits<f32>::epsilon()) {
        proj *= 1.0f / projNorm;
    }

    if (rej.squaredLength() > std::numeric_limits<f32>::epsilon()) {
        rej *= 1.0f / rejNorm;
    }

    proj *= projNorm_;
    rej *= rejNorm_;

    EGG::Vector3f projRejSum = proj + rej;
    EGG::Vector3f projRejSumOrig = projRejSum;

    if (!shouldApplyVelXZ) {
        projRejSum.x = 0.0f;
        projRejSum.z = 0.0f;
    }
    if (!shouldApplyVelY) {
        projRejSum.y = 0.0f;
    }

    projRejSum = projRejSum.rej(nextDir);

    dynamics()->setExtVel(extVel() + projRejSum);

    if (shouldApplyAngVel) {
        EGG::Vector3f rotation = colData.relPos.cross(projRejSumOrig);
        EGG::Vector3f rotation2 =
                mainRot().rotateVectorInv(m_worldInvInertiaTensor.multVector(rotation));

        EGG::Vector3f angVel = rotation2;
        angVel.y = 0.0f;
        if (!shouldApplyVelXZ) {
            angVel.x = 0.0f;
        }
        dynamics()->setAngVel0(dynamics()->angVel0() + angVel);
    }
}

/// @addr{0x805713FC}
/// @brief Calculates the scalar used to affect the kart's floor alignment
/// @details If in a rotating action, the scalar is set to its minimum value of `0.01f`. Otherwise,
/// it is incremented by `0.01f` up to a maximum of `0.8f`.
void KartCollide::calcFloorMomentScalar() {
    m_floorMomentScalar = status().onBit(eStatus::InAction) &&
                    action()->flags().onBit(KartAction::eFlags::Rotating) ?
            0.01f :
            std::min(m_floorMomentScalar + 0.01f, 0.8f);
}

/// @addr{0x805713D8}
/// @brief Sets the floor moment scalar to a small value
/// @details This function reduces the influence of the floor moment on the kart's movement by
/// setting @ref m_floorMomentScalar to `0.01f`.
void KartCollide::applyWeakFloorMomentScalar() {
    m_floorMomentScalar = 0.01f;
}

/// @addr{0x805B78D0}
/// @brief Sets the floor collision information in a @ref CollisionData struct
/// @param colData The @ref CollisionData struct to set
/// @param relPos The position of the colliding hitbox relative to the kart's position
/// @param vel The velocity of the kart at the time of collision
/// @param floorNrm The normal of the colliding floor KCL
void KartCollide::SetFloorColInfo(CollisionData &colData, const EGG::Vector3f &relPos,
        const EGG::Vector3f &vel, const EGG::Vector3f &floorNrm) {
    colData.relPos = relPos;
    colData.vel = vel;
    colData.floorNrm = floorNrm;
    colData.bFloor = true;
}

/* ================================ *
 *     OBJECT COLLISION HANDLERS
 * ================================ */

/// @addr{0x8056E564}
/// @brief Handles the case where a kart collides with an object that has no reaction
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::None
Action KartCollide::handleReactNone(size_t /*idx*/) {
    return Action::None;
}

/// @addr{0x8057363C}
/// @brief Adds the wall's hit direction to the total wall normal
/// @param idx The index of the wall collision in @ref Field::ObjectDirector::m_hitDepths
/// @return @ref Action::None
/// @details Adds the collision's hit depth to @ref m_totalReactionWallNrm and sets @ref
/// eSurfaceFlags::ObjectWall in @ref m_surfaceFlags.
Action KartCollide::handleReactWall(size_t idx) {
    m_totalReactionWallNrm += Field::ObjectCollisionKart::GetHitDirection(idx);
    m_surfaceFlags.setBit(eSurfaceFlags::ObjectWall);

    return Action::None;
}

/// @addr{0x805733CC}
/// @brief Maps @ref Reaction::SpinOnce to @ref Action::SpinOnce
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::SpinOnce
Action KartCollide::handleReactSpinOnce(size_t /*idx*/) {
    return Action::SpinOnce;
}

/// @addr{0x805733D4}
/// @brief Maps @ref Reaction::SpinTwice to @ref Action::SpinTwice
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::SpinTwice
Action KartCollide::handleReactSpinTwice(size_t /*idx*/) {
    return Action::SpinTwice;
}

/// @addr{0x805735AC}
/// @brief Maps @ref Reaction::FireSpin to @ref Action::FireSpin
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::FireSpin
Action KartCollide::handleReactFireSpin(size_t /*idx*/) {
    return Action::FireSpin;
}

/// @addr{0x805733C4}
/// @brief Maps @ref Reaction::SmallLaunch to @ref Action::ForwardLaunch
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::ForwardLaunch
Action KartCollide::handleReactSmallLaunch(size_t /*idx*/) {
    return Action::ForwardLaunch;
}

/// @addr{0x805733DC}
/// @brief Maps @ref Reaction::LaunchAwayFlipOnce to @ref Action::AwayFlipOnce
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::AwayFlipOnce
Action KartCollide::handleReactLaunchAwayFlipOnce(size_t /*idx*/) {
    return Action::AwayFlipOnce;
}

/// @addr{0x8057353C}
/// @brief Maps @ref Reaction::LaunchSpinLoseItem to @ref Action::LaunchSpinLoseItem
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::LaunchSpinLoseItem
Action KartCollide::handleReactLaunchSpinLoseItem(size_t /*idx*/) {
    return Action::LaunchSpinLoseItem;
}

/// @addr{0x805733EC}
/// @brief Maps @ref Reaction::LaunchAwayFlipTwice to @ref Action::AwayFlipTwice
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::AwayFlipTwice
Action KartCollide::handleReactLaunchAwayFlipTwice(size_t /*idx*/) {
    return Action::AwayFlipTwice;
}

/// @addr{0x805735B4}
/// @brief Maps @ref Reaction::LongCrushLoseItem to @ref Action::LongCrushLoseItem
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::LongCrushLoseItem
Action KartCollide::handleReactLongCrushLoseItem(size_t /*idx*/) {
    return Action::LongCrushLoseItem;
}

/// @addr{0x805737B8}
/// @brief Applies a small force to the kart away from the colliding object
/// @param idx The index of the wall collision in @ref Field::ObjectDirector::m_hitDepths
/// @return @ref Action::None
/// @details Applies the collision's hit depth as a `30.0f` unit force on the kart via @ref
/// KartMove::applyForce().
Action KartCollide::handleReactSmallBump(size_t idx) {
    move()->applyForce(30.0f, objectCollisionKart()->GetHitDirection(idx), false);
    return Action::None;
}

/// @addr{0x805735BC}
/// @brief Maps @ref Reaction::SpinShrink to @ref Action::SpinShrink if no cooldown
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::SpinShrink if `@ref m_shrinkTimer <= 0`, otherwise @ref Action::None
Action KartCollide::handleReactSpinShrink(size_t /*idx*/) {
    return m_shrinkTimer <= 0 ? Action::SpinShrink : Action::None;
}

/// @addr{0x805733E4}
/// @brief Maps @ref Reaction::HighLaunchLoseItem to @ref Action::HighLaunchLoseItem
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::HighLaunchLoseItem
Action KartCollide::handleReactHighLaunchLoseItem(size_t /*idx*/) {
    return Action::HighLaunchLoseItem;
}

/// @addr{0x80573754}
/// @brief Reduces the kart's speed by 18% due to a weak wall collision
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::None
/// @details Multiplies the kart's current speed by `0.82f` and applies it via @ref
/// KartMove::setSpeed().
Action KartCollide::handleReactWeakWall(size_t /*idx*/) {
    constexpr f32 WEAK_WALL_SPEED_SCALAR = 0.82f;

    move()->setSpeed(speed() * WEAK_WALL_SPEED_SCALAR);
    return Action::None;
}

/// @addr{0x80573790}
/// @brief Sets the appropriate status bits to reflect colliding with offroad KCL
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::None
/// @details Sets @ref eStatus::CollidingOffroad in the kart's @ref Status and sets @ref
/// eSurfaceFlags::Offroad in @ref m_surfaceFlags.
Action KartCollide::handleReactOffroad(size_t /*idx*/) {
    status().setBit(eStatus::CollidingOffroad);
    m_surfaceFlags.setBit(eSurfaceFlags::Offroad);
    return Action::None;
}

/// @addr{0x805733F4}
/// @brief Maps @ref Reaction::Sideways to @ref Action::Sideways
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::Sideways
/// @details Also sets the action velocity to the colliding object's velocity vector.
Action KartCollide::handleReactSideways(size_t idx) {
    action()->setVelocity(objectCollisionKart()->translation(idx));
    return Action::Sideways;
}

/// @addr{0x805736C8}
/// @brief Adds the wall's hit direction to the total wall normal
/// @param idx The index of the wall collision in @ref Field::ObjectDirector::m_hitDepths
/// @return @ref Action::None
/// @details Updates @ref m_totalReactionWallNrm with the hit direction and sets @ref
/// eSurfaceFlags::ObjectWall3 in @ref m_surfaceFlags.
Action KartCollide::handleReactWall3(size_t idx) {
    m_totalReactionWallNrm += Field::ObjectCollisionKart::GetHitDirection(idx);
    m_surfaceFlags.setBit(eSurfaceFlags::ObjectWall3);

    return Action::None;
}

/// @addr{0x80573A2C}
/// @brief Models an elastic collision by applying force to the kart away from the colliding object
/// @param idx The index of the collision in the @ref Field::ObjectDirector array of collisions
/// @return @ref Action::None
/// @details Applys a force to the kart away from the colliding object based on the hit direction
/// and the kart's orientation. The magnitude of the force is capped at `70.0f` and is scaled down
/// based on the angle between the hit direction and the kart's forward axis.
Action KartCollide::handleReactRubberWall(size_t idx) {
    constexpr f32 BASE_DIR_FORCE_SCALAR = 0.95f;
    constexpr f32 DIR_FORCE_SCALAR = 0.050000012f;
    constexpr f32 MAX_FORCE = 70.0f;

    const EGG::Vector3f &hitDir = Field::ObjectCollisionKart::GetHitDirection(idx);
    const EGG::Vector3f &zAxis = componentZAxis();

    f32 force = BASE_DIR_FORCE_SCALAR + DIR_FORCE_SCALAR * EGG::Mathf::abs(hitDir.dot(zAxis));
    move()->applyForce(MAX_FORCE * force, hitDir, true);

    return Action::None;
}

/// @addr{0x805735EC}
/// @brief Handles the case where a kart collides with an untrickable jump pad
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::None
/// @details Sets the pad type to @ref KartMove::ePadType::JumpPad via @ref
/// KartMove::setPadType() and the jump pad variant to 0 via @ref
/// KartState::setJumpPadVariant().
Action KartCollide::handleReactUntrickableJumpPad(size_t /*idx*/) {
    move()->setPadType(KartMove::PadType(KartMove::ePadType::JumpPad));
    state()->setJumpPadVariant(0);

    return Action::None;
}

/// @addr{0x805735D4}
/// @brief Maps @ref Reaction::ShortCrushLoseItem to @ref Action::ShortCrushLoseItem
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::ShortCrushLoseItem
Action KartCollide::handleReactShortCrushLoseItem(size_t /*idx*/) {
    return Action::ShortCrushLoseItem;
}

/// @addr{0x805735DC}
/// @brief Maps @ref Reaction::CrushRespawn to @ref Action::CrushRespawn
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::CrushRespawn
Action KartCollide::handleReactCrushRespawn(size_t /*idx*/) {
    return Action::CrushRespawn;
}

/// @addr{0x805735E4}
/// @brief Maps @ref Reaction::ExplosionLoseItem to @ref Action::ExplosionLoseItem
/// @param idx The index of the colliding object in the @ref Field::ObjectDirector's array of
/// colliding objects
/// @return @ref Action::ExplosionLoseItem
Action KartCollide::handleReactExplosionLoseItem(size_t /*idx*/) {
    return Action::ExplosionLoseItem;
}

/// @addr{0x805B72B8}
/// @brief Affects velocity and rotation when colliding with floors and walls
/// @param reboundScalar The scalar to apply to the rebound effect
/// @param reboundVelAmt The velocity to add to the velocity from the kart's @ref CollisionData
/// @param lockXZ If true, the relative X and Z position of the collision will be set to 0
/// @param addExtVelY Gates whether the vertical component of rebound actually gets applied to the
/// kart's external velocity
/// @details Every frame, this function checks the player's position relative to the floor and wall
/// collision and applies external velocity and angular velocity.
void KartCollide::applyRebound(f32 reboundScalar, f32 reboundVelAmt, bool lockXZ, bool addExtVelY) {
    const auto &colData = collisionData();

    if (!colData.bFloor && !colData.bWall && !colData.bWall3) {
        return;
    }

    EGG::Vector3f colDir = colData.floorNrm + colData.wallNrm;
    colDir.normalise();

    f32 normalVel = colData.vel.dot(colDir);
    if (normalVel >= 0.0f) {
        return;
    }

    EGG::Matrix34f rtMat;
    rtMat.makeQ(mainRot());
    rtMat = rtMat.multiplyTo(dynamics()->invInertiaTensor()).multiplyTo(rtMat.transpose());

    EGG::Vector3f relPos = colData.relPos;
    if (lockXZ) {
        relPos.x = 0.0f;
        relPos.z = 0.0f;
    }

    EGG::Vector3f torque = rtMat.multVector33(relPos.cross(colDir));
    f32 normalImpulse =
            (-normalVel * (1.0f + reboundVelAmt)) / (1.0f + colDir.dot(torque.cross(relPos)));

    EGG::Vector3f tanDir = colDir.cross(-colData.vel).cross(colDir);
    tanDir.normalise();

    f32 maxTanImpulse = reboundScalar * EGG::Mathf::abs(normalImpulse);
    f32 tanImpulse = (normalImpulse * colData.vel.dot(tanDir)) / normalVel;

    f32 clampedTanImpulse = tanImpulse;
    if (maxTanImpulse < EGG::Mathf::abs(tanImpulse)) {
        clampedTanImpulse = maxTanImpulse;
        if (tanImpulse < 0.0f) {
            clampedTanImpulse = -reboundScalar * EGG::Mathf::abs(normalImpulse);
        }
    }

    EGG::Vector3f impulse = normalImpulse * colDir + clampedTanImpulse * tanDir;

    f32 impulseY = impulse.y;
    if (!addExtVelY) {
        impulseY = 0.0f;
    } else if (colData.bFloor) {
        f32 velY = intVel().y;
        if (velY > 0.0f) {
            velY += extVel().y;
            if (velY < 0.0f) {
                EGG::Vector3f newExtVel = extVel();
                newExtVel.y = velY;
                dynamics()->setExtVel(newExtVel);
            }
        }
    }

    f32 prevExtVelY = extVel().y;
    EGG::Vector3f extVelAdd = impulse;
    extVelAdd.y = impulseY;
    dynamics()->setExtVel(extVel() + extVelAdd);

    if (prevExtVelY < 0.0f && extVel().y > 0.0f && extVel().y < 10.0f) {
        EGG::Vector3f extVelNoY = extVel();
        extVelNoY.y = 0.0f;
        dynamics()->setExtVel(extVelNoY);
    }

    EGG::Vector3f worldAngVelDelta = rtMat.multVector33(relPos.cross(impulse));
    EGG::Vector3f localAngVelDelta = mainRot().rotateVectorInv(worldAngVelDelta);
    localAngVelDelta.y = 0.0f;
    dynamics()->setAngVel0(dynamics()->angVel0() + localAngVelDelta);
}

/// @addr{0x805B6724}
/// @brief Checks and acts on collision for each kart hitbox
/// @param totalScale Overall scale of the vehicle (only affected by shrinking)
/// @param sinkDepth The depth of the kart's body into the ground
/// @param rot The rotation of the kart's body
/// @param scale Per-axis scale of the kart's body
/// @details For each kart hitbox, updates the hitbox's position and orientation and performs a
/// collision check against @ref Field::KCLMask::BODY_COLLIDABLE (or @ref
/// Field::KCLMask::BODY_WALLS_ONLY_COLLIDABLE if the @ref BSP::Hitbox specifies walls only). If a
/// collision is detected, then the collision info is accumulated via @ref
/// accumulateBodyCollision(), moving road velocity (if present) is saved to the kart's
/// @ref CollisionGroup::m_collisionData, and @ref processBody() is called to handle the collision
/// response. Finally, if any hitbox had a collision, then calls @ref applyBodyCollision() to
/// finalize the collision response.
void KartCollide::calcBodyCollision(f32 totalScale, f32 sinkDepth, const EGG::Quatf &rot,
        const EGG::Vector3f &scale) {
    CollisionGroup *hitboxGroup = physics()->hitboxGroup();
    CollisionData &colData = hitboxGroup->collisionData();
    colData.reset();

    EGG::Vector3f posRel = EGG::Vector3f::zero;
    s32 count = 0;
    Field::CollisionInfo colInfo;
    colInfo.bbox.setDirect(EGG::Vector3f::zero, EGG::Vector3f::zero);
    Field::KCLTypeMask maskOut;
    Field::CourseColMgr::NoBounceWallColInfo noBounceWallInfo;
    EGG::BoundBox3f minMax;
    minMax.setZero();
    bool bVar1 = false;

    for (u16 hitboxIdx = 0; hitboxIdx < hitboxGroup->hitboxCount(); ++hitboxIdx) {
        Field::KCLTypeMask flags = Field::KCLMask::BODY_COLLIDABLE;
        Hitbox &hitbox = hitboxGroup->hitbox(hitboxIdx);

        if (hitbox.bspHitbox()->wallsOnly != 0) {
            flags = Field::KCLMask::BODY_WALLS_ONLY_COLLIDABLE;
            Field::CourseColMgr::Instance()->setNoBounceWallInfo(&noBounceWallInfo);
        }

        hitbox.calc(totalScale, sinkDepth, scale, rot, pos());

        if (Field::CollisionDirector::Instance()->checkSphereCachedFullPush(hitbox.radius(),
                    hitbox.worldPos(), hitbox.lastPos(), flags, &colInfo, &maskOut, 0)) {
            if (!accumulateBodyCollision(colData, hitbox, minMax, posRel, count, maskOut,
                        colInfo)) {
                bVar1 = true;

                if (colInfo.movingFloorDist > -std::numeric_limits<f32>::min()) {
                    colData.bHasRoadVel = true;
                    colData.roadVelocity = colInfo.roadVelocity;
                }

                processBody(colData, hitbox, &colInfo, maskOut);
            }
        }
    }

    if (bVar1) {
        EGG::Vector3f movement = minMax.min + minMax.max;
        applyBodyCollision(colData, movement, posRel, count);
    } else {
        colData.speedFactor = 1.0f;
        colData.rotFactor = 1.0f;
    }
}

/// @addr{0x805B6A9C}
/// @brief Called when the body of the kart has a collision
/// @param colData The collision data to update with the results of the collision
/// @param hitbox The hitbox of the kart's body that collided
/// @param minMax The minimum and maximum points of the collision bounding box
/// @param relPos The relative position of the collision to the kart's position
/// @param count Counts the number of body hitbox collisions that have occurred this frame
/// @param mask A mask representing the type of collision that occurred
/// @param colInfo The collision information from the collision check
/// @return Returns `true` if the collision should be skipped, `false` otherwise
/// @details Updates the provided @ref CollisionData with the results of the collision. If not
/// colliding with a wall, updates the relative position and bounding box of the collision so that
/// subsequent collision checks for the body's hitboxes reflect this change in position. Finally
/// increments the number of hitbox collisions that have occurred.
bool KartCollide::accumulateBodyCollision(CollisionData &colData, const Hitbox &hitbox,
        EGG::BoundBox3f &minMax, EGG::Vector3f &relPos, s32 &count, const Field::KCLTypeMask &mask,
        const Field::CollisionInfo &colInfo) {
    if (mask.on(Field::KCLMask::WALL)) {
        if (mask.off(Field::KCLMask::FLOOR) && status().onBit(eStatus::HWG) &&
                state()->softWallSpeed().dot(colInfo.wallNrm) < 0.3f) {
            return true;
        }

        bool skipWalls = false;

        colData.wallNrm += colInfo.wallNrm;

        if (mask.on(Field::KCLMask::ANY_INVISIBLE_WALL)) {
            colData.bInvisibleWall = true;

            if (mask.off(Field::KCLMask::VISIBLE_WALL)) {
                colData.bInvisibleWallOnly = true;

                if (mask.onBit(Field::KColType::HalfpipeInvisibleWall)) {
                    skipWalls = true;
                }
            }
        }

        if (!skipWalls) {
            if (mask.onBit(Field::KColType::Wall2)) {
                colData.bWall3 = true;
            } else {
                colData.bWall = true;
            }
        }
    }

    if (mask.on(Field::KCLMask::FLOOR)) {
        colData.floorNrm += colInfo.floorNrm;
        colData.bFloor = true;
    }

    EGG::Vector3f tangentOff = colInfo.tangentOff;
    minMax.min = minMax.min.minimize(tangentOff);
    minMax.max = minMax.max.maximize(tangentOff);
    tangentOff.normalise();

    relPos += hitbox.relPos();
    relPos += -hitbox.radius() * tangentOff;
    ++count;

    return false;
}

/// @addr{0x805B6D48}
/// @brief Runs when the kart's body has a collision
/// @param colData The collision data to update with the results of the collision
/// @param movement The movement vector to apply to the kart's position
/// @param posRel The relative position of the collision to the kart's position
/// @param count The total number of body hitbox collisions that have occurred this frame
/// @details Adds `movement` to the kart's position and also saves it to the provided
/// `colData` if colliding with a wall and not the floor. Updates `colData`'s relative
/// position and velocity based on the average of all collisions and the kart's angular velocity.
void KartCollide::applyBodyCollision(CollisionData &colData, const EGG::Vector3f &movement,
        const EGG::Vector3f &posRel, s32 count) {
    setPos(pos() + movement);

    if (!colData.bFloor && (colData.bWall || colData.bWall3)) {
        colData.movement = movement;
    }

    f32 avgFactor = 1.0f / static_cast<f32>(count);
    EGG::Vector3f avgRelPos = avgFactor * posRel;
    colData.rotFactor *= avgFactor;

    EGG::Vector3f scaledAngVel0 = dynamics()->angVel0Factor() * dynamics()->angVel0();
    EGG::Vector3f localRelPos = mainRot().rotateVectorInv(avgRelPos);
    EGG::Vector3f rotVel = scaledAngVel0.cross(localRelPos);
    rotVel = mainRot().rotateVector(rotVel);
    rotVel += extVel();

    colData.vel = rotVel;
    colData.relPos = avgRelPos;

    if (colData.bFloor) {
        f32 intVelY = intVel().y;
        if (intVelY > 0.0f) {
            colData.vel.y += intVelY;
        }
        colData.floorNrm.normalise();
    }
}

/// @addr{0x805718D4}
/// @brief Checks for collisions using a position behind and below the kart
/// @param maskOut The collision type mask to store the result of the collision check
/// @param pos The position of the kart to check for collisions
/// @param checkDir If `true`, the function will check for directional collisions including
/// triggers (such as fall plane OOB and cannon entries)
/// @details Exponentially smooths @ref m_smoothedBack towards the dot product of the kart's back
/// vector and its smoothed up vector, with an interpolation rate of `0.3f`. Derives the position
/// behind the kart to check for collisions by moving towards the back of the kart. Performs a
/// sphere collision check with a radius which varies based on `checkDir` (`80.0f` if `checkDir` is
/// `true`, otherwise `100.0f` times the kart's total scale defined by @ref KartMove::m_totalScale).
/// If a collision did not occur, the function returns early. If `checkDir` was `true`, then the
/// function calls @ref calcTriggers() and returns after. Otherwise, if the collision set any of the
/// bits of @ref Field::KCLMask::WALL, then sets the @ref eSurfaceFlags::Wall bit in @ref
/// m_surfaceFlags. If the collision set the @ref Field::KColType::SolidOOB bit, then sets the @ref
/// eSurfaceFlags::SolidOOB bit in @ref m_surfaceFlags.
void KartCollide::calcLeanCollision(Field::KCLTypeMask *maskOut, const EGG::Vector3f &pos,
        bool checkDir) {
    // OPT: The non-directional check's result is only used to set the wall and solid OOB surface
    // flags, so we skip checking against all other KCL types.
    constexpr Field::KCLTypeMask NON_DIRECTIONAL_MASK = Field::KCLMask::NON_DIRECTIONAL &
            Field::KCLMask::WALL.withBit(Field::KColType::SolidOOB);

    EGG::Vector3f v1 = checkDir ? physics()->pos() : EGG::Vector3f::inf;
    Field::KCLTypeMask typeMask = checkDir ? Field::KCLMask::DIRECTIONAL : NON_DIRECTIONAL_MASK;
    f32 radius = checkDir ? 80.0f : 100.0f * move()->totalScale();
    f32 scalar = -bsp().offsetY * move()->totalScale() * 0.3f;
    EGG::Vector3f scaledPos = pos + scalar * componentYAxis();
    EGG::Vector3f back = mainRot().rotateVector(EGG::Vector3f::ez);

    m_smoothedBack += (back.dot(move()->smoothedUp()) - m_smoothedBack) * 0.3f;

    scalar = m_smoothedBack * -physics()->halfLength() * 1.8f * move()->totalScale();
    scaledPos += scalar * back;

    bool collide = Field::CollisionDirector::Instance()->checkSphereCachedPartialPush(radius,
            scaledPos, v1, typeMask, nullptr, maskOut, 0);

    if (!collide) {
        return;
    }

    if (checkDir) {
        calcTriggers(maskOut);
    } else {
        if (maskOut->on(Field::KCLMask::WALL)) {
            m_surfaceFlags.setBit(eSurfaceFlags::Wall);
        }

        if (maskOut->onBit(Field::KColType::SolidOOB)) {
            m_surfaceFlags.setBit(eSurfaceFlags::SolidOOB);
        }
    }
}

/// @addr{0x8056F26C}
/// @brief Checks for collisions on the left and right sides of the kart
/// @param colData The struct to accumulate collision information
/// @param hitbox The hitbox being processed
/// @param colInfo The collision information from the collision check
/// @details Early returns if the collision is not head-on. Updates @ref m_colPerpendicularity to
/// reflect the maximum between itself and the provided `colInfo`'s perpendicularity.
///
/// If the @ref BSP::Hitbox X-position is more than 10 units off-center, then directly infers which
/// side wall is closer and updates the corresponding fields in the provided `colData` and updates
/// @ref CollisionData::colPerpendicularity from the provided `colInfo`.
///
/// Otherwise, it calculates which side wall is closer by performing two collision checks to the
/// left and to the right of the hitbox's center. Whichever side's collision check resulting in the
/// larger tangent offset is considered closer and the corresponding field in the provided `colData`
/// is updated. As long as one of the two collision checks resulted in a collision, updates @ref
/// CollisionData::colPerpendicularity from the provided `colInfo`.
void KartCollide::calcSideCollision(CollisionData &colData, Hitbox &hitbox,
        Field::CollisionInfo *colInfo) {
    if (colInfo->perpendicularity <= 0.0f) {
        return;
    }

    m_colPerpendicularity = std::max(m_colPerpendicularity, colInfo->perpendicularity);

    if (colData.bWallAtLeftCloser || colData.bWallAtRightCloser) {
        return;
    }

    f32 bspPosX = hitbox.bspHitbox()->position.x;
    if (EGG::Mathf::abs(bspPosX) > 10.0f) {
        if (bspPosX > 0.0f) {
            colData.bWallAtLeftCloser = true;
        } else {
            colData.bWallAtRightCloser = true;
        }

        colData.colPerpendicularity = colInfo->perpendicularity;

        return;
    }

    EGG::Vector3f right = mainRot().rotateVector(EGG::Vector3f::ex);
    std::array<f32, 2> tangents = {0.0f, 0.0f};

    // The loop is just to do left/right wall
    for (size_t i = 0; i < tangents.size(); ++i) {
        f32 sign = i == 1 ? -1.0f : 1.0f;
        f32 effectiveRadius = sign * hitbox.radius();
        EGG::Vector3f effectivePos = hitbox.worldPos() + effectiveRadius * right;
        Field::CollisionInfoPartial tempColInfo;

        if (Field::CollisionDirector::Instance()->checkSphereCachedPartial(hitbox.radius(),
                    effectivePos, hitbox.lastPos(), Field::KCLMask::DRIVER_WALL, &tempColInfo,
                    nullptr, 0)) {
            tangents[i] = colInfo->tangentOff.squaredLength();
        }
    }

    if (tangents[0] > tangents[1]) {
        colData.bWallAtLeftCloser = true;
        colData.colPerpendicularity = colInfo->perpendicularity;
    } else if (tangents[1] > tangents[0]) {
        colData.bWallAtRightCloser = true;
        colData.colPerpendicularity = colInfo->perpendicularity;
    }
}

/// @addr{Inlined in 0x80571F10}
/// @brief Applies a small angular velocity to the kart when colliding with a dummy pole
/// @details Applies @ref m_poleYaw to the Y-component of the kart's @ref KartDynamics::m_angVel2.
/// Decrements @ref m_poleAngVelTimer.
void KartCollide::calcPoleTimer() {
    if (m_poleAngVelTimer > 0 && status().onBit(eStatus::Accelerate, eStatus::Brake)) {
        EGG::Vector3f nextAngVel2 = angVel2();
        nextAngVel2.y += m_poleYaw;
        dynamics()->setAngVel2(nextAngVel2);
    }

    m_poleAngVelTimer = std::max(0, m_poleAngVelTimer - 1);
}

/// @addr{0x8056E764}
/// @brief Processes the collision for a single hitbox and updates the kart's collision data
/// @param colData The struct to accumulate collision information
/// @param hitbox The hitbox being processed
/// @param colInfo The collision information from the collision check
/// @param mask The collision type mask from the preceding collision check
/// @details Dispatches to @ref processMovingWater, @ref processWall, and @ref processFloor. If @ref
/// processWall() returned `true`, then also calls @ref calcSideCollision(). Finally, calls @ref
/// processCannon().
void KartCollide::processBody(CollisionData &colData, Hitbox &hitbox, Field::CollisionInfo *colInfo,
        const Field::KCLTypeMask &mask) {
    processMovingWater(colData, mask);

    bool hasWallCollision = processWall(colData, mask);

    processFloor(colData, hitbox, mask, false);

    if (hasWallCollision) {
        calcSideCollision(colData, hitbox, colInfo);
    }

    processCannon();
}

/// @addr{0x8056E930}
/// @brief Sets flags in the provided @ref CollisionData to reflect collisions with moving water KCL
/// @param colData The struct to accumulate collision information
/// @param mask The collision type mask from the preceding collision check
/// @details If the provided `mask` does not include @ref Field::KColType::MovingWater, then this
/// function early returns. Sets the @ref eStatus::StickyRoad flag in the kart's @ref Status.
/// Updates moving water-related fields in the provided @ref CollisionData based on the KCL variant.
void KartCollide::processMovingWater(CollisionData &colData, const Field::KCLTypeMask &mask) {
    if (mask.offBit(Field::KColType::MovingWater)) {
        return;
    }

    auto *colDir = Field::CollisionDirector::Instance();
    const auto *entry =
            colDir->findClosestCollisionEntry(Field::KCLTypeMask(Field::KColType::MovingWater));
    if (!entry) {
        return;
    }

    state()->status().setBit(eStatus::StickyRoad);

    switch (entry->variant()) {
    case 1:
        colData.bMovingWaterMomentum = true;
        colData.bMovingWaterStickyRoad = true;
        colData.bMovingWaterDisableAccel = true;
        break;
    case 2:
        colData.bMovingWaterDecaySpeed = true;
        break;
    case 3:
        colData.bMovingWaterDecaySpeed = true;
        colData.bMovingWaterDisableAccel = true;
        colData.bMovingWaterVertical = true;
        break;
    default:
        colData.bMovingWaterMomentum = true;
        break;
    }
}

/// @addr{0x8056F184}
/// @brief Checks for wall collisions and updates the kart's @ref CollisionData accordingly
/// @param colData The struct to accumulate collision information
/// @param mask The collision type mask from the preceding collision check
/// @return `true` if a wall collision occurred, `false` otherwise
/// @details If the collision did not involve any KCL types within
/// @ref Field::KCLMask::DRIVER_WALL_NO_INVISIBLE_WALL2, this function will return `false`
/// immediately. Otherwise, it will check for the closest wall collision. Populates @ref
/// CollisionData::closestWallFlags and @ref CollisionData::closestWallSettings based on the
/// collision entry's @ref Field::CollisionDirector::CollisionEntry::baseType() and @ref
/// Field::CollisionDirector::CollisionEntry::variant(). If the collision was with a soft wall, sets
/// @ref CollisionData::bSoftWall to `true`.
bool KartCollide::processWall(CollisionData &colData, const Field::KCLTypeMask &mask) {
    if (mask.off(Field::KCLMask::DRIVER_WALL_NO_INVISIBLE_WALL2)) {
        return false;
    }

    auto *colDirector = Field::CollisionDirector::Instance();
    if (!colDirector->findClosestCollisionEntry(Field::KCLMask::DRIVER_WALL_NO_INVISIBLE_WALL2)) {
        return false;
    }

    if (mask.on(Field::KCLMask::DRIVER_WALL_NO_INVISIBLE_WALL)) {
        const auto *entry = colDirector->findClosestCollisionEntry(
                Field::KCLMask::DRIVER_WALL_NO_INVISIBLE_WALL);
        if (entry) {
            colData.closestWallFlags = static_cast<Field::KColType>(entry->baseType());
            colData.closestWallSettings = entry->variant();

            if (entry->attribute.onBit(Field::CollisionDirector::eCollisionAttribute::Soft)) {
                colData.bSoftWall = true;
            }
        }
    }

    return true;
}

/// @addr{0x8056EA04}
/// @brief Processes the floor triangles' attributes
/// @param colData Stores the resulting speed and handling info
/// @param hitbox The hitbox being processed
/// @param mask The collision type mask from the preceding collision check
/// @param wheel `true` if this is called when processing wheel collision, `false` if this is called
/// when processing body collision.
/// @details Updates the number of soft wall collisions occurring and the sum of the bottom heights
/// of the soft wall collisions. If `wheel` is `true` and the wheel is colliding with
/// @ref Field::KColType::BoostPad, sets the @ref KartMove::ePadType::BoostPanel bit in @ref
/// KartMove::PadType. If the floor is trickable, sets the trickable flag in the collision data.
/// Updates the speed and rotation factors based on the floor's attributes. Checks whether to set
/// various floor-related status flags.
void KartCollide::processFloor(CollisionData &colData, Hitbox &hitbox,
        const Field::KCLTypeMask &mask, bool wheel) {
    constexpr Field::KCLTypeMask BOOST_RAMP_MASK = Field::KCLTypeMask(Field::KColType::BoostRamp);

    if (colData.bSoftWall) {
        ++m_numSoftWallCollisions;
        m_sumSoftwallBottomHeight += hitbox.worldPos().y - hitbox.radius();
    }

    if (mask.off(Field::KCLMask::FLOOR)) {
        return;
    }

    auto *colDirector = Field::CollisionDirector::Instance();

    const auto *closestColEntry = colDirector->findClosestCollisionEntry(Field::KCLMask::FLOOR);
    if (!closestColEntry) {
        return;
    }

    if (closestColEntry->attribute.offBit(
                Field::CollisionDirector::eCollisionAttribute::Trickable)) {
        m_surfaceFlags.setBit(eSurfaceFlags::NotTrickable);
    } else {
        colData.bTrickable = true;
        m_surfaceFlags.setBit(eSurfaceFlags::Trickable);
    }

    colData.speedFactor =
            std::min(colData.speedFactor, param()->stats().kclSpeed[closestColEntry->baseType()]);

    colData.intensity = closestColEntry->intensity();
    colData.rotFactor += param()->stats().kclRot[closestColEntry->baseType()];

    auto &status = KartObjectProxy::status();

    if (closestColEntry->attribute.onBit(
                Field::CollisionDirector::eCollisionAttribute::RejectRoad)) {
        status.setBit(eStatus::RejectRoad);
    }

    colData.closestFloorFlags = closestColEntry->typeMask();
    colData.closestFloorSettings = closestColEntry->variant();

    if (wheel && mask.onBit(Field::KColType::BoostPad)) {
        move()->padType().setBit(KartMove::ePadType::BoostPanel);
    }

    const auto *boostRampEntry = mask.on(BOOST_RAMP_MASK) ?
            colDirector->findClosestCollisionEntry(BOOST_RAMP_MASK) :
            nullptr;
    if (boostRampEntry) {
        move()->padType().setBit(KartMove::ePadType::BoostRamp);
        state()->setBoostRampType(boostRampEntry->variant());
        m_surfaceFlags.setBit(eSurfaceFlags::BoostRamp, eSurfaceFlags::Trickable);
    } else {
        state()->setBoostRampType(-1);
        m_surfaceFlags.setBit(eSurfaceFlags::NotTrickable);
    }

    if (!colData.bSoftWall) {
        ++m_numFloorOnlyCollisions;
        m_sumFloorBottomHeight += hitbox.worldPos().y - hitbox.radius();
    }

    if (mask.onBit(Field::KColType::StickyRoad)) {
        status.setBit(eStatus::StickyRoad);
    }

    Field::KCLTypeMask halfPipeRampMask = Field::KCLTypeMask(Field::KColType::HalfpipeRamp);
    if (mask.on(halfPipeRampMask)) {
        const auto *entry = colDirector->findClosestCollisionEntry(halfPipeRampMask);
        if (entry) {
            status.setBit(eStatus::HalfPipeRamp);
            state()->setHalfPipeInvisibilityTimer(2);
            if (entry->variant() == 1) {
                move()->padType().setBit(KartMove::ePadType::BoostPanel);
            }
        }
    }

    Field::KCLTypeMask jumpPadMask = Field::KCLTypeMask(Field::KColType::JumpPad);
    if (mask.on(jumpPadMask)) {
        const auto *entry = colDirector->findClosestCollisionEntry(jumpPadMask);
        if (entry) {
            if (status.offAnyBit(eStatus::TouchingGround, eStatus::JumpPad) &&
                    status.offBit(eStatus::JumpPadMushroomVelYInc)) {
                move()->padType().setBit(KartMove::ePadType::JumpPad);
                state()->setJumpPadVariant(entry->variant());
            }
            colData.bTrickable = true;
        }
    }
}

/// @addr{0x8056F490}
/// @brief Checks if we are colliding with a cannon trigger and sets the state flag if so
/// @details If the kart collided with KCL having @ref Field::KColType::CannonTrigger, this function
/// sets the @ref KartState::m_cannonPointId based on the closest collision entry's variant and sets
/// the @ref eStatus::CannonStart bit in the kart's @ref Status.
void KartCollide::processCannon() {
    auto *colDirector = Field::CollisionDirector::Instance();
    const auto *entry = colDirector->findClosestCollisionEntry(
            Field::KCLTypeMask(Field::KColType::CannonTrigger));
    if (entry) {
        state()->setCannonPointId(entry->variant());
        status().setBit(eStatus::CannonStart);
    }
}

/// @addr{0x8056E8D4}
/// @brief Processes moving water and floor collision effects
/// @param colData The struct to accumulate collision information
/// @param hitbox The hitbox being processed
/// @param mask The collision type mask from the preceding collision check
/// @details Simply calls @ref processMovingWater() and @ref processFloor().
void KartCollide::processWheel(CollisionData &colData, Hitbox &hitbox,
        const Field::KCLTypeMask &mask) {
    processMovingWater(colData, mask);
    processFloor(colData, hitbox, mask, true);
}

} // namespace Kinoko::Kart
