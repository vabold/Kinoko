#pragma once

#include "game/system/GhostFile.hh"

#include <functional>

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

namespace System {

/// @brief Initializes the player with parameters specified in the provided ghost file
/// @details In the base game, this class is responsible for managing the race and menu scenarios.
/// The menu scenario mostly pertains to character and vehicle selection in the menus prior to
/// starting a race. In Kinoko, we don't have these menus, so we initialize the race directly
/// through this class.
class RaceConfig : EGG::Disposer {
    /// @brief Grants access to the singleton so a @ref Host::Context can restore the instance's
    /// state on context switch
    friend class Host::Context;

public:
    /// @brief Describes information about a player's configuration in the race
    struct Player {
        /// @brief Describes the type of player
        enum class Type {
            Local = 0, ///< Inputs managed by the host via @ref KPadHostController
            Ghost = 3, ///< Inputs managed by ghost
            None = 5,  ///< No player
        };

        Character character; ///< The character that the player is using
        Vehicle vehicle;     ///< The vehicle that the player is using
        Type type;           ///< The type of player
        bool driftIsAuto;    ///< Whether the player's drift is set to automatic
    };

    /// @brief Describes information about the race configuration
    struct Scenario {
        void init();

        std::array<Player, MAX_PLAYERS> players; ///< The array of @ref Player objects in the race
        u8 playerCount;                          ///< The number of players in the race
        Course course;                           ///< The course for the race
    };

    /// @brief Describes the type of callback function used to initialize the RaceConfig instance
    /// @details The callback is called by @ref initRace() before the controllers are initialized.
    typedef std::function<void(RaceConfig *, void *)> InitCallback;

    void init();
    void initRace();

    /// @beginSetters

    /// @brief Sets the ghost data for the race
    /// @param rkg Span of the ghost `.rkg` file buffer, which is decompressed if necessary
    void setGhost(std::span<const u8> rkg) {
        m_ghost = rkg;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the current race scenario
    /// @return A const ref to the current race scenario, @ref m_raceScenario
    [[nodiscard]] const Scenario &raceScenario() const {
        return m_raceScenario;
    }

    /// @brief Gets the current race scenario
    /// @return A non-const ref to the current race scenario, @ref m_raceScenario
    [[nodiscard]] Scenario &raceScenario() {
        return m_raceScenario;
    }

    /// @endGetters

    /// @brief Sets the initialization callback for the RaceConfig instance
    /// @param callback The callback function to call during @ref initRace()
    /// @param arg The argument to pass to the callback function
    static void RegisterInitCallback(const InitCallback &callback, void *arg) {
        s_onInitCallback = callback;
        s_onInitCallbackArg = arg;
    }

    /// @beginSingletonFuncs

    static RaceConfig *CreateInstance();
    static void DestroyInstance();

    /// @brief Returns the singleton instance of the @ref RaceConfig
    /// @return A pointer to the singleton instance of the @ref RaceConfig
    [[nodiscard]] static RaceConfig *Instance() {
        return s_instance;
    }

    /// @endSingletonFuncs

private:
    EGG_NEW_DELETE_FRIEND

    RaceConfig();
    ~RaceConfig() override;

    void initControllers();
    void initGhost();

    Scenario m_raceScenario; ///< The race scenario containing course and player information
    RawGhostFile m_ghost;    ///< The ghost data for the race

    /// @addr{0x809BD728}
    /// @brief The singleton instance of the class
    static RaceConfig *s_instance;

    /// @brief Host-agnostic way of initializing @ref RaceConfig
    /// @details The type of the first player must be set to either Local or Ghost.
    /// - If the type is Ghost, @ref m_ghost must be set via @ref setGhost().
    /// - If the type is Local, the race scenario's course and the first player's @ref
    /// Player::character, @ref Player::vehicle, and @ref Player::driftIsAuto must be set.
    static InitCallback s_onInitCallback;

    /// @brief The argument to pass to @ref s_onInitCallback
    /// @details This is expected to be reinterpret_casted.
    static void *s_onInitCallbackArg;
};

} // namespace System

} // namespace Kinoko
