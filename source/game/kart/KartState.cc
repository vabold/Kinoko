#include "KartState.hh"

#include "game/kart/CollisionGroup.hh"
#include "game/kart/KartAction.hh"
#include "game/kart/KartCollide.hh"
#include "game/kart/KartDynamics.hh"
#include "game/kart/KartHalfPipe.hh"
#include "game/kart/KartJump.hh"
#include "game/kart/KartMove.hh"

#include "game/system/KPadController.hh"
#include "game/system/RaceManager.hh"

#include <algorithm>

namespace Kinoko::Kart {

/// @addr{0x805943B4}
/// @brief Constructor
/// @details Initializes all @ref m_status bits to 0, except for @ref eStatus::AutoDrift which is
/// set if the kart is using automatic transmission. Initializes @ref m_airtime, @ref
/// m_cannonPointId, and @ref m_startBoostIdx to zero.
KartState::KartState() {
    m_status.makeAllZero();
    m_status.changeBit(inputs()->driftIsAuto(), eStatus::AutoDrift);

    m_airtime = 0;
    m_cannonPointId = 0;
    m_startBoostIdx = 0;
}

/// @addr{0x80595CC4}
/// @brief Default virtual destructor
KartState::~KartState() = default;

/// @addr{0x8059455C}
/// @brief Initializes the kart
/// @details Simply calls @ref reset().
void KartState::init() {
    reset();
}

/// @addr{0x80594594}
/// @brief Resets the kart's state to its initial values
/// @details Clears all @ref m_status bits besides @ref eStatus::AutoDrift. Resets all timers to
/// zero. Resets @ref m_up to zero. Resets @ref m_boostRampType and @ref m_jumpPadVariant to -1.
/// Resets @ref m_startBoostCharge and @ref m_stickX to zero.
void KartState::reset() {
    // In the base game, we only wipe bitfield 0, 1, 2, and 3, so we need to bring back bitfield4.
    bool isAutoDrift = m_status.onBit(eStatus::AutoDrift);
    m_status.makeAllZero().changeBit(isAutoDrift, eStatus::AutoDrift);

    m_airtime = 0;
    m_up.setZero();
    m_hwgTimer = 0;
    m_boostRampType = -1;
    m_jumpPadVariant = -1;
    m_halfPipeInvisibilityTimer = 0;
    m_startBoostCharge = 0.0f;
    m_stickX = 0.0f;
    m_wallBonkTimer = 0;
    m_trickableTimer = 0;
}

/// @addr{0x8059487C}
/// @brief Each frame, reads controller input and saves related bit flags. Also handles start boosts
/// @details Ignores inputs if the kart is currently in an action, respawning, in a cannon, or over
/// a zipper. Stores the X and Y analog stick components internally and sets the respective status
/// bits. If not in a burnout, also updates the accelerate, brake, and drift input status bits. If
/// the player is in the countdown phase, then it calculates the current start boost progress via
/// @ref calcStartBoost(). When the countdown ends, @ref calcHandleStartBoost() will apply the start
/// boost, if charged.
/// @warning This function sets the @ref eStatus::DriftInput bit solely based off of whether @ref
/// System::RaceInputState::drift() is true. That is to say, this function does not explicitly
/// require that we are also accelerating on this frame. In this scenario, the ghost will hop
/// without moving forward. This can lead to "successful" synchronization of ghosts which could not
/// have been created legitimately in the first place. We implement this oversight as-is since it is
/// part of the game's original behavior.
void KartState::calcInput() {
    const auto *raceMgr = System::RaceManager::Instance();
    if (raceMgr->isStageReached(System::RaceManager::Stage::Race)) {
        if (m_status.offBit(eStatus::InAction, eStatus::BeforeRespawn, eStatus::CannonStart,
                    eStatus::InCannon, eStatus::OverZipper)) {
            const auto &currentState = inputs()->currentState();
            const auto &lastState = inputs()->lastState();
            m_stickX = currentState.stick.x;
            m_stickY = currentState.stick.y;

            if (m_status.offBit(eStatus::RejectRoadTrigger)) {
                if (m_stickX < 0.0f) {
                    m_status.setBit(eStatus::StickLeft);
                } else if (m_stickX > 0.0f) {
                    m_status.setBit(eStatus::StickRight);
                }
            }

            if (m_status.offBit(eStatus::Burnout)) {
                m_status.changeBit(currentState.accelerate(), eStatus::Accelerate)
                        .changeBit(currentState.accelerate() && !lastState.accelerate(),
                                eStatus::AccelerateStart)
                        .changeBit(currentState.brake(), eStatus::Brake);

                if (m_status.offBit(eStatus::AutoDrift)) {
                    m_status.changeBit(currentState.drift(), eStatus::DriftInput)
                            .changeBit(currentState.drift() && !lastState.drift(),
                                    eStatus::HopStart);
                }
            }
        }

        calcHandleStartBoost();
    } else {
        if (!raceMgr->isStageReached(System::RaceManager::Stage::Countdown)) {
            return;
        }

        const auto &currentState = inputs()->currentState();
        m_stickX = currentState.stick.x;
        m_status.changeBit(currentState.accelerate(), eStatus::ChargeStartBoost);

        calcStartBoost();
    }
}

/// @addr{0x8059474C}
/// @brief Every frame, resets the input state and saves collision-related bit flags
/// @details Calls @ref resetFlags() to clear flags that are re-computed every frame. Calls @ref
/// KartCollide::calcBeforeRespawnAndShrink() to handle respawning and the shrink scale timer. Then
/// calls @ref processCollisions() and @ref KartCollide::calcBoundingRadius().
void KartState::calc() {
    resetFlags();
    collide()->calcBeforeRespawnAndShrink();
    processCollisions();
    collide()->calcBoundingRadius();
}

/// @addr{0x805958F0}
/// @brief Resets bitfields pertaining to ejections (reject road, half pipe zippers, etc.)
/// @details Resets the @ref eStatus::HalfPipeRamp and @ref eStatus::RejectRoad flags in the
/// kart's @ref Status.
void KartState::resetEjection() {
    m_status.resetBit(eStatus::HalfPipeRamp, eStatus::RejectRoad);
}

/// @addr{0x80594704}
/// @brief Resets a subset of the status flags that are re-checked every frame
/// @details Resets all input-related status flags (@ref eStatus::Accelerate, @ref eStatus::Brake,
/// @ref eStatus::DriftInput, @ref eStatus::HopStart, @ref eStatus::StickLeft, @ref
/// eStatus::StickRight, and @ref eStatus::AccelerateStart). Also clears @ref eStatus::GroundStart,
/// @ref eStatus::WallCollisionStart, @ref eStatus::AirStart, @ref eStatus::ZipperInvisibleWall,
/// @ref eStatus::JumpPadDisableYsusForce, and @ref eStatus::CollidingOffroad. Finally, resets @ref
/// m_stickY and @ref m_stickX to zero.
void KartState::resetFlags() {
    m_status.resetBit(eStatus::Accelerate, eStatus::Brake, eStatus::DriftInput, eStatus::HopStart,
            eStatus::AccelerateStart, eStatus::GroundStart, eStatus::StickLeft,
            eStatus::WallCollisionStart, eStatus::AirStart, eStatus::StickRight,
            eStatus::ZipperInvisibleWall, eStatus::JumpPadDisableYsusForce,
            eStatus::CollidingOffroad);

    m_stickY = 0.0f;
    m_stickX = 0.0f;
}

/// @addr{0x80594BD4}
/// @brief Each frame, references collisions that occurred this frame and saves relevant bit flags
/// @details Iterates each tire to check for collision. If any tire is colliding with the floor,
/// sets @ref eStatus::AnyWheelCollision. If all tires are colliding with the floor, sets @ref
/// eStatus::AllWheelsCollision. Handles cactus collisions that cause a spinout. Checks if the kart
/// is touching the floor, and if the kart was mid-air from a zipper, calls @ref
/// KartHalfPipe::end() to release a boost. Handles trick boost releases when the kart lands back on
/// the floor.
/// @note This function also manages the "Horizontal Wall Glitch" timer. When this timer is
/// active, wall collision normals will be skipped over, allowing karts to pass through walls until
/// the timer expires.
void KartState::processCollisions() {
    bool wasTouchingGround = m_status.onBit(eStatus::TouchingGround);
    bool wasWallCollision = m_status.onBit(eStatus::WallCollision, eStatus::Wall3Collision);

    m_status.resetBit(eStatus::Wall3Collision, eStatus::WallCollision,
            eStatus::VehicleBodyFloorCollision, eStatus::AnyWheelCollision,
            eStatus::AllWheelsCollision, eStatus::TouchingGround);

    if (m_hwgTimer > 0 && --m_hwgTimer == 0) {
        m_status.resetBit(eStatus::SoftWallSuspension, eStatus::SoftWallPush);
    }

    m_up.setZero();
    bool softWallCollision = false;

    if (collide()->numSoftWallCollisions() > 0) {
        if (collide()->numFloorOnlyCollisions() == 0) {
            softWallCollision = true;
        } else {
            f32 avgSoftWallColHeight = collide()->sumHitboxBottomHeightSoftWall() /
                    static_cast<f32>(collide()->numSoftWallCollisions());
            f32 avgFloorOnlyColHeight = collide()->sumHitboxBottomHeightFloorOnly() /
                    static_cast<f32>(collide()->numFloorOnlyCollisions());

            if (avgSoftWallColHeight - avgFloorOnlyColHeight >= 40.0f) {
                m_status.resetBit(eStatus::SoftWallUnlockRotation);
            } else {
                softWallCollision = true;
            }
        }
    }

    u16 wheelCollisions = 0;
    u16 effectiveSoftWallCount = 0;
    EGG::Vector3f wallNrm = EGG::Vector3f::zero;
    bool trickable = false;

    for (u16 tireIdx = 0; tireIdx < tireCount(); ++tireIdx) {
        const auto &colData = collisionData(tireIdx);
        if (hasFloorCollision(tirePhysics(tireIdx))) {
            m_up += colData.floorNrm;
            trickable = trickable || colData.bTrickable;
            ++wheelCollisions;
        }

        if (softWallCollision && colData.bSoftWall) {
            ++effectiveSoftWallCount;
            wallNrm += colData.noBounceWallNrm;
        }
    }

    if (wheelCollisions > 0) {
        m_status.setBit(eStatus::AnyWheelCollision);
        if (wheelCollisions == tireCount()) {
            m_status.setBit(eStatus::AllWheelsCollision);
        }
    }

    CollisionData &colData = collisionData();
    if (colData.bFloor) {
        m_status.setBit(eStatus::VehicleBodyFloorCollision);
        m_up += colData.floorNrm;
        trickable = trickable || colData.bTrickable;

        if (m_status.onBit(eStatus::OverZipper) &&
                m_status.offBit(eStatus::ZipperBypassInvisWall)) {
            halfPipe()->end(true);
        }
    }

    bool bodySoftWallCollision = false;
    if (softWallCollision && colData.bSoftWall) {
        bodySoftWallCollision = true;
        ++effectiveSoftWallCount;
        wallNrm += colData.wallNrm;
    }

    bool bVar3 = colData.bInvisibleWallOnly && m_halfPipeInvisibilityTimer > 0;
    m_halfPipeInvisibilityTimer = std::max(0, m_halfPipeInvisibilityTimer - 1);

    m_wallBonkTimer = std::max(0, m_wallBonkTimer - 1);

    bool hwg = false;

    if ((colData.bWall || colData.bWall3) && !bVar3) {
        if (colData.bWall) {
            status().setBit(eStatus::WallCollision);
        }

        if (colData.bWall3) {
            m_status.setBit(eStatus::Wall3Collision);
        }

        if (!wasWallCollision) {
            m_status.setBit(eStatus::WallCollisionStart);

            // Cactus collision logic
            if (wallKclType() == Field::KColType::SpecialWall && wallKclVariant() == 0) {
                if (m_status.offBit(eStatus::TriggerRespawn, eStatus::InRespawn,
                            eStatus::AfterRespawn, eStatus::BeforeRespawn, eStatus::InAction,
                            eStatus::CannonStart, eStatus::InCannon)) {
                    action()->start(Kart::Action::SpinTwice);
                }
            }
        }

        m_wallBonkTimer = 2;

        if (m_hwgTimer == 0 && colData.movement.y > 1.0f) {
            EGG::Vector3f movement = colData.movement;
            movement.normalise();

            if (movement.dot(EGG::Vector3f::ey) > 0.8f &&
                    colData.wallNrm.dot(EGG::Vector3f::ey) > 0.85f &&
                    (movement.x * colData.wallNrm.x + movement.z * colData.wallNrm.z < 0.0f ||
                            collide()->colPerpendicularity() >= 1.0f)) {
                colData.wallNrm.y = 0.0f;
                colData.wallNrm.normalise();
                wallNrm = colData.wallNrm;

                if (wallNrm.length() < 0.05f) {
                    wallNrm = movement;
                    wallNrm.y = 0.0f;
                }

                hwg = true;
            }
        }
    }

    if (colData.bInvisibleWall && m_status.onBit(eStatus::HalfPipeRamp) &&
            collide()->surfaceFlags().offBit(KartCollide::eSurfaceFlags::EndHalfPipe)) {
        m_status.setBit(eStatus::ZipperInvisibleWall);
    }

    if (effectiveSoftWallCount > 0 || hwg) {
        m_status.setBit(eStatus::SoftWallSuspension);
        m_softWallNrm = wallNrm;
        m_softWallNrm.normalise();
        if (effectiveSoftWallCount > 0 && m_status.offBit(eStatus::Hop)) {
            m_status.setBit(eStatus::SoftWallUnlockRotation);
        }

        if (hwg) {
            m_status.setBit(eStatus::HWG);
        }

        if (bodySoftWallCollision || hwg || isBike()) {
            m_status.setBit(eStatus::SoftWallPush);
            m_hwgTimer = 10;

            if (hwg) {
                m_hwgTimer *= 2;
            }
        }
    }

    m_status.resetBit(eStatus::AirtimeOver20);
    m_trickableTimer = std::max(0, m_trickableTimer - 1);

    if (wheelCollisions < 1 && !colData.bFloor) {
        if (wasTouchingGround) {
            m_status.setBit(eStatus::AirStart);
        }

        if (++m_airtime > 20) {
            m_status.setBit(eStatus::AirtimeOver20);
        }
    } else {
        m_up.normalise();

        m_status.setBit(eStatus::TouchingGround).resetBit(eStatus::AfterCannon);

        if (m_status.offBit(eStatus::InAction)) {
            m_status.resetBit(eStatus::ActionMidZipper, eStatus::EndHalfPipe);
        }

        if (m_status.onBit(eStatus::OverZipper)) {
            halfPipe()->end(true);
        }

        if (trickable) {
            m_trickableTimer = 3;
        }

        m_status.changeBit(m_trickableTimer > 0, eStatus::Trickable);

        if (m_status.offBit(eStatus::JumpPad)) {
            m_status.resetBit(eStatus::JumpPadMushroom);
        }

        if (!wasTouchingGround) {
            m_status.setBit(eStatus::GroundStart);
        }

        if (m_status.onBit(eStatus::InATrick) && jump()->trickDelay() == 0) {
            move()->calcTrickBoost();
            dynamics()->setForceUpright(true);
            jump()->end();
        }

        m_airtime = 0;
    }
}

/// @addr{0x80595918}
/// @brief Each frame, calculates the start boost charge
/// @details If the player is holding accelerate, the start boost charge \f$c_n\f$ (@ref
/// m_startBoostCharge on frame \f$n\f$) increases via \f[c_{n+1} = c_n + 0.02 - 0.018 \cdot c_n\f]
/// until it reaches `1.0f`. If the player is not holding accelerate, the charge decays by 4% each
/// frame.
void KartState::calcStartBoost() {
    constexpr f32 CHARGE_RATE_BASE = 0.02f;
    constexpr f32 CHARGE_RATE_DECAY_FACTOR = CHARGE_RATE_BASE - 0.002f;
    constexpr f32 START_BOOST_FALLOFF = 0.96f;

    if (m_status.onBit(eStatus::ChargeStartBoost)) {
        m_startBoostCharge += CHARGE_RATE_BASE - CHARGE_RATE_DECAY_FACTOR * m_startBoostCharge;
    } else {
        m_startBoostCharge *= START_BOOST_FALLOFF;
    }

    m_startBoostCharge = std::clamp(m_startBoostCharge, 0.0f, 1.0f);
}

/// @addr{0x805959D4}
/// @brief On countdown end, calculates and applies a start boost charge
/// @details If this is not the first frame that the countdown has ended, early returns. If the kart
/// is not accelerating on this frame, no start boost is applied. Otherwise, maps the @ref
/// m_startBoostCharge to the appropriate @ref m_startBoostIdx by finding the corresponding bound in
/// @ref START_BOOST_ENTRIES. Calls @ref handleStartBoost() to apply the start boost (or burnout)
/// and finally resets the @ref eStatus::ChargeStartBoost flag in the kart's @ref Status.
void KartState::calcHandleStartBoost() {
    if (System::RaceManager::Instance()->getCountdownTimer() != 0) {
        return;
    }

    if (m_status.onBit(eStatus::Accelerate)) {
        // Ranges are exclusive on the lower bound and inclusive on the upper bound, so we want the
        // first entry whose range is not less than the charge. Burnout if the charge exceeds all
        // entries.
        auto it = std::ranges::lower_bound(START_BOOST_ENTRIES, m_startBoostCharge, {},
                &StartBoostEntry::range);
        m_startBoostIdx = it == START_BOOST_ENTRIES.end() ?
                std::numeric_limits<size_t>::max() :
                static_cast<size_t>(std::distance(START_BOOST_ENTRIES.begin(), it));
    }

    if (m_startBoostIdx <= 0) {
        return;
    }

    handleStartBoost();
    m_status.resetBit(eStatus::ChargeStartBoost);
}

/// @addr{0x80595AF8}
/// @brief Applies the relevant start boost duration
/// @details Uses @ref m_startBoostIdx to index into @ref START_BOOST_ENTRIES. If the player
/// accelerated for too long, activates a burnout instead.
void KartState::handleStartBoost() {
    if (m_startBoostIdx == std::numeric_limits<size_t>::max()) {
        move()->burnout().start();
    } else {
        move()->applyStartBoost(START_BOOST_ENTRIES[m_startBoostIdx].frames);
    }
}

} // namespace Kinoko::Kart
