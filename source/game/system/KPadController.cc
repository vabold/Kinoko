#include "KPadController.hh"

#include "game/system/KPadGhostButtonsStream.hh"

#include <cstring>

namespace Kinoko::System {

/// @addr{0x8051EBA8}
/// @brief Constructor
KPadController::KPadController() : m_connected(false) {}

/// @brief Default virtual destructor
KPadController::~KPadController() = default;

/// @brief Resets the state of the controller
/// @param driftIsAuto `true` for auto transmission, `false` for manual (unused)
/// @details No-op for the base class.
void KPadController::reset(bool /*driftIsAuto*/) {}

/// @addr{0x8051CE7C}
/// @brief Gets the source of the control input
/// @return The source of the control input, @ref ControlSource::Unknown for the base class
ControlSource KPadController::controlSource() const {
    return ControlSource::Unknown;
}

/// @addr{0x8051ED14}
/// @brief Runs every frame to update the controller state for the current frame
void KPadController::calc() {
    calcImpl();
}

/// @brief Responsible for handling the current frame's input state calculation
void KPadController::calcImpl() {}

/// @addr{0x80520730}
/// @brief Default constructor that creates streams for the buttons, trick buttons, and analog
/// stick
/// @details Initializes @ref m_acceptingInputs to `false`.
KPadGhostController::KPadGhostController() : m_ghostBuffer(nullptr), m_acceptingInputs(false) {
    m_buttonsStreams[0] = EGG::egg_new<KPadGhostFaceButtonsStream>();
    m_buttonsStreams[1] = EGG::egg_new<KPadGhostDirectionButtonsStream>();
    m_buttonsStreams[2] = EGG::egg_new<KPadGhostTrickButtonsStream>();
}

/// @addr{0x80520924}
/// @brief Destructor that frees the button streams
KPadGhostController::~KPadGhostController() {
    EGG::egg_delete(m_buttonsStreams[0]);
    EGG::egg_delete(m_buttonsStreams[1]);
    EGG::egg_delete(m_buttonsStreams[2]);
}

/// @addr{0x80520998}
/// @copybrief KPadController::reset()
/// @param driftIsAuto Indicates whether the controller should be set to auto drift mode
/// @details Sets @ref m_driftIsAuto based on the provided boolean. Resets the current input state
/// and all button streams. Finally, resets @ref m_acceptingInputs to `false` and @ref m_connected
/// to `true`.
void KPadGhostController::reset(bool driftIsAuto) {
    m_driftIsAuto = driftIsAuto;
    m_raceInputState.reset();

    for (auto &stream : m_buttonsStreams) {
        stream->currentSequence = 0;
        stream->readSequenceFrames = 0;
        stream->state = 1;
    }

    m_acceptingInputs = false;
    m_connected = true;
}

/// @addr{0x8052282C}
/// @copybrief KPadController::controlSource()
/// @return The source of the control input, @ref ControlSource::Ghost
ControlSource KPadGhostController::controlSource() const {
    return ControlSource::Ghost;
}

/// @addr{Inlined in 0x80521844}
/// @brief Splits the ghost input data sections into their associated button streams
/// @param buffer The uncompressed input data buffer from the ghost RKG file
/// @param driftIsAuto `true` for auto transmission, `false` for manual
/// @details Sets @ref m_ghostBuffer to the provided `buffer` and @ref m_driftIsAuto to the provided
/// boolean. Creates a @ref EGG::Stream for the entire ghost input data section. Reads the number of
/// face, direction, and trick tuples. Splits the @ref EGG::Stream into separate streams for face,
/// direction, and trick inputs, with each stream's length corresponding to the number of tuples
/// read earlier.
void KPadGhostController::readGhostBuffer(const u8 *buffer, bool driftIsAuto) {
    constexpr u32 SEQUENCE_SIZE = 0x2;

    m_ghostBuffer = buffer;
    m_driftIsAuto = driftIsAuto;

    EGG::RamStream stream = EGG::RamStream(buffer, RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE);

    u16 faceCount = stream.read_u16();
    u16 directionCount = stream.read_u16();
    u16 trickCount = stream.read_u16();

    stream.skip(2);

    m_buttonsStreams[0]->buffer = stream.split(faceCount * SEQUENCE_SIZE);
    m_buttonsStreams[1]->buffer = stream.split(directionCount * SEQUENCE_SIZE);
    m_buttonsStreams[2]->buffer = stream.split(trickCount * SEQUENCE_SIZE);
}

/// @addr{0x80520B9C}
/// @brief Fetches all input data from the ghost buffer streams and updates the race input state
/// @details This function early returns if @ref m_ghostBuffer has not been set or if @ref
/// m_acceptingInputs is `false`. Reads the current frame's input from the face, direction, and
/// trick streams and updates @ref m_raceInputState accordingly.
void KPadGhostController::calcImpl() {
    if (!m_ghostBuffer || !m_acceptingInputs) {
        return;
    }

    m_raceInputState.buttons.setDirect(m_buttonsStreams[0]->readFrame());
    u8 sticks = m_buttonsStreams[1]->readFrame();
    m_raceInputState.stickXRaw = sticks >> 4 & 0xF;
    m_raceInputState.stickYRaw = sticks & 0xF;
    m_raceInputState.stick = EGG::Vector2f(RawStickToState(m_raceInputState.stickXRaw),
            RawStickToState(m_raceInputState.stickYRaw));
    m_raceInputState.trickRaw = m_buttonsStreams[2]->readFrame();

    switch (m_raceInputState.trickRaw >> 4) {
    case 1:
        m_raceInputState.trick = Trick::Up;
        break;
    case 2:
        m_raceInputState.trick = Trick::Down;
        break;
    case 3:
        m_raceInputState.trick = Trick::Left;
        break;
    case 4:
        m_raceInputState.trick = Trick::Right;
        break;
    default:
        m_raceInputState.trick = Trick::None;
        break;
    }
}

/// @brief Default constructor
KPadHostController::KPadHostController() : m_prevBrake(false), m_isInDrift(false) {}

/// @brief Default virtual destructor
KPadHostController::~KPadHostController() = default;

/// @copybrief KPadController::reset()
/// @param driftIsAuto Indicates whether the controller should be set to auto drift mode
/// @details Sets @ref m_driftIsAuto based on the provided boolean. Resets @ref m_raceInputState
/// and sets @ref m_connected to `true`.
void KPadHostController::reset(bool driftIsAuto) {
    m_driftIsAuto = driftIsAuto;
    m_raceInputState.reset();
    m_connected = true;
    m_prevBrake = false;
    m_isInDrift = false;
}

/// @copybrief KPadController::controlSource()
/// @return The source of the control input, @ref ControlSource::Host
ControlSource KPadHostController::controlSource() const {
    return ControlSource::Host;
}

/// @brief Sets the inputs of the controller
/// @param state The input state to set
/// @return `true` if the input state is valid, `false` otherwise
bool KPadHostController::setInputs(const RaceInputState &state) {
    return setInputs(state.buttons.getDirect(), state.stick, state.trick);
}

/// @brief Sets the inputs of the controller
/// @param buttons The button inputs
/// @param stick The stick inputs, as a 2D vector
/// @param trick The trick input
/// @return `true` if the input state is valid, `false` otherwise
bool KPadHostController::setInputs(u16 buttons, const EGG::Vector2f &stick, Trick trick) {
    return setInputs(buttons, stick.x, stick.y, trick);
}

/// @brief Sets the inputs of the controller
/// @param buttons The button inputs
/// @param stickX The stick input on the X axis
/// @param stickY The stick input on the Y axis
/// @param trick The trick input
/// @return `true` if the input state is valid, `false` otherwise
bool KPadHostController::setInputs(u16 buttons, f32 stickX, f32 stickY, Trick trick) {
    m_raceInputState.buttons.setDirect(buttons);
    // Drift is determined every frame in calcImpl(), so the host can't set it directly
    m_raceInputState.buttons.resetBit(eButton::Drift);
    m_raceInputState.stick.x = stickX;
    m_raceInputState.stick.y = stickY;
    m_raceInputState.trick = trick;

    return m_raceInputState.isValid();
}

/// @brief Sets the inputs of the controller
/// @param buttons The button inputs
/// @param stickXRaw The 7-centered raw stick input on the X axis
/// @param stickYRaw The 7-centered raw stick input on the Y axis
/// @param trick The trick input
/// @return `true` if the input state is valid, `false` otherwise
/// @details A different name is specified to avoid any ambiguity with the parameters.
bool KPadHostController::setInputsRawStick(u16 buttons, u8 stickXRaw, u8 stickYRaw, Trick trick) {
    return setInputs(buttons, RawStickToState(stickXRaw), RawStickToState(stickYRaw), trick);
}

/// @brief Sets the inputs of the controller
/// @param buttons The button inputs
/// @param stickXRaw The 0-centered raw stick input on the X axis
/// @param stickYRaw The 0-centered raw stick input on the Y axis
/// @param trick The trick input
/// @return `true` if the input state is valid, `false` otherwise
/// @details A different name is specified to avoid any ambiguity with the parameters.
bool KPadHostController::setInputsRawStickZeroCenter(u16 buttons, s8 stickXRaw, s8 stickYRaw,
        Trick trick) {
    return setInputsRawStick(buttons, stickXRaw + 7, stickYRaw + 7, trick);
}

/// @copybrief KPadController::calcImpl()
/// @details Sets @ref eButton::Drift the same way the game does for non-ghost controllers. A drift
/// starts on the frame @ref eButton::Brake is pressed while @ref eButton::Accelerate is held, and
/// continues until either button is released. Pressing @ref eButton::Accelerate while
/// @ref eButton::Brake is already held doesn't start a drift.
void KPadHostController::calcImpl() {
    auto &buttons = m_raceInputState.buttons;
    bool accelerate = buttons.onBit(eButton::Accelerate);
    bool brake = buttons.onBit(eButton::Brake);

    if (!accelerate || !brake) {
        m_isInDrift = false;
    } else if (!m_prevBrake) {
        m_isInDrift = true;
    }

    buttons.changeBit(m_isInDrift, eButton::Drift);
    m_prevBrake = brake;
}

/// @addr{0x80520F64}
/// @brief Constructor
/// @details Initializes the controller pointer to `nullptr` and resets the input state.
KPad::KPad() : m_controller(nullptr) {
    reset();
}

/// @addr{0x805222B4}
/// @brief Default virtual destructor
KPad::~KPad() = default;

/// @addr{0x80521198}
/// @brief Updates @ref m_lastInputState and @ref m_currentInputState to reflect the state of
/// the controller
void KPad::calc() {
    m_lastInputState = m_currentInputState;
    m_currentInputState = m_controller->raceInputState();
}

/// @addr{0x80521110}
/// @brief Resets the controller and its input state
void KPad::reset() {
    if (m_controller) {
        m_controller->reset(m_controller->driftIsAuto());
    }
}

/// @addr{0x805220BC}
/// @brief Default constructor
KPadPlayer::KPadPlayer() = default;

/// @addr{0x805222F4}
/// @brief Default virtual destructor
KPadPlayer::~KPadPlayer() = default;

/// @addr{0x80521844}
/// @brief Sets the ghost controller and copies input data into the ghost buffer
/// @param controller Pointer to the ghost controller to drive this pad
/// @param inputs Pointer to the input data to copy into the ghost buffer
/// @param driftIsAuto Whether the drift is set to automatic
void KPadPlayer::setGhostController(KPadGhostController *controller, const u8 *inputs,
        bool driftIsAuto) {
    m_controller = controller;

    if (inputs) {
        memcpy(m_ghostBuffer, inputs, RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE);
    }

    controller->readGhostBuffer(m_ghostBuffer, driftIsAuto);
}

/// @brief Sets the host controller to drive this pad
/// @param controller Pointer to the host controller to drive this pad
/// @param driftIsAuto Whether the drift is set to automatic
void KPadPlayer::setHostController(KPadHostController *controller, bool driftIsAuto) {
    m_controller = controller;
    m_controller->setDriftIsAuto(driftIsAuto);
}

/// @addr{0x805215D4}
/// @brief Starts the ghost proxy, allowing the ghost controller to accept inputs
/// @details Effectively, this signals when the countdown has started so that inputs should
/// start being read from the ghost buffer.
void KPadPlayer::startGhostProxy() {
    if (!m_controller || m_controller->controlSource() != ControlSource::Ghost) {
        return;
    }

    auto *ghostController = static_cast<KPadGhostController *>(m_controller);
    ghostController->setAcceptingInputs(true);
}

/// @addr{0x80521688}
/// @brief Ends the ghost proxy, preventing the ghost controller from accepting inputs
/// @details Effectively, this signals when the race scene is destroyed.
void KPadPlayer::endGhostProxy() {
    if (!m_controller || m_controller->controlSource() != ControlSource::Ghost) {
        return;
    }

    auto *ghostController = static_cast<KPadGhostController *>(m_controller);
    ghostController->setAcceptingInputs(false);
}

} // namespace Kinoko::System
