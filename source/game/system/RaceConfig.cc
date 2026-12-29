#include "RaceConfig.hh"

#include "game/system/KPadDirector.hh"

namespace Kinoko::System {

/// @addr{0x8052DD40}
/// @brief Initializes the @ref Scenario data for the race
/// @details Simply calls @ref Scenario::init() on @ref m_raceScenario.
void RaceConfig::init() {
    m_raceScenario.init();
}

/// @addr{0x805302C4}
/// @brief Initialization that occurs upon loading a race
/// @details Sets the race scenario's player count to 1, since Kinoko only implements a single
/// player. Normally, the menu scenario is copied into the race scenario. However, Kinoko doesn't
/// support menus, so we call @ref s_onInitCallback instead. Finally, initializes the controllers
/// via @ref initControllers().
void RaceConfig::initRace() {
    m_raceScenario.playerCount = 1;

    if (s_onInitCallback) {
        s_onInitCallback(this, s_onInitCallbackArg);
    }

    initControllers();
}

/// @addr{0x8052FE58}
/// @brief Creates the singleton instance of the @ref RaceConfig
/// @return A pointer to the newly created @ref RaceConfig instance
/// @pre The singleton instance of the @ref RaceConfig must not already exist
RaceConfig *RaceConfig::CreateInstance() {
    ASSERT(!s_instance);
    s_instance = EGG::egg_new<RaceConfig>();
    return s_instance;
}

/// @addr{0x8052FFE8}
/// @brief Destroys the singleton instance of the @ref RaceConfig
/// @pre The singleton instance of the @ref RaceConfig must already exist
void RaceConfig::DestroyInstance() {
    ASSERT(s_instance);
    auto *instance = s_instance;
    s_instance = nullptr;
    EGG::egg_delete(instance);
}

/// @addr{0x8053015C}
/// @brief Private default constructor
RaceConfig::RaceConfig() = default;

/// @addr{0x80530038}
/// @brief Private virtual destructor
RaceConfig::~RaceConfig() {
    if (s_instance) {
        s_instance = nullptr;
        WARN("RaceConfig instance not explicitly handled!");
    }
}

/// @addr{0x8052F4E8}
/// @brief Initializes the controller for the first player
/// @details If the player is a ghost, calls @ref initGhost(). If the player is local, assigns the
/// host controller via @ref KPadDirector::setHostPad(). Otherwise, panics due to an invalid
/// player type.
/// @note This is normally scoped within RaceConfig::Scenario, but Kinoko doesn't support menus.
void RaceConfig::initControllers() {
    switch (m_raceScenario.players[0].type) {
    case Player::Type::Ghost:
        initGhost();
        break;
    case Player::Type::Local:
        KPadDirector::Instance()->setHostPad(m_raceScenario.players[0].driftIsAuto);
        break;
    default:
        PANIC("Players must be either local or ghost!");
        break;
    }
}

/// @addr{0x8052EEF0}
/// @brief Initializes the ghost
/// @details Sets the race scenario's course and the first player's character, vehicle, and drift
/// type from the ghost data. Finally, assigns the ghost controller via @ref
/// KPadDirector::setGhostPad().
/// @note This is normally scoped within RaceConfig::Scenario, but Kinoko doesn't support menus.
void RaceConfig::initGhost() {
    if (!RawGhostFile::IsValid({m_ghost.buffer(), RKG_MAX_FILE_SIZE})) {
        PANIC("RaceConfig ghost failed validation!");
    }

    GhostFile ghost(m_ghost);

    m_raceScenario.course = ghost.course();
    Player &player = m_raceScenario.players[0];
    player.character = ghost.character();
    player.vehicle = ghost.vehicle();
    player.driftIsAuto = ghost.driftIsAuto();

    KPadDirector::Instance()->setGhostPad(ghost.inputs(), ghost.driftIsAuto());
}

/// @addr{Inlined in 0x8052DD40}
/// @brief Initializes the scenario to its default values
/// @details Sets the player count to zero and the course to GCN Mario Circuit. Every player is set
/// to Mario in the Standard Kart M with a player type of @ref Player::Type::None.
void RaceConfig::Scenario::init() {
    playerCount = 0;
    course = Course::GCN_Mario_Circuit;

    for (size_t i = 0; i < players.size(); ++i) {
        Player &player = players[i];
        player.character = Character::Mario;
        player.vehicle = Vehicle::Standard_Kart_M;
        player.type = Player::Type::None;
    }
}

RaceConfig *RaceConfig::s_instance = nullptr;
RaceConfig::InitCallback RaceConfig::s_onInitCallback = nullptr;
void *RaceConfig::s_onInitCallbackArg = nullptr;

} // namespace Kinoko::System
