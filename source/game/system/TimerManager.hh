#pragma once

#include <Common.hh>

#include <compare>

namespace Kinoko::System {

/// @brief A simple struct to represent a lap or race finish time
struct Timer {
    /// @addr{0x8051C374}
    /// @brief Constructor that creates a zeroed, invalid timer
    Timer() : min(0), sec(0), mil(0), valid(false) {}

    /// @brief Constructor that creates a valid timer with the specified time
    /// @param min_ The minutes component of the timer
    /// @param sec_ The seconds component of the timer
    /// @param mil_ The milliseconds component of the timer
    Timer(u16 min_, u8 sec_, u16 mil_) : min(min_), sec(sec_), mil(mil_), valid(true) {}

    /// @brief Constructor that parses a time from an RKG's 3-byte time format
    /// @param data The time, stored in the upper 3 bytes
    /// @details The minutes are stored in 7 bits, the seconds in 7 bits, and the milliseconds in
    /// 10 bits. Also sets @ref valid to `true`.
    /// @see RawGhostFile
    Timer(u32 data) {
        min = static_cast<u16>(data >> 0x19);
        sec = static_cast<u8>(data >> 0x12) & 0x7F;
        mil = static_cast<u16>(data >> 8) & 0x3FF;
        valid = true;
    }

    /// @addr{0x8051C334}
    /// @brief Default destructor
    ~Timer() = default;

    /// @brief Three-way comparison operator for comparing two timers
    /// @param rhs The other timer to compare against
    /// @return The result of comparing the minutes, then seconds, then milliseconds, then validity
    [[nodiscard]] std::strong_ordering operator<=>(const Timer &rhs) const {
        if (auto cmp = min <=> rhs.min; cmp != 0) {
            return cmp;
        }

        if (auto cmp = sec <=> rhs.sec; cmp != 0) {
            return cmp;
        }

        if (auto cmp = mil <=> rhs.mil; cmp != 0) {
            return cmp;
        }

        return valid <=> rhs.valid;
    }

    /// @brief Default equality operator for comparing two timers
    /// @param rhs The other timer to compare against
    /// @return `true` if the timers are equal, `false` otherwise
    [[nodiscard]] bool operator==(const Timer &rhs) const = default;

    /// @brief Default inequality operator for comparing two timers
    /// @param rhs The other timer to compare against
    /// @return `true` if the timers are not equal, `false` otherwise
    [[nodiscard]] bool operator!=(const Timer &rhs) const = default;

    /// @addr{0x807EE860}
    /// @brief Subtraction operator for calculating the difference between two timers
    /// @param rhs The timer to subtract
    /// @return A valid @ref Timer representing the difference, or zero if `rhs` is later than
    /// this timer
    [[nodiscard]] Timer operator-(const Timer &rhs) const {
        s16 addMin = 0;
        s16 addSec = 0;

        s16 newMs = mil - rhs.mil;
        if (newMs < 0) {
            addSec = -1;
            newMs += 1000;
        }

        s16 newSec = addSec + sec - rhs.sec;
        if (newSec < 0) {
            addMin = -1;
            newSec += 60;
        }

        s16 newMin = addMin + min - rhs.min;
        if (newMin < 0) {
            newMin = 0;
            newSec = 0;
            newMs = 0;
        }

        return Timer(newMin, newSec, newMs);
    }

    /// @brief Addition operator for adding milliseconds to a timer
    /// @param ms The number of milliseconds to add
    /// @return A valid @ref Timer representing the updated time, capped at 999:59.999
    /// @details Only carries into the seconds once, so `ms` is expected to be less than 1000.
    [[nodiscard]] Timer operator+(f32 ms) const {
        s16 addMin = 0;
        s16 addSec = 0;

        s16 newMs = static_cast<s16>(ms + static_cast<f32>(mil));
        if (newMs > 999) {
            addSec = 1;
            newMs -= 1000;
        }

        s16 newSec = addSec + sec;
        if (newSec > 59) {
            addMin = 1;
            newSec -= 60;
        }

        s16 newMin = addMin + min;
        if (newMin > 999) {
            newMin = 999;
            newSec = 59;
            newMs = 999;
        }

        return Timer(newMin, newSec, newMs);
    }

    u16 min; ///< The number of minutes
    u8 sec;  ///< The number of seconds

    /// @brief The number of milliseconds
    /// @todo We will likely want to expand this to a float for more precise finish times.
    u16 mil;

    bool valid; ///< Whether the timer holds a time
};

/// @brief Manages the race timer to create lap splits and final times
class TimerManager {
public:
    /// @addr{Inlined in 0x805327A0}
    /// @brief Constructor
    /// @details Simply calls @ref init().
    TimerManager() {
        init();
    }

    /// @addr{0x805376E0}
    /// @brief Default destructor
    ~TimerManager() = default;

    /// @addr{0x80535864}
    /// @brief Stops the timer and resets the frame counter
    void init() {
        m_started = false;
        m_frameCounter = 0;
    }

    /// @addr{0x80535904}
    /// @brief Every frame after the race starts, increments the frame counter
    /// @note OPT: The base game converts the timer to minutes, seconds, and milliseconds every
    /// frame. Since the timer depends only on the frame counter, we defer that conversion until
    /// the timer is read via @ref currentTimer(). The result is identical.
    void calc() {
        if (!m_started) {
            return;
        }

        ++m_frameCounter;
    }

    /// @beginGetters

    /// @brief Computes the current race timer
    /// @return A @ref Timer storing the current race time
    /// @pre @ref m_frameCounter must be greater than zero
    /// @details The game runs at 59.94 frames per second, and the timer reflects frame
    /// `m_frameCounter - 1`.
    [[nodiscard]] Timer currentTimer() const {
        u32 minutesMs = CalcTotalMs(m_frameCounter - 1);
        u16 minutes = CalcMinutes(minutesMs);
        u32 secondsMs = static_cast<u32>(
                static_cast<f32>(minutesMs) - static_cast<f32>(minutes) * MINUTES_TO_MILLISECONDS);
        u8 seconds = static_cast<u8>(static_cast<f32>(secondsMs) * MILLISECONDS_TO_SECONDS);
        u16 milliseconds = static_cast<u16>(
                static_cast<f32>(secondsMs) - static_cast<f32>(seconds) * SECONDS_TO_MILLISECONDS);

        return Timer(minutes, seconds, milliseconds);
    }

    /// @brief Retrieves the number of frames the timer has been updated since the race started
    /// @return The number of frames since the race started, @ref m_frameCounter
    [[nodiscard]] u32 frameCounter() const {
        return m_frameCounter;
    }

    /// @brief Checks whether the race has started
    /// @return `true` if the race has started, `false` otherwise, @ref m_started
    [[nodiscard]] bool started() const {
        return m_started;
    }

    /// @endGetters

    /// @beginSetters

    /// @brief Sets whether the race has started
    /// @param isSet Whether the race has started
    /// @details Called with `true` when the countdown ends, which starts the timer.
    void setStarted(bool isSet) {
        m_started = isSet;
    }

    /// @endSetters

private:
    static constexpr f32 REFRESH_PERIOD = 1000.0f / 59.94f;         ///< Milliseconds per frame
    static constexpr f32 MILLISECONDS_TO_MINUTES = 1.0f / 60000.0f; ///< Milliseconds to minutes
    static constexpr f32 MILLISECONDS_TO_SECONDS = 1.0f / 1000.0f;  ///< Milliseconds to seconds
    static constexpr f32 SECONDS_TO_MILLISECONDS = 1000.0f;         ///< Seconds to milliseconds
    static constexpr f32 MINUTES_TO_MILLISECONDS = 60000.0f;        ///< Minutes to milliseconds

    /// @brief Converts a frame counter value to the total number of elapsed milliseconds
    /// @param frame The frame counter value to convert
    /// @return The total number of elapsed milliseconds
    [[nodiscard]] static constexpr u32 CalcTotalMs(u32 frame) {
        return static_cast<u32>(static_cast<f32>(frame) * REFRESH_PERIOD);
    }

    /// @brief Converts a total number of elapsed milliseconds to whole minutes
    /// @param totalMs The total number of elapsed milliseconds
    /// @return The number of whole minutes
    [[nodiscard]] static constexpr u16 CalcMinutes(u32 totalMs) {
        return static_cast<u16>(static_cast<f32>(totalMs) * MILLISECONDS_TO_MINUTES);
    }

    bool m_started;     ///< Indicates whether the race has started
    u32 m_frameCounter; ///< The number of frames since the race started
};

} // namespace Kinoko::System
