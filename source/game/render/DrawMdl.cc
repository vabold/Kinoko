#include "DrawMdl.hh"

namespace Kinoko::Render {

/// @addr{0x8055DDEC}
/// @brief Links an animation to the model's animation manager
/// @param idx The index to link the animation with
/// @param resFile The resource file containing the animation
/// @param name The name of the animation within the resource file
/// @param anmType The type of the animation
/// @details Creates @ref m_anmMgr if it doesn't exist yet.
void DrawMdl::linkAnims(size_t idx, const Abstract::g3d::ResFile *resFile, const char *name,
        AnmType anmType) {
    if (!m_anmMgr) {
        m_anmMgr = EGG::egg_new<AnmMgr>(this);
    }

    m_anmMgr->linkAnims(idx, resFile, name, anmType);
}

} // namespace Kinoko::Render
