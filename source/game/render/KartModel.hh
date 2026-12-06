#pragma once

#include "game/kart/KartObjectProxy.hh"

/// @brief Pertains to rendering the kart model
namespace Kinoko::Render {

/// @brief Represents the visual model of a vehicle
/// @details Included in Kinoko because it calculates the lean angle of @ref Kart::KartBody, which
/// affects the kart's physics.
class KartModel : Kart::KartObjectProxy {
public:
    KartModel();
    ~KartModel() override;

    void init();
    void calc();

private:
    void calcLeaning();
    void calcLeanAngle();
    void calcLean();
    void initModel(u8 playerIdx, bool isBike);

    bool m_isLeaningLeft;  ///< Set if the vehicle is drifting or turning left
    bool m_isLeaningRight; ///< Set if the vehicle is drifting or turning right
    f32 m_leanAmplitude;   ///< A smoothed magnitude of the stick's X input
    f32 m_leanWobble;      ///< Accumulated lean driven by the stick's X input and burnouts
    f32 m_bodyLeanAngle;   ///< The lean angle applied to the kart's body
    f32 m_bodyLeanStep;    ///< The most that @ref m_bodyLeanAngle can change in one frame
    bool m_isInsideDrift;  ///< Whether the vehicle is an inside-drifting bike
    f32 m_prevBurnoutYaw;  ///< The burnout yaw on the previous frame
};

/// @brief Represents the visual model of a kart
class KartModelKart final : public KartModel {
public:
    KartModelKart();
    ~KartModelKart() override;
};

/// @brief Represents the visual model of a bike
class KartModelBike final : public KartModel {
public:
    KartModelBike();
    ~KartModelBike() override;
};

} // namespace Kinoko::Render
