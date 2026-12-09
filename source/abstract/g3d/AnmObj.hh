#pragma once

#include <Common.hh>

#include <cmath>

// Credit: kiwi515/ogws

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

/// @brief An abstraction of the nw4r g3d library's resource files and animations
namespace Abstract::g3d {

/// @brief What an animation does after its last frame
enum class AnmPolicy : u32 {
    OneTime = 0, ///< Play the animation once
    Loop = 1,    ///< Loop back to the start
    Max = 2,     ///< The number of policies
};

/// @addr{0x800604F0}
/// @brief The play policy for an animation that plays once
/// @param frame The frame to map
/// @return `frame`, unchanged
/// @details The frame isn't clamped, so it keeps counting past the animation's last frame.
[[nodiscard]] inline f32 PlayPolicy_Onetime(f32 /*start*/, f32 /*end*/, f32 frame) {
    return frame;
}

/// @addr{0x80060500}
/// @brief The play policy for an animation that loops
/// @param start The animation's first frame
/// @param end The animation's last frame
/// @param frame The frame to map
/// @return `frame` wrapped into [0, `end` - `start`)
/// @details Only the animation's length is used, so the result starts at 0 rather than at
/// `start`.
/// @warning Panics if `end` isn't greater than `start`.
[[nodiscard]] inline f32 PlayPolicy_Loop(f32 start, f32 end, f32 frame) {
    ASSERT(end > start);

    f32 length = end - start;

    if (frame >= 0.0f) {
        return ::fmodf(frame, length);
    }

    f32 offset = ::fmodf(frame + length, length);

    return offset >= 0.0f ? offset : offset + length;
}

/// @brief A function that maps a frame onto an animation's range, according to an @ref AnmPolicy
/// @param start The animation's first frame
/// @param end The animation's last frame
/// @param frame The frame to map
/// @return The mapped frame
typedef f32 (*PlayPolicyFunc)(f32 start, f32 end, f32 frame);

/// @brief Gets the @ref PlayPolicyFunc for an @ref AnmPolicy
/// @param policy The policy
/// @return The policy's function
[[nodiscard]] inline PlayPolicyFunc GetAnmPlayPolicy(AnmPolicy policy) {
    constexpr size_t count = static_cast<size_t>(AnmPolicy::Max);
    static constexpr PlayPolicyFunc POLICY_TABLE[count] = {
            PlayPolicy_Onetime,
            PlayPolicy_Loop,
    };

    size_t idx = static_cast<size_t>(policy);
    ASSERT(idx < count);
    return POLICY_TABLE[idx];
}

/// @brief Tracks an animation's current frame and playback speed
/// @details Each update advances the frame by the animation's rate times @ref s_baseUpdateRate,
/// then maps it onto the animation's range with its @ref PlayPolicyFunc.
class FrameCtrl {
    /// @brief Saves and restores @ref s_baseUpdateRate when switching contexts
    friend class Host::Context;

public:
    /// @brief Constructor
    /// @param start The animation's first frame
    /// @param end The animation's last frame
    /// @param policy The animation's play policy
    /// @details Starts at frame 0 with a rate of 1.
    FrameCtrl(f32 start, f32 end, PlayPolicyFunc policy)
        : m_frame(0.0f),
          m_updateRate(1.0f),
          m_startFrame(start),
          m_endFrame(end),
          m_playPolicy(policy) {
        ASSERT(m_playPolicy);
    }

    /// @brief Destructor
    ~FrameCtrl() = default;

    /// @brief Advances the animation by one update
    void updateFrame() {
        setFrame(m_updateRate * s_baseUpdateRate + m_frame);
    }

    /// @beginGetters

    /// @brief Gets the current frame
    /// @return The current frame
    [[nodiscard]] f32 frame() const {
        return m_frame;
    }

    /// @brief Gets the playback speed
    /// @return The playback speed
    [[nodiscard]] f32 rate() const {
        return m_updateRate;
    }

    /// @brief Gets the play policy
    /// @return The play policy's function
    [[nodiscard]] PlayPolicyFunc playPolicy() const {
        return m_playPolicy;
    }

    /// @endGetters

    /// @beginSetters

    /// @brief Sets the current frame, after mapping it with the play policy
    /// @param frame The new frame, before mapping
    void setFrame(f32 frame) {
        m_frame = m_playPolicy(m_startFrame, m_endFrame, frame);
    }

    /// @brief Sets the playback speed
    /// @param rate The new playback speed
    void setRate(f32 rate) {
        m_updateRate = rate;
    }

    /// @brief Sets the play policy
    /// @param func The new play policy's function
    /// @warning Panics if `func` is null.
    void setPlayPolicy(PlayPolicyFunc func) {
        ASSERT(func);
        m_playPolicy = func;
    }

    /// @endSetters

private:
    f32 m_frame;                 ///< The current frame
    f32 m_updateRate;            ///< The playback speed
    const f32 m_startFrame;      ///< The animation's first frame
    const f32 m_endFrame;        ///< The animation's last frame
    PlayPolicyFunc m_playPolicy; ///< Maps each new frame onto the animation's range

    static inline f32 s_baseUpdateRate = 1.0f; ///< The playback speed shared by every animation
};

} // namespace Abstract::g3d

} // namespace Kinoko
