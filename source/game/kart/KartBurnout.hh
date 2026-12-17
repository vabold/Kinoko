#pragma once

#include "game/kart/KartObjectProxy.hh"

namespace Kinoko::Kart {

/// @brief Calculates the duration and rotation for a burnout, which occurs when accelerating too
/// long during the race countdown
class KartBurnout : private KartObjectProxy {
public:
    KartBurnout();
    ~KartBurnout() override;

    void start();
    void calc();

    [[nodiscard]] bool isActive() const;

    /// @beginGetters

    /// @brief Gets the current yaw rotation due to burnout
    /// @return The current rotation of the kart due to the burnout, @ref m_yaw
    [[nodiscard]] f32 yaw() const {
        return m_yaw;
    }

    /// @brief Gets the number of frames that have passed since the burnout started
    /// @return The number of frames that have passed since the burnout started, @ref m_timer
    [[nodiscard]] u32 timer() const {
        return m_timer;
    }

    /// @brief Gets the phase of the burnout rotation, used to calculate the yaw
    /// @return The phase of the burnout rotation, used to calculate the yaw, @ref m_phase
    [[nodiscard]] u16 phase() const {
        return m_phase;
    }

    /// @brief Gets the amplitude of the burnout rotation, used to calculate the yaw
    /// @return The amplitude of the burnout rotation, used to calculate the yaw, @ref m_amplitude
    [[nodiscard]] f32 amplitude() const {
        return m_amplitude;
    }

    /// @endGetters

private:
    void calcRotation();
    bool calcEnd(u32 duration);
    void activate();
    void deactivate();

    u32 m_timer;     ///< The number of frames that have passed since the burnout started
    u16 m_phase;     ///< The phase of the burnout rotation, used to calculate the yaw
    f32 m_amplitude; ///< The amplitude of the burnout rotation, used to calculate the yaw
    f32 m_yaw;       ///< The current rotation of the kart due to the burnout
};

} // namespace Kinoko::Kart
