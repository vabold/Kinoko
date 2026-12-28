#pragma once

#include "game/system/GhostFile.hh"
#include "game/system/RaceInputState.hh"

namespace Kinoko::System {

struct KPadGhostButtonsStream;

/// @brief Describes the type of controller being used
enum class ControlSource {
    Unknown = -1,  ///< No controller
    Core = 0,      ///< WiiMote
    Freestyle = 1, ///< WiiMote + Nunchuk
    Classic = 2,   ///< Classic Controller
    Gamecube = 3,  ///< GameCube Controller
    Ghost = 4,     ///< The inputs are driven by the ghost data
    AI = 5,        ///< CPU player controller
    Host = 6,      ///< Added in Kinoko, represents an external program
};

/// @brief An abstraction for a controller object. It is associated with an input state.
class KPadController {
public:
    KPadController();
    virtual ~KPadController();

    virtual void reset(bool driftIsAuto);
    [[nodiscard]] virtual ControlSource controlSource() const;

    void calc();

    /// @beginSetters

    /// @addr{0x8051F37C}
    /// @brief Sets whether the drift is automatic or manual
    /// @param driftIsAuto `true` for automatic drift, `false` for manual
    void setDriftIsAuto(bool driftIsAuto) {
        m_driftIsAuto = driftIsAuto;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the current race input state
    /// @return The current race input state, @ref m_raceInputState
    [[nodiscard]] const RaceInputState &raceInputState() const {
        return m_raceInputState;
    }

    /// @brief Gets whether the drift is automatic or manual
    /// @return The value of @ref m_driftIsAuto, which is `true` if the drift is automatic, `false`
    /// if manual
    [[nodiscard]] bool driftIsAuto() const {
        return m_driftIsAuto;
    }

    /// @endGetters

protected:
    virtual void calcImpl();

    RaceInputState m_raceInputState; ///< The current inputs from this controller.
    bool m_connected;                ///< Whether the controller is active.
    bool m_driftIsAuto;              ///< True for auto transmission, false for manual.
};

/// @brief The abstraction of a controller object but for ghost playback
/// @details The ghost data buffer is split into three sections: face buttons, analog stick, and the
/// D-Pad. Each section is an array of tuples, where each tuple contains the input state and the
/// duration of that input state. This is used to minimize data consumption given that the user is
/// not changing inputs every frame. The header of the RKG input data section is as follows:
/// Offset | Size    | Description                                         |
///------- | ------- | --------------------------------------------------- |
/// 0x00   | 2 bytes | Count of face button input tuples                   |
/// 0x02   | 2 bytes | Count of analog stick input tuples                  |
/// 0x04   | 2 bytes | Count of D-Pad input tuples                         |
/// 0x06   | 2 bytes | Unknown. Probably padding.                          |
/// 0x08   |         | End of header, beginning of face button input data. |
class KPadGhostController final : public KPadController {
public:
    KPadGhostController();
    ~KPadGhostController() override;

    void reset(bool driftIsAuto) override;
    [[nodiscard]] ControlSource controlSource() const override;

    void readGhostBuffer(const u8 *buffer, bool driftIsAuto);

    /// @beginSetters

    /// @brief Sets whether the controller should accept inputs
    /// @param set `true` to accept inputs, `false` to ignore them
    /// @details Sets @ref m_acceptingInputs accordingly. Set to `true` when the countdown starts
    /// and to `false` when the race scene is destroyed.
    void setAcceptingInputs(bool set) {
        m_acceptingInputs = set;
    }

    /// @endSetters

private:
    void calcImpl() override;

    const u8 *m_ghostBuffer; ///< Pointer to the uncompressed ghost input data buffer
    std::array<KPadGhostButtonsStream *, 3> m_buttonsStreams; ///< Array of ghost input data streams
    bool m_acceptingInputs; ///< Whether the controller is currently accepting inputs
};

/// @brief The abstraction of a controller object but for external usage
/// @details The input state is managed externally by programs interfacing with Kinoko.
class KPadHostController final : public KPadController {
public:
    KPadHostController();
    ~KPadHostController() override;

    void reset(bool driftIsAuto) override;
    [[nodiscard]] ControlSource controlSource() const override;

    bool setInputs(const RaceInputState &state);
    bool setInputs(u16 buttons, const EGG::Vector2f &stick, Trick trick);
    bool setInputs(u16 buttons, f32 stickX, f32 stickY, Trick trick);
    bool setInputsRawStick(u16 buttons, u8 stickXRaw, u8 stickYRaw, Trick trick);
    bool setInputsRawStickZeroCenter(u16 buttons, s8 stickXRaw, s8 stickYRaw, Trick trick);

private:
    void calcImpl() override;

    bool m_prevBrake; ///< `true` if @ref eButton::Brake was held on the previous frame
    bool m_isInDrift; ///< `true` if a drift is in progress, which sets @ref eButton::Drift
};

/// @brief A wrapper class which holds a @ref KPadController and manages a player's input state
class KPad {
public:
    KPad();
    virtual ~KPad();

    void calc();
    void reset();

    /// @beginGetters

    /// @brief Gets the current input state of the pad
    /// @return The current input state of the pad, @ref m_currentInputState
    [[nodiscard]] const RaceInputState &currentState() const {
        return m_currentInputState;
    }

    /// @brief Gets the last input state of the pad
    /// @return The last input state of the pad, @ref m_lastInputState
    [[nodiscard]] const RaceInputState &lastState() const {
        return m_lastInputState;
    }

    /// @brief Checks if the drift is set to automatic
    /// @return `true` if the drift is automatic, `false` otherwise
    [[nodiscard]] bool driftIsAuto() const {
        return m_controller->driftIsAuto();
    }

    /// @endGetters

protected:
    KPadController *m_controller;       ///< Pointer to the associated controller
    RaceInputState m_currentInputState; ///< The current input state of the pad
    RaceInputState m_lastInputState;    ///< Last frame's input state, to determine changes in state
};

/// @brief A specialized KPad for player input, as opposed to CPU players for example
class KPadPlayer final : public KPad {
public:
    KPadPlayer();
    ~KPadPlayer() override;

    void setGhostController(KPadGhostController *controller, const u8 *inputs, bool driftIsAuto);
    void setHostController(KPadHostController *controller, bool driftIsAuto);

    void startGhostProxy();
    void endGhostProxy();

private:
    u8 m_ghostBuffer[RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE]; ///< Buffer storing ghost input data
};

} // namespace Kinoko::System
