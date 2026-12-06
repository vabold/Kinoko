#include "AnmMgr.hh"

namespace Kinoko::Render {

/// @addr{0x80555750}
/// @brief Constructor
/// @param drawMdl The model that this animation manager belongs to
AnmMgr::AnmMgr(DrawMdl *drawMdl) : m_parent(drawMdl) {}

/// @brief Default destructor
AnmMgr::~AnmMgr() = default;

/// @addr{0x8055597C}
/// @brief Adds an animation to the manager's list of animations
/// @param idx The index to link the animation with
/// @param resFile The resource file containing the animation
/// @param name The name of the animation within the resource file
/// @param anmType The type of the animation
/// @details Kinoko only needs CHR0 animations for synchronization, so other types are ignored.
void AnmMgr::linkAnims(size_t idx, const Abstract::g3d::ResFile *resFile, const char *name,
        AnmType anmType) {
    // For now, we only care about Chr
    switch (anmType) {
    case AnmType::Chr:
        m_anmList.emplace_back(resFile->resAnmChr(name), anmType, idx);
        break;
    default:
        break;
    }
}

/// @addr{0x805573CC}
/// @brief Plays the animation at the specified index
/// @param frame The frame to start the animation at (unused)
/// @param rate The playback rate of the animation (unused)
/// @param idx The index of the animation in the manager's list of animations
/// @details Sets the active CHR0 animation. Since Kinoko only needs each animation's frame count,
/// the animation's frame is never advanced.
void AnmMgr::playAnim(f32 /*frame*/, f32 /*rate*/, size_t idx) {
    ASSERT(idx < m_anmList.size());
    AnmNodeChr *&activeChrAnim = m_activeAnims[static_cast<size_t>(AnmType::Chr)];
    activeChrAnim = &(*std::next(m_anmList.begin(), idx));
}

} // namespace Kinoko::Render
