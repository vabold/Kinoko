#include "KHostSystem.hh"

#include "host/SceneCreatorDynamic.hh"

#include <game/system/KPadDirector.hh>
#include <game/system/RaceManager.hh>

namespace Kinoko {

/// @brief Initializes the system
/// @pre @ref init() must not have been called already
/// @details Creates the scene manager, registers @ref OnInit() as the race config's init callback
/// with @ref m_config as its argument, and changes to the root scene, which creates the race from
/// the settings set by @ref configure().
void KHostSystem::init() {
    ASSERT(!m_sceneMgr);

    m_sceneCreator = EGG::egg_new<Host::SceneCreatorDynamic>();
    m_sceneMgr = EGG::egg_new<EGG::SceneManager>(m_sceneCreator);

    System::RaceConfig::RegisterInitCallback(OnInit, &m_config);

    m_sceneMgr->changeScene(0);
}

/// @brief Executes a frame
/// @pre @ref init() must have been called
/// @details Calls `EGG::SceneManager::calc()` on @ref m_sceneMgr
void KHostSystem::calc() {
    if (isInitialized()) {
        m_sceneMgr->calc();
    }
}

/// @brief Executes a run
/// @return `false`, as we do not currently define this behavior
/// @details For now this is a no-op since we do not yet clearly define a way to evaluate an entire
/// race in one go.
bool KHostSystem::run() {
    return false;
}

/// @brief Parses non-generic command line options
/// @param argc The number of arguments
/// @param argv The arguments
/// @return Whether the options are valid
/// @details This system currently does not support any arguments until we can clearly define what
/// would be useful.
bool KHostSystem::parseOptions(int argc, char **argv) {
    if (argc > 0) {
        return OptionError("KHostSystem does not accept any options! Got: %s", argv[0]);
    }

    return true;
}

/// @brief Sets the race settings
/// @param config The race settings
/// @return Whether the settings were set
/// @details The settings are rejected if @ref IsValidConfig() fails. The settings are only read
/// when a race is created, so settings set after @ref init() don't apply until @ref reset() is
/// called.
bool KHostSystem::configure(const Config &config) {
    if (!IsValidConfig(config)) {
        return false;
    }

    m_config = config;
    return true;
}

/// @brief Tears down and creates a race scene from the current settings
/// @return `false` if @ref init() hasn't been called yet, otherwise `true`
/// @details Destroys the race scene and creates a new one under the root scene, which calls
/// @ref OnInit() again with the settings set by @ref configure(). The host controller's inputs are
/// cleared, so they must be set again before the next frame via @ref setInputs() or @ref
/// setInputsRawStick().
bool KHostSystem::reset() {
    if (!m_sceneMgr) {
        return false;
    }

    m_sceneMgr->destroyScene(m_sceneMgr->currentScene());
    m_sceneMgr->createScene(static_cast<int>(Host::SceneId::Race), m_sceneMgr->currentScene());
    return true;
}

/// @brief Sets the inputs of the host controller
/// @param buttons The button inputs
/// @param stickX The stick input on the X axis `[-1.0f, 1.0f]`
/// @param stickY The stick input on the Y axis `[-1.0f, 1.0f]`
/// @param trick The trick input
/// @return Whether the inputs were valid, or `false` if @ref init() hasn't been called
/// @pre Requires that @ref init() has been called already.
/// @details The inputs are used by every following frame until they are set again. @ref
/// System::eButton::Drift is ignored, since @ref System::KPadHostController::calcImpl() determines
/// it every frame from @ref System::eButton::Accelerate and @ref System::eButton::Brake.
bool KHostSystem::setInputs(u16 buttons, f32 stickX, f32 stickY, System::Trick trick) {
    auto *controller = hostController();
    return controller && controller->setInputs(buttons, stickX, stickY, trick);
}

/// @brief Sets the inputs of the host controller
/// @param buttons The button inputs
/// @param stickXRaw The 7-centered raw stick input on the X axis `[0, 14]`
/// @param stickYRaw The 7-centered raw stick input on the Y axis `[0, 14]`
/// @param trick The trick input
/// @return Whether the inputs were valid, or `false` if @ref init() hasn't been called
/// @pre Requires that @ref init() has been called already.
/// @details The inputs are used by every following frame until they are set again. @ref
/// System::eButton::Drift is ignored, since @ref System::KPadHostController::calcImpl() determines
/// it every frame from @ref System::eButton::Accelerate and @ref System::eButton::Brake.
bool KHostSystem::setInputsRawStick(u16 buttons, u8 stickXRaw, u8 stickYRaw, System::Trick trick) {
    auto *controller = hostController();
    return controller && controller->setInputsRawStick(buttons, stickXRaw, stickYRaw, trick);
}

/// @brief Sets the inputs of the host controller
/// @param buttons The button inputs
/// @param stickXRaw The 0-centered raw stick input on the X axis `[-7, 7]`
/// @param stickYRaw The 0-centered raw stick input on the Y axis `[-7, 7]`
/// @param trick The trick input
/// @return Whether the inputs were valid, or `false` if @ref init() hasn't been called
/// @pre Requires that @ref init() has been called already.
/// @details The inputs are used by every following frame until they are set again. @ref
/// System::eButton::Drift is ignored, since @ref System::KPadHostController::calcImpl() determines
/// it every frame from @ref System::eButton::Accelerate and @ref System::eButton::Brake.
bool KHostSystem::setInputsRawStickZeroCenter(u16 buttons, s8 stickXRaw, s8 stickYRaw,
        System::Trick trick) {
    auto *controller = hostController();
    return controller &&
            controller->setInputsRawStickZeroCenter(buttons, stickXRaw, stickYRaw, trick);
}

/// @brief Checks whether the countdown has started
/// @return `true` once the intro has ended, or `false` if @ref init() hasn't been called
/// @details This stays `true` for the rest of the race. Once this returns `true`, the next
/// @ref calc() is the first frame that a ghost controller reads inputs on, so a ghost's inputs
/// should be set starting from that frame.
bool KHostSystem::hasCountdownStarted() const {
    if (!isInitialized()) {
        return false;
    }

    const auto *raceMgr = System::RaceManager::Instance();
    return raceMgr->isStageReached(System::RaceManager::Stage::Countdown);
}

/// @brief Checks whether the race has started
/// @return `true` once the countdown has ended, or `false` if @ref init() hasn't been called
/// @details This stays `true` for the rest of the race, including after the player finishes. The
/// race timer starts on the same frame.
bool KHostSystem::hasRaceStarted() const {
    if (!isInitialized()) {
        return false;
    }

    const auto *raceMgr = System::RaceManager::Instance();
    return raceMgr->isStageReached(System::RaceManager::Stage::Race);
}

/// @brief Checks whether the race has finished
/// @return `true` once all players have finished, or `false` if @ref init() hasn't been called
bool KHostSystem::hasRaceFinished() const {
    if (!isInitialized()) {
        return false;
    }

    const auto *raceMgr = System::RaceManager::Instance();
    return raceMgr->stage() == System::RaceManager::Stage::FinishGlobal;
}

/// @brief Saves the current state of the game
/// @return The saved state
/// @details Only the game's state is saved. State kept outside the game, such as the settings set
/// by @ref configure() or a script's position in its list of inputs, is not saved and must be
/// saved alongside it if needed.
Host::Context KHostSystem::saveState() const {
    return Host::Context();
}

/// @brief Loads a state saved by @ref saveState()
/// @param state The state to load
/// @details This overwrites the current state of the game. The settings set by @ref configure()
/// are not restored, so @ref config() may not match the loaded race, and the next @ref reset() uses
/// the current settings. The state may have been saved by a different @ref KHostSystem instance.
void KHostSystem::loadState(const Host::Context &state) {
    Host::Context::SetActiveContext(state);

    // The state may come from another KHostSystem, whose init callback would use that one's config
    System::RaceConfig::RegisterInitCallback(OnInit, &m_config);
}

/// @brief Creates the singleton instance of the @ref KHostSystem
/// @return A pointer to the newly created @ref KHostSystem instance
/// @pre The singleton instance of the @ref KHostSystem must not already exist
KHostSystem *KHostSystem::CreateInstance() {
    ASSERT(!s_instance);
    s_instance = new KHostSystem;
    return static_cast<KHostSystem *>(s_instance);
}

/// @brief Destroys the singleton instance of the @ref KHostSystem
/// @pre The singleton instance of the @ref KHostSystem must already exist
void KHostSystem::DestroyInstance() {
    ASSERT(s_instance);
    auto *instance = s_instance;
    s_instance = nullptr;
    delete instance;
}

/// @brief Private constructor
/// @details Sets both @ref m_sceneCreator and @ref m_sceneMgr to `nullptr`, and sets @ref m_config
/// to its default settings.
KHostSystem::KHostSystem() : m_sceneCreator(nullptr), m_sceneMgr(nullptr) {}

/// @brief Private virtual destructor that destroys the scene manager
KHostSystem::~KHostSystem() {
    if (s_instance) {
        s_instance = nullptr;
        WARN("KHostSystem instance not explicitly handled!");
    }

    if (!isInitialized()) {
        return;
    }

    while (m_sceneMgr->currentScene()) {
        m_sceneMgr->destroyCurrentSceneNoIncoming(true);
    }

    EGG::egg_delete(m_sceneMgr);
    EGG::egg_delete(m_sceneCreator);
}

/// @brief Gets the host controller
/// @return The host controller, or `nullptr` if @ref init() hasn't been called
System::KPadHostController *KHostSystem::hostController() const {
    if (!isInitialized()) {
        return nullptr;
    }

    return System::KPadDirector::Instance()->hostController();
}

/// @brief Checks whether the race settings are valid
/// @param config The race settings to check
/// @return Whether the course is a race course, and the character and vehicle are valid and share
/// a weight class
bool KHostSystem::IsValidConfig(const Config &config) {
    s32 course = static_cast<s32>(config.course);
    if (course < 0 || course > static_cast<s32>(Course::GBA_Shy_Guy_Beach)) {
        return false;
    }

    WeightClass weight = CharacterToWeight(config.character);
    return weight != WeightClass::Invalid && weight == VehicleToWeight(config.vehicle);
}

/// @brief Sets up the race config from the host's race settings
/// @param config The race config instance
/// @param arg The race settings, a pointer to a @ref Config
/// @details Makes the first player a local player, so that its inputs come from the host
/// controller.
void KHostSystem::OnInit(System::RaceConfig *config, void *arg) {
    const Config *hostConfig = static_cast<const Config *>(arg);
    auto &scenario = config->raceScenario();
    auto &player = scenario.players[0];

    scenario.course = hostConfig->course;
    player.type = System::RaceConfig::Player::Type::Local;
    player.character = hostConfig->character;
    player.vehicle = hostConfig->vehicle;
    player.driftIsAuto = hostConfig->driftIsAuto;
}

} // namespace Kinoko
