#pragma once

#include "game/system/KPadController.hh"
#include "game/system/Random.hh"
#include "game/system/map/MapdataCheckPoint.hh"
#include "game/system/map/MapdataJugemPoint.hh"

#include <egg/math/Vector.hh>

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

namespace System {

/// @brief Manages the stages and timers of a race, and acts as the interface between the physics
/// engine and @ref CourseMap
/// @details The physics engine leverages this class in order to determine what stage of the race
/// we're in, as that affects several things like acceleration. This class also retrieves the player
/// start position from @ref CourseMap and communicates it to the physics engine.
class RaceManager : EGG::Disposer {
    /// @brief Grants access to the singleton so a @ref Host::Context can restore the instance's
    /// state on context switch
    friend class Host::Context;

public:
    /// @brief Represents a player participating in the race
    /// @details This class keeps track of the player's checkpoint progress, inputs, and lap timers.
    class Player {
    public:
        Player();
        virtual ~Player();

        void init();
        void calc();

        [[nodiscard]] Timer getLapSplit(size_t lap) const;

        /// @beginGetters

        /// @brief Gets the current checkpoint ID
        /// @return The ID of the current checkpoint, @ref m_checkpointId
        [[nodiscard]] u16 checkpointId() const {
            return m_checkpointId;
        }

        /// @brief Gets the player's overall race completion
        /// @return The player's progress through the race, @ref m_raceCompletion
        [[nodiscard]] f32 raceCompletion() const {
            return m_raceCompletion;
        }

        /// @brief Gets the current respawn point ID
        /// @return The ID of the current respawn point, @ref m_jugemId
        [[nodiscard]] s8 jugemId() const {
            return m_jugemId;
        }

        /// @brief Checks if the player is driving the wrong way
        /// @return `true` if the player is driving the wrong way, `false` otherwise
        [[nodiscard]] bool drivingWrongWay() const {
            return m_drivingWrongWay;
        }

        /// @brief Gets the player's lap timers
        /// @return A const ref to the array of lap timers, @ref m_lapTimers
        [[nodiscard]] const std::array<Timer, 3> &lapTimers() const {
            return m_lapTimers;
        }

        /// @brief Gets a specific lap timer by index
        /// @param idx The zero-based index of the lap timer
        /// @return A const ref to the lap timer at the specified index in @ref m_lapTimers
        [[nodiscard]] const Timer &lapTimer(size_t idx) const {
            ASSERT(idx < m_lapTimers.size());
            return m_lapTimers[idx];
        }

        /// @brief Gets the overall race timer
        /// @return A const ref to the overall race timer, @ref m_raceTimer
        [[nodiscard]] const Timer &raceTimer() const {
            return m_raceTimer;
        }

        /// @brief Gets the player's @ref KPad
        /// @return A const pointer to the player's @ref KPad, @ref m_inputs
        [[nodiscard]] const KPad *inputs() const {
            return m_inputs;
        }

        /// @brief Gets the lap the player is currently on
        /// @return The current lap, @ref m_currentLap
        [[nodiscard]] s16 currentLap() const {
            return m_currentLap;
        }

        /// @brief Gets the fraction of the current lap completed
        /// @return The fraction of the current lap completed, @ref m_lapCompletion
        [[nodiscard]] f32 lapCompletion() const {
            return m_lapCompletion;
        }

        /// @brief Gets the highest lap the player has reached
        /// @return The highest lap reached, @ref m_maxLap
        [[nodiscard]] s8 maxLap() const {
            return m_maxLap;
        }

        /// @brief Gets the highest key checkpoint reached this lap
        /// @return The highest key checkpoint reached this lap, @ref m_maxKcp
        [[nodiscard]] s8 maxKcp() const {
            return m_maxKcp;
        }

        /// @brief Gets the proportion of a lap for the current checkpoint
        /// @return The proportion of a lap for the current checkpoint, @ref m_checkpointFactor
        [[nodiscard]] f32 checkpointFactor() const {
            return m_checkpointFactor;
        }

        /// @brief Gets the lap completion at the current checkpoint's start
        /// @return The lap completion at the current checkpoint's start, @ref
        /// m_checkpointStartLapCompletion
        [[nodiscard]] f32 checkpointStartLapCompletion() const {
            return m_checkpointStartLapCompletion;
        }

        /// @endGetters

    private:
        MapdataCheckPoint *calcCheckpoint(u16 checkpointId, f32 distanceRatio);

        void decrementLap();
        void incrementLap();
        void endRace(const Timer &finishTime);

        [[nodiscard]] static bool AreCheckpointsSubsequent(const MapdataCheckPoint *checkpoint,
                u16 nextCheckpointId);

        u16 m_checkpointId;                 ///< The ID of the checkpoint the player is in
        f32 m_raceCompletion;               ///< The current lap plus the lap completion
        f32 m_checkpointFactor;             ///< The proportion of a lap for the current checkpoint
        f32 m_checkpointStartLapCompletion; ///< Lap completion at the current checkpoint's start
        f32 m_lapCompletion;                ///< The fraction of the current lap completed
        s8 m_jugemId;                       ///< Respawn ID associated with the current checkpoint
        s16 m_currentLap;                   ///< The lap the player is currently on
        s8 m_maxLap;                        ///< The highest lap the player has reached
        s8 m_maxKcp;                        ///< The highest key checkpoint reached this lap
        bool m_drivingWrongWay;             ///< Set if the player is driving the wrong way
        std::array<Timer, 3> m_lapTimers;   ///< The race time at the end of each lap
        Timer m_raceTimer;                  ///< The race time at which the player finished
        const KPad *m_inputs;               ///< Pointer to the player's pad
    };

    /// @brief Describes the different "phases" of the race
    enum class Stage {
        Intro = 0,        ///< Fade-in and camera pan
        Countdown = 1,    ///< Countdown before the race starts
        Race = 2,         ///< The race has started
        FinishLocal = 3,  ///< The player has finished the race
        FinishGlobal = 4, ///< All players have finished the race
    };

    void init();
    void endPlayerRace(u32 idx);
    void calc();

    /// @addr{0x80536230}
    /// @brief Checks if the specified race stage has been reached
    /// @param stage The race stage to check
    /// @return `true` if the current race stage is greater than or equal to the specified stage,
    /// `false` otherwise
    [[nodiscard]] bool isStageReached(Stage stage) const {
        return static_cast<std::underlying_type_t<Stage>>(m_stage) >=
                static_cast<std::underlying_type_t<Stage>>(stage);
    }

    [[nodiscard]] const MapdataJugemPoint *jugemPoint() const;

    /// @beginGetters

    /// @addr{0x80533090}
    /// @brief Gets the frames remaining in the @ref Stage::Countdown phase of the race
    /// @return The number of frames remaining in the countdown, which is negative once the race
    /// has started
    [[nodiscard]] int getCountdownTimer() const {
        return STAGE_COUNTDOWN_DURATION - m_timer;
    }

    /// @brief Gets the random number generator
    /// @return A reference to the random number generator, @ref m_random
    [[nodiscard]] Random &random() {
        return m_random;
    }

    /// @brief Gets the random number generator
    /// @return A const ref to the random number generator, @ref m_random
    [[nodiscard]] const Random &random() const {
        return m_random;
    }

    /// @brief Gets the player
    /// @return A const ref to the player, @ref m_player
    [[nodiscard]] const Player &player() const {
        return m_player;
    }

    /// @brief Gets the timer manager
    /// @return A const ref to the timer manager, @ref m_timerManager
    [[nodiscard]] const TimerManager &timerManager() const {
        return m_timerManager;
    }

    /// @brief Gets the current race stage
    /// @return The current race stage, @ref m_stage
    [[nodiscard]] Stage stage() const {
        return m_stage;
    }

    /// @brief Gets the number of frames elapsed since the countdown began
    /// @return The number of frames elapsed since the countdown began, @ref m_timer
    [[nodiscard]] u32 timer() const {
        return m_timer;
    }

    /// @brief Gets the number of frames elapsed before the countdown
    /// @return The number of frames elapsed before the countdown, @ref m_introTimer
    [[nodiscard]] u16 introTimer() const {
        return m_introTimer;
    }

    /// @endGetters

    /// @beginSingletonFuncs

    static RaceManager *CreateInstance();
    static void DestroyInstance();

    /// @brief Returns the singleton instance of the @ref RaceManager
    /// @return A pointer to the singleton instance of the @ref RaceManager
    [[nodiscard]] static RaceManager *Instance() {
        return s_instance;
    }

    /// @endSingletonFuncs

    static void FindKartStartPoint(EGG::Vector3f &pos, EGG::Vector3f &angles);

private:
    EGG_NEW_DELETE_FRIEND

    RaceManager();
    ~RaceManager() override;

    Random m_random;             ///< The state of the random number generator
    Player m_player;             ///< The local player
    TimerManager m_timerManager; ///< The manager responsible for handling race timers
    Stage m_stage;               ///< The current "phase" of the race
    u16 m_introTimer;            ///< Number of frames elapsed before the countdown
    u32 m_timer;                 ///< Number of frames elapsed since the countdown began

    static constexpr u16 STAGE_COUNTDOWN_DURATION = 240; ///< Duration of the countdown in frames
    static constexpr u32 RNG_SEED = 0x74A1B095; ///< Initial value used for RNG (see @ref Random)

    /// @addr{0x809BD730}
    /// @brief The singleton instance of the @ref RaceManager
    static RaceManager *s_instance;
};

} // namespace System

} // namespace Kinoko
