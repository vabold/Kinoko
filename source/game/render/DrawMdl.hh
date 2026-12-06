#pragma once

#include "game/render/AnmMgr.hh"

namespace Kinoko::Render {

/// @brief Represents a renderable 3D model
/// @details For the purposes of Kinoko, this is just a wrapper around an @ref AnmMgr, so that we
/// can support objects whose physics rely on animations.
class DrawMdl {
public:
    /// @brief Constructor
    /// @details Initializes @ref m_anmMgr to `nullptr`.
    DrawMdl() : m_anmMgr(nullptr) {}

    /// @brief Destructor
    /// @details Deletes @ref m_anmMgr.
    ~DrawMdl() {
        EGG::egg_delete(m_anmMgr);
    }

    void linkAnims(size_t idx, const Abstract::g3d::ResFile *resFile, const char *name,
            AnmType anmType);

    /// @beginGetters

    /// @brief Gets the model's animation manager
    /// @return A pointer to the model's animation manager, @ref m_anmMgr, or `nullptr` if no
    /// animations have been linked
    [[nodiscard]] AnmMgr *anmMgr() {
        return m_anmMgr;
    }

    /// @endGetters

private:
    AnmMgr *m_anmMgr; ///< The model's animation manager
};

} // namespace Kinoko::Render
