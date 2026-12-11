#include "KartReject.hh"

#include "game/kart/KartDynamics.hh"
#include "game/kart/KartMove.hh"
#include "game/kart/KartParam.hh"
#include "game/kart/KartState.hh"

#include "game/field/CollisionDirector.hh"
#include "game/field/CollisionInfo.hh"

#include <egg/math/Math.hh>
#include <egg/math/Quat.hh>

namespace Kinoko::Kart {

/// @addr{Inlined in 0x80577FC4}
/// @brief Default constructor
KartReject::KartReject() = default;

/// @addr{0x8057815C}
/// @brief Default virtual destructor
KartReject::~KartReject() = default;

/// @addr{0x80585AE8}
/// @brief Resets the direction of rejection
/// @details Simply resets @ref m_rejectSign to zero.
void KartReject::reset() {
    m_rejectSign = 0.0f;
}

/// @addr{0x80585AF8}
/// @brief Runs every frame to handle reject road interactions
/// @details Early returns if the kart is in an action (identified via the @ref eStatus::InAction
/// flag in the kart's @ref Status). This function has two different branches. The first branch
/// involves checking if a rejection should actually be applied to the kart. This is done by
/// comparing the kart's up vector against its last direction to see if it is traveling upwards
/// along the reject road. If so, it sets the @ref eStatus::RejectRoadTrigger flag to indicate that
/// a rejection should be applied. In doing so, it also computes in what direction (left or right)
/// the rejection should be applied. Once @ref eStatus::RejectRoadTrigger is set, the second branch
/// of this function updates the kart's rotation and calls @ref calcRejection() to apply the
/// rejection on the kart's position.
void KartReject::calc() {
    auto &status = KartObjectProxy::status();

    if (status.onBit(eStatus::InAction)) {
        return;
    }

    if (status.onBit(eStatus::RejectRoadTrigger)) {
        EGG::Vector3f down = -EGG::Vector3f::ey;
        down = down.perpInPlane(move()->up(), true);
        f32 cos = down.dot(move()->lastDir());
        f32 sin = down.cross(move()->lastDir()).length();

        // OPT: The game normally takes the absolute value of the `atan2()` result. We know that
        // `atan2()` returns a value >= 0 when y >= 0 and `length()` is always >= 0.
        f32 angle = EGG::Mathf::atan2(sin, cos) * RAD2DEG;
        f32 minAngle = 60.0f;
        f32 dVar11 = 1.0f;

        if (move()->up().dot(EGG::Vector3f::ey) < -0.7f) {
            minAngle *= 0.5f;
            dVar11 *= 2.0f;
        }

        if (angle > minAngle) {
            angle = 0.05f * (angle - 60.0f);
            EGG::Quatf rot = EGG::Quatf::FromRPY(0.0f,
                    (1.0f + angle * speedRatio()) * dVar11 * DEG2RAD * m_rejectSign, 0.0f);
            rot = mainRot() * rot;
            rot.normalise();

            dynamics()->setAngVel0(EGG::Vector3f::zero);
            dynamics()->setFullRot(rot);
            dynamics()->setMainRot(rot);
        }

        status.resetBit(eStatus::Hop);

        bool didReject = calcRejection();

        if (status.offBit(eStatus::NoSparkInvisibleWall) && !didReject) {
            move()->clearRejectRoad();
        }

        return;
    }

    if (status.onBit(eStatus::RejectRoad) &&
            status.offBit(eStatus::ZipperInvisibleWall, eStatus::OverZipper,
                    eStatus::HalfPipeRamp)) {
        EGG::Vector3f upXZ = move()->up();
        upXZ.y = 0.0f;

        if (upXZ.length() > 0.0f && speed() > 0.0f) {
            upXZ.normalise();
            EGG::Vector3f local_88 = move()->lastDir().perpInPlane(upXZ, true);

            if (local_88.y > 0.0f) {
                EGG::Vector3f upCross = EGG::Vector3f::ey.cross(local_88);
                m_rejectSign = upCross.dot(move()->up()) > 0.0f ? 1.0f : -1.0f;

                status.resetBit(eStatus::Hop).setBit(eStatus::RejectRoadTrigger);
            }
        }
    }
}

/// @brief Checks if the collision should result in a rejection
/// @param colInfo The collision data of the colliding object
/// @param mask A mask representing the type of collision that occurred
/// @param tangentOff Output of the tangent offset vector, if a rejection is applicable
/// @return `true` if a rejection should be applied, `false` otherwise
/// @details If the kart collided with @ref Field::KCLMask::INVISIBLE_WALL having variant 0 or
/// @ref Field::KColType::HalfpipeInvisibleWall, then sets the @ref eStatus::NoSparkInvisibleWall
/// flag in the kart's @ref Status, updates `tangentOff` to the colliding wall's face normal, and
/// returns `true`. If the kart collided with @ref Field::KCLMask::DRIVER_FLOOR having the @ref
/// Field::CollisionDirector::eCollisionAttribute::RejectRoad attribute set, then updates
/// `tangentOff` to the colliding floor's face normal and returns `true`.
bool KartReject::calcCollision(Field::CollisionInfo &colInfo, Field::KCLTypeMask mask,
        EGG::Vector3f &tangentOff) {
    auto *colDir = Field::CollisionDirector::Instance();

    if (mask.on(Field::KCLMask::INVISIBLE_WALL)) {
        const auto *entry = colDir->findClosestCollisionEntry(Field::KCLMask::INVISIBLE_WALL);
        if (entry && entry->variant() == 0) {
            tangentOff = colInfo.wallNrm;
            status().setBit(eStatus::NoSparkInvisibleWall);
            return true;
        }
    }

    Field::KCLTypeMask halfPipeInvisMask =
            Field::KCLTypeMask(Field::KColType::HalfpipeInvisibleWall);
    if (mask.on(halfPipeInvisMask)) {
        if (colDir->findClosestCollisionEntry(halfPipeInvisMask)) {
            tangentOff = colInfo.wallNrm;
            status().setBit(eStatus::NoSparkInvisibleWall);
            return true;
        }
    }

    if (mask.on(Field::KCLMask::DRIVER_FLOOR)) {
        const auto *entry = colDir->findClosestCollisionEntry(Field::KCLMask::DRIVER_FLOOR);
        if (entry &&
                entry->attribute.onBit(Field::CollisionDirector::eCollisionAttribute::RejectRoad)) {
            tangentOff = colInfo.floorNrm;
            return true;
        }
    }

    return false;
}

/// @addr{0x805860BC}
/// @brief Performs a collision check and computes the resulting rejection if applicable
/// @return `true` if a rejection was applied, `false` otherwise
/// @details Runs a maximum of two collision checks against @ref Field::KCLMask::REJECTABLE, one
/// with a sphere lying below the kart and one with a sphere lying at the kart's position. If a
/// collision occurs, calls @ref calcCollision() to see if the collision warrants a rejection. If
/// so, the kart's up vector is snapped to the collision's tangent vector. If the angle of rejection
/// is very steep, or if the kart's external velocity is downwards, updates the kart's position
/// along the tangent direction based off a speed-dependent scalar.
bool KartReject::calcRejection() {
    Field::CollisionInfo colInfo;
    Field::KCLTypeMask mask;
    auto &status = KartObjectProxy::status();
    status.resetBit(eStatus::NoSparkInvisibleWall);
    EGG::Vector3f upperPos = pos() + bodyUp() * 100.0f;
    f32 posOffset = 100.0f;
    f32 radius = posOffset;
    auto *colDir = Field::CollisionDirector::Instance();
    EGG::Vector3f up = mainRot().rotateVector(EGG::Vector3f::ey);

    for (size_t i = 0; i < 2; ++i) {
        EGG::Vector3f lowerPos = pos() + (-posOffset * scale().y) * up;

        if (!colDir->checkSphereFullPush(radius, lowerPos, upperPos, Field::KCLMask::REJECTABLE,
                    &colInfo, &mask, 0)) {
            if (i == 0) {
                posOffset = 0.0f;
            }

            continue;
        }

        EGG::Vector3f tangentOff = EGG::Vector3f::zero;

        if (!calcCollision(colInfo, mask, tangentOff)) {
            continue;
        }

        move()->setUp(move()->up() + (tangentOff - move()->up()));
        move()->setSmoothedUp(move()->up());

        bool isSteepTangent = tangentOff.dot(EGG::Vector3f::ey) < -0.17f;
        if (isSteepTangent || extVel().y < 0.0f || status.onBit(eStatus::NoSparkInvisibleWall)) {
            colInfo.tangentOff += lowerPos;

            f32 yOffset = bsp().offsetY * scale().y;
            f32 speedScalar = isSteepTangent ?
                    1.0f :
                    static_cast<f32>(static_cast<f64>(EGG::Mathf::abs(speed()) * 0.01f) - 0.3);
            speedScalar = std::clamp(speedScalar, 0.0f, 1.0f);

            EGG::Vector3f posOffset =
                    colInfo.tangentOff + -radius * tangentOff + yOffset * tangentOff;
            posOffset.y += move()->hopPosY();
            posOffset -= pos();
            setPos(pos() + posOffset * speedScalar);
        }

        EGG::Vector3f newDir = move()->lastDir().perpInPlane(move()->smoothedUp(), true);
        move()->setDir(newDir);
        move()->setIntVelDir(newDir);

        return true;
    }

    return false;
}

} // namespace Kinoko::Kart
