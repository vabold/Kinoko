#pragma once

#include <egg/math/Vector.hh>

#include <algorithm>

namespace Kinoko::System {

/// @brief Converts a raw stick input into the range used by @ref RaceInputState
/// @param rawStick The raw stick input in the range `[0, 14]` to convert
/// @return The converted input in the range  `[-1.0f, 1.0f]`
[[nodiscard]] static constexpr f32 RawStickToState(u8 rawStick) {
    return (static_cast<f32>(rawStick) - 7.0f) / 7.0f;
}

/// @brief Generates an array of the 15 discrete stick values in the range `[-1.0f, 1.0f]`
/// @return An array of the 15 discrete stick values in the range `[-1.0f, 1.0f]`
[[nodiscard]] consteval std::array<f32, 15> StickStates() {
    std::array<f32, 15> states{};
    for (size_t i = 0; i < states.size(); ++i) {
        states[i] = RawStickToState(static_cast<u8>(i));
    }
    return states;
}

/// @brief Describes the type of trick input being pressed on the controller
enum class Trick {
    None = 0,  ///< No trick input
    Up = 1,    ///< An up trick
    Down = 2,  ///< A down trick
    Left = 3,  ///< A left side trick
    Right = 4, ///< A right side trick
};

/// @brief The face buttons tracked by @ref RaceInputState::buttons
/// @warning Normally, @ref eButton::Drift is only set if the brake/drift button is pressed while
/// accelerating. If you manually toggle this bit in the ghost data, the game will register a hop
/// regardless of whether or not the acceleration button is pressed, thus allowing the player to hop
/// while at a standstill. This can lead to "successful" synchronization of ghosts which could not
/// have been created legitimately in the first place.
enum class eButton {
    Accelerate = 0, ///< The accelerate button
    Brake = 1,      ///< The brake/drift button
    Item = 2,       ///< The item button
    Drift = 3,      ///< Set when the brake/drift button is pressed while accelerating
};

/// @brief A bitfield of @ref eButton that represents the face buttons being pressed
typedef EGG::TBitFlag<u16, eButton> Buttons;

/// @brief Represents the state of controller inputs
struct RaceInputState {
    Buttons buttons;     ///< A bitfield of the buttons being pressed
    u16 buttonsRaw;      ///< Raw representation of button presses
    EGG::Vector2f stick; ///< The X and Y components of the analog stick `[-1.0f, 1.0f]`
    u8 stickXRaw;        ///< The integer X component of the analog stick `[0, 14]`
    u8 stickYRaw;        ///< The integer Y component of the analog stick `[0, 14]`
    Trick trick;         ///< The current @ref Trick being performed
    u8 trickRaw;         ///< Raw representation of the trick being performed

    /// @brief Constructor that initializes the input state by resetting all values
    RaceInputState() {
        reset();
    }

    /// @brief Default virtual destructor
    virtual ~RaceInputState() = default;

    /// @addr{0x8051E85C}
    /// @brief Resets the input state to its default values
    /// @details Sets @ref buttons, @ref buttonsRaw, and @ref stick to zero. Sets @ref stickXRaw and
    /// @ref stickYRaw to 7. Sets @ref trick to @ref Trick::None and @ref trickRaw to zero.
    void reset() {
        buttons.makeAllZero();
        buttonsRaw = 0;
        stick = EGG::Vector2f::zero;
        stickXRaw = stickYRaw = 7;
        trick = Trick::None;
        trickRaw = 0;
    }

    /// @brief Checks if the input state is valid
    /// @return `true` if the input state is valid, `false` otherwise
    /// @details The input state is valid if no invalid buttons are being pressed, the stick values
    /// are one of 15 discrete values, and the trick bit is one of the 5 valid values.
    [[nodiscard]] bool isValid() const {
        bool isValid = isButtonsValid();
        isValid = isValid && IsStickValid(stick.x);
        isValid = isValid && IsStickValid(stick.y);
        isValid = isValid && isTrickValid();

        return isValid;
    }

    /// @brief Checks if there are any invalid buttons
    /// @return `true` if no invalid buttons are present, `false` otherwise
    /// @details Validation with the previous input state doesn't happen because it doesn't exist.
    /// Therefore, we cannot check here if e.g. the drift button is pressed when it shouldn't be.
    [[nodiscard]] bool isButtonsValid() const {
        return buttons.withoutBit(eButton::Accelerate, eButton::Brake, eButton::Item,
                              eButton::Drift)
                       .getDirect() == 0;
    }

    /// @brief Checks if the trick input is valid
    /// @return `true` if the trick input is valid, `false` otherwise
    [[nodiscard]] bool isTrickValid() const {
        switch (trick) {
        case Trick::None:
        case Trick::Up:
        case Trick::Down:
        case Trick::Left:
        case Trick::Right:
            return true;
        default:
            return false;
        }
    }

    /// @brief Checks if the acceleration button is being pressed
    /// @return `true` if the acceleration button is being pressed, `false` otherwise
    [[nodiscard]] bool accelerate() const {
        return buttons.onBit(eButton::Accelerate);
    }

    /// @brief Checks if the brake button is being pressed
    /// @return `true` if the brake button is being pressed, `false` otherwise
    [[nodiscard]] bool brake() const {
        return buttons.onBit(eButton::Brake);
    }

    /// @brief Checks if the item button is being pressed
    /// @return `true` if the item button is being pressed, `false` otherwise
    [[nodiscard]] bool item() const {
        return buttons.onBit(eButton::Item);
    }

    /// @brief Checks if the drift bit is set (brake/drift pressed while accelerating)
    /// @return `true` if the drift bit is set, `false` otherwise
    [[nodiscard]] bool drift() const {
        return buttons.onBit(eButton::Drift);
    }

    /// @brief Checks if the up trick button is being pressed
    /// @return `true` if the up @ref trick button is being pressed, `false` otherwise
    [[nodiscard]] bool trickUp() const {
        return trick == Trick::Up;
    }

    /// @brief Checks if the down trick button is being pressed
    /// @return `true` if the down @ref trick button is being pressed, `false` otherwise
    [[nodiscard]] bool trickDown() const {
        return trick == Trick::Down;
    }

    /// @brief Checks if the provided stick value is within the domain of the physics engine
    /// @param stick The stick value to check
    /// @return `true` if the stick value is valid, `false` otherwise
    /// @details The set of valid stick values is \f$\{\frac{x-7}{7}|0\leq x\leq
    /// 14, x\in\mathbb{Z}\}\f$. It's possible for the stick input to be 8/7 with x = 15, but only
    /// with ghost controllers.
    [[nodiscard]] static bool IsStickValid(f32 stick) {
        return std::ranges::any_of(STICK_STATES, [stick](f32 val) { return stick == val; });
    }

    /// @brief The discrete analog stick inputs in the range `[-1.0f, 1.0f]`
    static constexpr std::array<f32, 15> STICK_STATES = StickStates();
};

} // namespace Kinoko::System
