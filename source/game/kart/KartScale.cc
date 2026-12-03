#include "KartScale.hh"

#include "game/kart/KartObjectManager.hh"

#include <abstract/g3d/ResAnmChr.hh>

namespace Kinoko::Kart {

/// @addr{0x8056AD44}
/// @brief Constructor
/// @param stats The kart's stats
/// @details Calls @ref reset() to initialize the kart's scale-related properties to their default
/// values. Also initializes @ref m_scaleTarget based on a lookup table and the kart's shrink and
/// mega scale stats.
KartScale::KartScale(const KartParam::Stats &stats) {
    reset();

    for (u16 i = 0; i < m_scaleTarget.size(); ++i) {
        m_scaleTarget[i] = BASE_SCALE_TARGET[i];

        switch (i) {
        case 1:
            m_scaleTarget[i] = stats.shrinkScale;
            break;
        case 2:
            m_scaleTarget[i] = stats.megaScale;
            break;
        default:
            break;
        }
    }
}

/// @addr{0x8056B5A8}
/// @brief Default virtual destructor
KartScale::~KartScale() = default;

/// @addr{0x8056AF10}
/// @brief Resets the kart's scale-related properties to their default values
/// @details Sets @ref m_shrinkType to @ref ThunderScaleType::None and @ref m_crushState to @ref
/// CrushState::None. Sets @ref m_shrinkScale and @ref m_pressScale to the unit vector. Resets @ref
/// m_shrinkOffset and @ref m_shrinkRate to zero. Sets @ref m_calcShrink and @ref m_calcCrush to
/// `false`. Sets @ref m_shrinkAnmFrame and @ref m_uncrushAnmFrame to zero.
void KartScale::reset() {
    m_shrinkType = ThunderScaleType::None;
    m_shrinkScale = EGG::Vector3f::unit;
    m_shrinkOffset.setZero();
    m_shrinkRate.setZero();
    m_calcShrink = false;
    m_shrinkAnmFrame = 0.0f;
    m_crushState = CrushState::None;
    m_calcCrush = false;
    m_uncrushAnmFrame = 0.0f;
    m_pressScale = EGG::Vector3f::unit;
}

/// @addr{0x8056B218}
/// @brief Every frame, calculates the kart's current shrink and crush scales
/// @details Dispatches to @ref calcShrink() and @ref calcCrush() to handle shrink and crush
/// scaling.
void KartScale::calc() {
    calcShrink();
    calcCrush();
}

/// @addr{0x8056B060}
/// @brief Called when the kart starts being crushed
/// @details Sets @ref m_crushState to @ref CrushState::Crush, resets the press scale to the
/// default value, resets @ref m_uncrushAnmFrame to zero, and marks that crush updates should be
/// performed by setting @ref m_calcCrush to `true`.
void KartScale::startCrush() {
    m_crushState = CrushState::Crush;
    m_pressScale = EGG::Vector3f::unit;
    m_uncrushAnmFrame = 0.0f;
    m_calcCrush = true;
}

/// @addr{0x8056B094}
/// @brief Called when the kart finishes being crushed
/// @details Sets @ref m_crushState to @ref CrushState::Uncrush, resets the uncrush animation
/// framecounter, and marks that crush updates should be performed. It also sets the press
/// scale, which will get overwritten in @ref calcCrush() on the following frame. It's set here
/// so that @ref KartMove::calcScale() can snap the kart's scale to the correct value on the
/// current frame.
void KartScale::endCrush() {
    m_crushState = CrushState::Uncrush;
    m_pressScale = EGG::Vector3f(1.0f, CRUSH_SCALE, 1.0f);
    m_uncrushAnmFrame = 0.0f;
    m_calcCrush = true;
}

/// @addr{0x8056AFB4}
/// @brief Initiates the kart's shrink or Mega Mushroom grow animation
/// @param inMega Indicates whether the shrink/grow animation is due to a Mega Mushroom
/// @details Sets @ref m_shrinkType to @ref ThunderScaleType::ScaleDown if `inMega` is `false`,
/// otherwise @ref ThunderScaleType::ScaleMegaUp. Resets @ref m_shrinkAnmFrame to zero and sets
/// @ref m_calcShrink to `true`. Calculates the necessary @ref m_shrinkRate and @ref m_shrinkOffset
/// to map the shrink animation's progress to the kart's real world scale.
void KartScale::startShrink(bool inMega) {
    m_shrinkType = inMega ? ThunderScaleType::ScaleMegaUp : ThunderScaleType::ScaleDown;
    m_shrinkAnmFrame = 0.0f;
    m_calcShrink = true;
    size_t typeIdx = static_cast<size_t>(m_shrinkType);
    f32 target = m_scaleTarget[typeIdx];
    m_shrinkRate = (EGG::Vector3f(target, target, target) - m_shrinkScale) /
            (BASE_SCALE_TARGET[typeIdx] - BASE_SCALE_START[typeIdx]);
    m_shrinkOffset = m_shrinkScale - m_shrinkRate * BASE_SCALE_START[typeIdx];
}

/// @addr{0x8056B168}
/// @brief Ends the kart's shrink animation, returning it to its normal scale
/// @param inMega Indicates whether the shrink animation is due to a Mega Mushroom
/// @details Sets @ref m_shrinkType to @ref ThunderScaleType::ScaleUp if `inMega` is `false`,
/// otherwise @ref ThunderScaleType::ScaleMegaDown. Resets @ref m_shrinkAnmFrame to zero and sets
/// @ref m_calcShrink to `true`. Calculates the necessary @ref m_shrinkRate and @ref m_shrinkOffset
/// to map the shrink animation's progress to the kart's real world scale.
void KartScale::endShrink(bool inMega) {
    m_shrinkType = inMega ? ThunderScaleType::ScaleMegaDown : ThunderScaleType::ScaleUp;
    m_shrinkAnmFrame = 0.0f;
    m_calcShrink = true;
    size_t typeIdx = static_cast<size_t>(m_shrinkType);
    f32 target = m_scaleTarget[typeIdx];
    m_shrinkRate = (EGG::Vector3f(target, target, target) - m_shrinkScale) /
            (BASE_SCALE_TARGET[typeIdx] - BASE_SCALE_START[typeIdx]);
    m_shrinkOffset = m_shrinkScale - m_shrinkRate * BASE_SCALE_START[typeIdx];
}

/// @brief Calculates the kart's current shrink animation scale based on its shrink state
/// @details Early returns if @ref m_calcShrink is `false` (i.e. the kart is not
/// shrinking/unshrinking). Gets the appropriate animation based on the @ref m_shrinkType and
/// updates the kart's scale accordingly.
void KartScale::calcShrink() {
    if (!m_calcShrink) {
        return;
    }

    const Abstract::g3d::ResAnmChr *scaleAnm = nullptr;
    if (m_shrinkType == ThunderScaleType::ScaleUp) {
        scaleAnm = KartObjectManager::ThunderScaleUpAnmChr();
    } else if (m_shrinkType == ThunderScaleType::ScaleDown) {
        scaleAnm = KartObjectManager::ThunderScaleDownAnmChr();
    } else {
        PANIC("Invalid scale type");
    }
    ASSERT(scaleAnm);

    auto anmResult = scaleAnm->getAnmResult(m_shrinkAnmFrame, 0);
    m_shrinkScale = m_shrinkOffset + m_shrinkRate * anmResult.scale();

    m_shrinkAnmFrame += 1.0f;
    if (m_shrinkAnmFrame > scaleAnm->frameCount()) {
        m_calcShrink = false;
        m_shrinkScale.set(m_scaleTarget[static_cast<size_t>(m_shrinkType)]);
        m_shrinkOffset.setZero();
        m_shrinkRate.setZero();
    }
}

/// @addr{0x8056B45C}
/// @brief Calculates the kart's current crush animation scale based on its crush state
/// @details When the kart gets crushed, this function decreases its Y-scale by `0.2f` each frame
/// until it reaches the fully squished scale (`0.3f`). When the kart is uncrushed, it interpolates
/// the scale back toward its normal value based on the uncrush animation frame.
void KartScale::calcCrush() {
    constexpr f32 SCALE_SPEED = 0.2f;

    if (!m_calcCrush || m_crushState == CrushState::None) {
        return;
    }

    if (m_crushState == CrushState::Crush) {
        m_pressScale.y -= SCALE_SPEED;
        if (m_pressScale.y < CRUSH_SCALE) {
            m_pressScale.y = CRUSH_SCALE;
            m_calcCrush = false;
        }
    } else {
        m_pressScale = GetPressAnmScale(m_uncrushAnmFrame);

        const auto *scaleAnm = KartObjectManager::PressScaleUpAnmChr();
        ASSERT(scaleAnm);

        if (++m_uncrushAnmFrame > static_cast<f32>(scaleAnm->frameCount())) {
            m_calcCrush = false;
        }
    }
}

/// @addr{0x8056ACF4}
/// @brief Fetches the scale of the uncrush animation at the given frame
/// @param frame The frame of the press animation to fetch the scale for
/// @return The scale of the press animation at the given frame
EGG::Vector3f KartScale::GetPressAnmScale(f32 frame) {
    const auto *scaleAnm = KartObjectManager::PressScaleUpAnmChr();
    ASSERT(scaleAnm);
    return scaleAnm->getAnmResult(frame, 0).scale();
}

} // namespace Kinoko::Kart
