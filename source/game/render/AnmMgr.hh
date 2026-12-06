#pragma once

#include <Types.hh>

#include <abstract/g3d/ResFile.hh>

namespace Kinoko::Render {

class DrawMdl;

/// @brief Types of animations managed by @ref AnmMgr
enum class AnmType : s32 {
    Empty = -1, ///< No animation
    Chr = 0,    ///< Model movement animations
    Clr = 1,    ///< Color changing animations
    Srt = 2,    ///< Texture movement animations
    Pat = 3,    ///< Texture swapping animations
    Shp = 4,    ///< Polygon shape morphing animations

    Max = 5, ///< The number of animation types
};

/// @brief Represents a CHR0 animation bound to a model
class AnmNodeChr {
public:
    /// @brief Constructor
    /// @param anmObjChrRes The CHR0 animation resource to wrap
    /// @param anmType The type of the animation
    /// @param idx The index the animation was linked with
    AnmNodeChr(Abstract::g3d::AnmObjChrRes anmObjChrRes, AnmType anmType, size_t idx)
        : m_anmObjChrRes(anmObjChrRes), m_anmType(anmType), m_idx(idx) {}

    /// @brief Default destructor
    ~AnmNodeChr() = default;

    /// @beginGetters

    /// @addr{0x8055AE90}
    /// @brief Gets the total number of frames in the animation
    /// @return The total number of frames in the animation
    [[nodiscard]] f32 frameCount() const {
        return static_cast<f32>(m_anmObjChrRes.frameCount());
    }

    /// @addr{0x8055ADFC}
    /// @brief Gets the current frame of the animation
    /// @return The current frame of the animation
    [[nodiscard]] f32 frame() const {
        return m_anmObjChrRes.frame();
    }

    /// @endGetters

private:
    Abstract::g3d::AnmObjChrRes m_anmObjChrRes; ///< The underlying animation resource
    [[maybe_unused]] AnmType m_anmType;         ///< The type of the animation
    [[maybe_unused]] size_t m_idx;              ///< The index the animation was linked with
};

/// @brief Manages the animations bound to a model
class AnmMgr {
public:
    AnmMgr(DrawMdl *drawMdl);
    ~AnmMgr();

    void linkAnims(size_t idx, const Abstract::g3d::ResFile *resFile, const char *name,
            AnmType anmType);
    void playAnim(f32 frame, f32 rate, size_t idx);

    /// @beginGetters

    /// @addr{0x80557340}
    /// @brief Gets the active animation of the specified type
    /// @param anmType The type of the animation
    /// @return A pointer to the active animation of the specified type
    /// @pre An animation of the specified type must have been played via @ref playAnim()
    [[nodiscard]] const AnmNodeChr *activeAnim(AnmType anmType) const {
        return m_activeAnims[static_cast<size_t>(anmType)];
    }

    /// @endGetters

private:
    [[maybe_unused]] const DrawMdl *const m_parent; ///< The model this manager belongs to
    alloc_list<AnmNodeChr> m_anmList;               ///< Every animation linked to the manager

    /// @brief The active animation for each animation type
    /// @details In the base game, the array has 4 entries, so @ref AnmType::Shp animations are not
    /// tracked.
    std::array<AnmNodeChr *, static_cast<size_t>(AnmType::Max) - 1> m_activeAnims;
};

} // namespace Kinoko::Render
