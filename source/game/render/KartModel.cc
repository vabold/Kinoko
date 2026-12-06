#include "KartModel.hh"

#include "game/kart/KartBody.hh"
#include "game/kart/KartMove.hh"
#include "game/kart/KartParam.hh"
#include "game/kart/KartState.hh"

#include "game/system/KPadController.hh"
#include "game/system/RaceConfig.hh"

#include <egg/math/Math.hh>

namespace Kinoko::Render {

/// @brief Constructor
/// @details Sets @ref m_isLeaningLeft and @ref m_isLeaningRight to `false`, @ref m_leanAmplitude
/// to `1.0f`, and the remaining lean values to zero.
KartModel::KartModel() {
    m_isLeaningLeft = false;
    m_isLeaningRight = false;
    m_leanWobble = 0.0f;
    m_leanAmplitude = 1.0f;
    m_bodyLeanAngle = 0.0f;
    m_bodyLeanStep = 0.0f;
    m_prevBurnoutYaw = 0.0f;
}

/// @brief Default virtual destructor
KartModel::~KartModel() = default;

/// @addr{0x807C8758}
/// @brief Initializes the model
/// @details Calls @ref initModel() and resets @ref m_prevBurnoutYaw to zero.
void KartModel::init() {
    initModel(param()->playerIdx(), isBike());

    m_prevBurnoutYaw = 0.0f;
}

/// @addr{0x807CB360}
/// @brief Every frame, updates the model
/// @details Kinoko only implements the parts that affect physics, so this just calls
/// @ref calcLean().
void KartModel::calc() {
    calcLean();
}

/// @addr{0x807CB198}
/// @brief Determines which direction the vehicle is leaning
/// @details The vehicle only leans while drifting, or while charging a stand-still mini-turbo
/// with the stick held left or right. It leans in the hop direction if there is one, and
/// otherwise in the stick direction.
void KartModel::calcLeaning() {
    m_isLeaningRight = false;
    m_isLeaningLeft = false;
    auto &status = KartObjectProxy::status();

    bool turnInput = status.onBit(Kart::eStatus::StickLeft, Kart::eStatus::StickRight);
    if (state()->isDrifting() || (status.onBit(Kart::eStatus::ChargingSSMT) && turnInput)) {
        if (hopStickX() == 1) {
            m_isLeaningLeft = true;
        } else {
            if (hopStickX() == -1) {
                m_isLeaningRight = true;
            } else if (status.offBit(Kart::eStatus::StickLeft)) {
                m_isLeaningRight = true;
            } else {
                m_isLeaningLeft = true;
            }
        }
    }
}

/// @addr{0x807CD32C}
/// @brief Calculates the vehicle's lean angle and applies it to @ref Kart::KartBody
/// @details
/// - **Burnout:** during a burnout, @ref m_leanAmplitude is set to 1 and @ref m_leanWobble is
/// nudged by the change in burnout yaw. Otherwise, @ref m_leanWobble decays by 10% per frame.
/// - **Stick:** @ref m_leanWobble is nudged in the stick's X direction, unless the kart is frozen
/// while respawning on N64 Sherbet Land. @ref m_leanAmplitude moves towards the stick's X
/// magnitude, more slowly while in a cannon. @ref m_leanWobble is then pulled back into
/// `[-m_leanAmplitude, m_leanAmplitude]`.
/// - **Target angle:** for bikes, the target is `-m_leanWobble` scaled by 5 (inside-drifting
/// bike drifting), 20 (outside-drifting bike drifting), or 15 (not drifting), and then nudged by
/// 5 (inside-drifting) or 10 (outside-drifting) in the leaning direction. For karts, the target
/// is -5 when leaning right and 5 otherwise.
/// - **Body angle:** @ref m_bodyLeanAngle moves towards the target by at most
/// @ref m_bodyLeanStep, which is 10% of the scale above (1.5 for karts). The result is applied
/// via @ref Kart::KartBody::setLeanAngle().
/// @note In the base game, this is a virtual function, but no derived class overrides it. For the
/// purposes of Kinoko, we can devirtualize.
void KartModel::calcLeanAngle() {
    const auto &status = KartObjectProxy::status();

    if (status.onBit(Kart::eStatus::Burnout)) {
        m_leanAmplitude = 1.0f;

        f32 yaw = move()->burnout().yaw();
        f32 fVar2 = yaw + 75.0f * (yaw - m_prevBurnoutYaw);
        f32 wobbleDelta = std::min(0.2f, 0.04f * EGG::Mathf::abs(fVar2));
        wobbleDelta = fVar2 > 0.0f ? wobbleDelta : -wobbleDelta;

        m_prevBurnoutYaw = yaw;
        m_leanWobble += wobbleDelta;
    } else {
        m_prevBurnoutYaw = 0.0f;
        m_leanWobble *= 0.9f;
    }

    bool frozenInIce =
            System::RaceConfig::Instance()->raceScenario().course == Course::N64_Sherbet_Land &&
            status.onBit(Kart::eStatus::InRespawn, Kart::eStatus::AfterRespawn);
    f32 xStick = frozenInIce ? 0.0f : inputs()->currentState().stick.x;
    bool isInCannon = status.onBit(Kart::eStatus::InCannon);
    f32 fVar2 = isInCannon ? 0.02f : 0.1f;

    f32 prevLeanWobble = m_leanWobble;
    if (xStick <= 0.2f) {
        if (xStick < -0.2f) {
            m_leanWobble -= fVar2;
        }
    } else {
        m_leanWobble += fVar2;
    }

    xStick = EGG::Mathf::abs(xStick);

    if (isInCannon) {
        xStick *= 0.8f;
        fVar2 = 0.05f;
    }

    m_leanAmplitude += fVar2 * (xStick - m_leanAmplitude);

    if (prevLeanWobble < -m_leanAmplitude || m_leanAmplitude < prevLeanWobble) {
        if (-m_leanAmplitude <= m_leanWobble) {
            if (m_leanAmplitude < m_leanWobble) {
                m_leanWobble -= 0.1f;
            }
        } else {
            m_leanWobble += 0.1f;
        }
    } else if (-m_leanAmplitude <= m_leanWobble) {
        m_leanWobble = std::min(m_leanAmplitude, m_leanWobble);
    } else {
        m_leanWobble = -m_leanAmplitude;
    }

    f32 dVar13 = m_leanWobble;

    if (isBike()) {
        if (state()->isDrifting()) {
            dVar13 = m_isInsideDrift ? 5.0f : 20.0f;
        } else {
            dVar13 = 15.0f;
        }
    } else {
        dVar13 = 15.0f;
    }

    f32 targetBodyLeanAngle = 0.0f;
    m_bodyLeanStep = dVar13 * 0.1f;

    if (isBike()) {
        targetBodyLeanAngle = -m_leanWobble * dVar13;

        if (m_isLeaningLeft) {
            targetBodyLeanAngle += m_isInsideDrift ? 5.0f : 10.0f;
        } else if (m_isLeaningRight) {
            targetBodyLeanAngle -= m_isInsideDrift ? 5.0f : 10.0f;
        }
    } else {
        if (!m_isLeaningLeft && m_isLeaningRight) {
            targetBodyLeanAngle -= 5.0f;
        } else {
            targetBodyLeanAngle += 5.0f;
        }
    }

    if (targetBodyLeanAngle <= m_bodyLeanAngle) {
        m_bodyLeanAngle -= m_bodyLeanStep;
        m_bodyLeanAngle = std::max(m_bodyLeanAngle, targetBodyLeanAngle);
    } else {
        m_bodyLeanAngle += m_bodyLeanStep;
        m_bodyLeanAngle = std::min(m_bodyLeanAngle, targetBodyLeanAngle);
    }

    body()->setLeanAngle(m_bodyLeanAngle);
}

/// @addr{0x807CB530}
/// @brief Updates the vehicle's lean
/// @details Calls @ref calcLeaning() and then @ref calcLeanAngle().
void KartModel::calcLean() {
    calcLeaning();
    calcLeanAngle();
}

/// @addr{0x807C7828}
/// @brief Initializes the model's state for the vehicle
/// @param playerIdx The index of the player (unused)
/// @param isBike Whether the vehicle is a bike (unused)
/// @details For Kinoko, this just sets @ref m_isInsideDrift.
void KartModel::initModel(u8 /*playerIdx*/, bool /*isBike*/) {
    m_isInsideDrift = vehicleType() == Kart::KartParam::Stats::DriftType::Inside_Drift_Bike;
}

/// @addr{0x807C7364}
/// @brief Default constructor
KartModelKart::KartModelKart() = default;

/// @addr{0x807CDD08}
/// @brief Default virtual destructor
KartModelKart::~KartModelKart() = default;

/// @addr{0x807CDCCC}
/// @brief Default constructor
KartModelBike::KartModelBike() = default;

/// @addr{0x807D3F58}
/// @brief Default virtual destructor
KartModelBike::~KartModelBike() = default;

} // namespace Kinoko::Render
