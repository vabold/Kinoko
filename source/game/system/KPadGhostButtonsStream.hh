#pragma once

#include <egg/util/Stream.hh>

namespace Kinoko::System {

/// @brief Represents a stream of button inputs from a ghost file
/// @details Inputs are stored in a 2 byte tuple of the form `(input state, duration)`, where the
/// input state is the first byte and the duration (in frames) is the second byte. When fetching a
/// frame's input, this struct is responsible for tracking how much time has elapsed in the current
/// tuple and detecting when the next tuple should be read.
struct KPadGhostButtonsStream {
    EGG::RamStream buffer;  ///< The underlying buffer storing the button input tuples
    u32 currentSequence;    ///< The current input sequence being read
    u16 readSequenceFrames; ///< The number of frames elapsed in the current input tuple
    u32 state;              ///< The state of the stream (1 = active, 2 = end-of-stream)

    /// @brief Default constructor
    KPadGhostButtonsStream() : currentSequence(std::numeric_limits<u32>::max()), state(2) {}

    /// @brief Default virtual destructor
    virtual ~KPadGhostButtonsStream() = default;

    /// @addr{0x8052502C} @addr{0x80524FC4}
    /// @brief Checks if the current tuple's duration has elapsed, meaning the next tuple should be
    /// read
    /// @return `true` if the next tuple should be read, `false` otherwise
    [[nodiscard]] virtual bool readIsNewSequence() const {
        return readSequenceFrames >= (currentSequence & 0xFF);
    }

    /// @addr{0x80525024} @addr{0x80524FBC}
    /// @brief Reads the current input value from the sequence
    /// @return The current input value from the @ref currentSequence tuple
    [[nodiscard]] virtual u8 readVal() const {
        return currentSequence >> 8;
    }

    /// @addr{0x80520D4C} @addr{0x80522C5C} @addr{0x80522F40}
    /// @brief Reads the data from the corresponding tuple in the buffer
    /// @return The input value for the current frame
    /// @details If the stream is not active (@ref state is not `1`), the function early returns
    /// zero. If @ref currentSequence is uninitialized, then reads the first sequence from the
    /// buffer and resets @ref readSequenceFrames to zero. Otherwise, checks to see if a new
    /// sequence should be read. If so, reads the next sequence from the buffer and resets @ref
    /// readSequenceFrames to zero. Either way, increments @ref readSequenceFrames. Checks to see if
    /// the stream has reached the end of the input buffer this frame and updates @ref state to `2`
    /// if so. Finally, returns the current input value for the frame.
    /// @note In the base game, this is a virtual function, but no derived class overrides this
    /// function. For the purposes of Kinoko, we can devirtualize.
    [[nodiscard]] u8 readFrame() {
        if (state != 1) {
            return 0;
        }

        if (currentSequence == std::numeric_limits<u32>::max()) {
            readSequenceFrames = 0;
            currentSequence = buffer.read_u16();
        } else {
            if (readIsNewSequence()) {
                readSequenceFrames = 0;
                currentSequence = buffer.read_u16();
            }
        }

        ++readSequenceFrames;

        // In the base game, this check normally occurs before a new sequence is read. As a result,
        // the base game does not know that it has run out of inputs until the frame that it tries
        // to access past the last valid input. We stray from this behavior so that we can know when
        // we are on the last frame of input.
        if (buffer.eof() && readIsNewSequence()) {
            state = 2;
        }

        return readVal();
    }
};

/// @brief A specialized stream for button presses (not tricks)
/// @details Reads in the status for acceleration, braking, item usage, and drifting. The button
/// tuples take the following form:
/// Bitmask  | Description
///--------- | -------------
/// 0x0100   | **Accelerating**
/// 0x0200   | **Braking/Drifting**
/// 0x0400   | **Item usage**
/// 0x0800   | Set if braking/drifting pressed after pressing accelerating
/// 0x00FF   | Duration
/// @warning When bitmask 0x0800 is set, the game will register a hop regardless of whether or
/// not the acceleration button is pressed. This can lead to "successful" synchronization of
/// ghosts which could not have been created legitimately in the first place.
struct KPadGhostFaceButtonsStream final : public KPadGhostButtonsStream {
    /// @brief Default constructor
    KPadGhostFaceButtonsStream() = default;

    /// @brief Default virtual destructor
    ~KPadGhostFaceButtonsStream() override = default;
};

/// @brief A specialized stream for the analog stick
/// @details Direction tuples take the following form:
/// Bitmask    | Description
///----------- | -------------
/// 0x0F00     | Up/Down (0xE = Up, 0x0 = Down, 0x7 = Neutral)
/// 0xF000     | Left/Right (0xE = Right, 0x0 = Left, 0x7 = Neutral)
/// 0x00FF     | Duration
struct KPadGhostDirectionButtonsStream final : public KPadGhostButtonsStream {
    /// @brief Default constructor
    KPadGhostDirectionButtonsStream() = default;

    /// @brief Default virtual destructor
    ~KPadGhostDirectionButtonsStream() override = default;
};

/// @brief A specialized stream for D-Pad inputs for tricking and wheeling
/// @details Trick tuples take the following form:
/// Bitmask | Description
///-------- | -------------
/// 0x7000  | 0x0 = No trick, 0x1 = Up/Wheelie, 0x2 = Down, 0x3 = Left, 0x4 = Right
/// 0x0FFF  | Duration
struct KPadGhostTrickButtonsStream final : public KPadGhostButtonsStream {
    /// @brief Default constructor
    KPadGhostTrickButtonsStream() = default;

    /// @brief Default virtual destructor
    ~KPadGhostTrickButtonsStream() override = default;

    /// @addr{0x805250A8}
    /// @copydoc KPadGhostButtonsStream::readIsNewSequence
    /// @details Handles the fact that the duration for trick tuples is 12 bits instead of the
    /// typical 8.
    [[nodiscard]] bool readIsNewSequence() const override {
        u16 duration = currentSequence & 0xFF;
        duration += 256 * (currentSequence >> 8 & 0xF);
        return duration <= readSequenceFrames;
    }

    /// @addr{0x8052509C}
    /// @copydoc KPadGhostButtonsStream::readVal
    [[nodiscard]] u8 readVal() const override {
        return currentSequence >> 0x8 & ~0x80;
    }
};

} // namespace Kinoko::System
