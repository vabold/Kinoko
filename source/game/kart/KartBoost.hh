#pragma once

#include <Common.hh>

#include <array>

namespace Kinoko::Kart {

/// @brief State management for boosts (start boost, mushrooms, mini-turbos)
class KartBoost {
public:
    /// @brief The different types of boosts that can be applied to the kart
    enum class Type {
        MiniTurbo,             ///< Boost applied after a drift, race start, or respawn
        MushroomAndBoostPanel, ///< Using a mushroom or driving over a boost panel
        TrickAndZipper,        ///< Boost applied after landing from a trick or a zipper
        Max,                   ///< The maximum number of boost types, used for array sizing
    };

    KartBoost();
    ~KartBoost();

    [[nodiscard]] bool activate(Type type, s16 frames);
    [[nodiscard]] bool calc();

    void init();

    /// @addr{0x80588E18}
    /// @brief Clears the current boost state
    /// @details Sets all elements in @ref m_active to `false`.
    void resetActive() {
        m_active.fill(false);
    }

    /// @beginGetters

    /// @brief Gets the remaining frames of a boost type
    /// @param type The boost type
    /// @return The remaining frames of the boost type, from @ref m_timers
    [[nodiscard]] s16 timer(Type type) const {
        return m_timers[static_cast<size_t>(type)];
    }

    /// @brief Checks whether a boost type is active
    /// @param type The boost type
    /// @return Whether the boost type is active, from @ref m_active
    [[nodiscard]] bool isActive(Type type) const {
        return m_active[static_cast<size_t>(type)];
    }

    /// @brief Gets the current boost multiplier
    /// @return The current boost multiplier, @ref m_multiplier
    [[nodiscard]] f32 multiplier() const {
        return m_multiplier;
    }

    /// @brief Gets the current boost acceleration
    /// @return The current boost acceleration, @ref m_acceleration
    [[nodiscard]] f32 acceleration() const {
        return m_acceleration;
    }

    /// @brief Gets the current boost speed limit
    /// @return The current boost speed limit, @ref m_speedLimit
    [[nodiscard]] f32 speedLimit() const {
        return m_speedLimit;
    }

    /// @endGetters

private:
    /// @brief The number of boost types, used for array sizing
    static constexpr size_t BOOST_TYPE_COUNT = static_cast<size_t>(Type::Max);

    std::array<s16, BOOST_TYPE_COUNT> m_timers;  ///< Remaining frames for the different boost types
    std::array<bool, BOOST_TYPE_COUNT> m_active; ///< Whether the different boost types are active
    f32 m_multiplier;                            ///< Multiplier applied to vehicle speed
    f32 m_acceleration; ///< Acceleration of the currently active boost type
    f32 m_speedLimit;   ///< Maximum speed while in boost, or -1 if no speed limit is applied
};

} // namespace Kinoko::Kart
