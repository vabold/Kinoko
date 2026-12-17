#include "KReplaySystem.hh"

#include "host/Option.hh"
#include "host/SceneCreatorDynamic.hh"

#include <abstract/File.hh>
#include <egg/core/Heap.hh>

#include <game/system/RaceManager.hh>

#include <iomanip>

namespace Kinoko {

/// @brief Initializes the system
/// @pre A ghost must have been loaded by @ref parseOptions()
/// @details Creates the scene manager, registers @ref OnInit() as the race config's init callback,
/// clears `results.txt`, and changes to the root scene.
void KReplaySystem::init() {
    ASSERT(m_currentGhostFileName);
    ASSERT(m_currentRawGhost);
    ASSERT(m_currentGhost);

    auto *sceneCreator = EGG::egg_new<Host::SceneCreatorDynamic>();
    m_sceneMgr = EGG::egg_new<EGG::SceneManager>(sceneCreator);

    System::RaceConfig::RegisterInitCallback(OnInit, nullptr);
    Abstract::File::Remove("results.txt");

    m_sceneMgr->changeScene(0);
}

/// @brief Executes a frame
/// @details Calls `EGG::SceneManager::calc()` on @ref m_sceneMgr.
void KReplaySystem::calc() {
    m_sceneMgr->calc();
}

/// @brief Executes a run
/// @return Whether the ghost synced
/// @details A run consists of replaying the ghost until @ref calcEnd() returns `true`.
bool KReplaySystem::run() {
    while (!calcEnd()) {
        calc();
    }

    return success();
}

/// @brief Parses non-generic command line options
/// @param argc The number of arguments
/// @param argv The arguments
/// @return Whether the options are valid
/// @details The only accepted option is the ghost flag, followed by the path of a ghost file.
/// The ghost is loaded and validated here. The options are invalid if an option is unrecognized,
/// or if the ghost flag is missing, repeated, or not followed by a filename.
bool KReplaySystem::parseOptions(int argc, char **argv) {
    for (int i = 0; i < argc; ++i) {
        std::optional<Host::EOption> flag = Host::Option::CheckFlag(argv[i]);
        if (!flag) {
            return OptionError("Expected a flag! Got: %s", argv[i]);
        }

        switch (*flag) {
        case Host::EOption::Ghost: {
            if (m_currentGhost) {
                return OptionError("--ghost cannot be repeated!");
            }

            if (i + 1 >= argc) {
                return OptionError("No ghost file specified for mode 'replay'!");
            }

            m_currentGhostFileName = argv[++i];
            m_currentRawGhost =
                    Abstract::File::LoadHost(m_currentGhostFileName, m_currentRawGhostSize);

            if (m_currentRawGhostSize < System::RKG_HEADER_SIZE ||
                    m_currentRawGhostSize > sizeof(System::RawGhostFile)) {
                PANIC("File cannot be a ghost! Check the file size.");
            }

            // Creating the raw ghost file validates it
            System::RawGhostFile file = System::RawGhostFile(m_currentRawGhost);

            m_currentGhost = EGG::egg_new<System::GhostFile>(file);
            ASSERT(m_currentGhost);
        } break;
        case Host::EOption::Help:
            // main.cc only handles the help flag immediately after the mode, so ignore it here
            break;
        case Host::EOption::Invalid:
            return OptionError("Invalid flag! Got: %s", argv[i]);
        default:
            return OptionError("%s is not supported in mode 'replay'!", argv[i]);
        }
    }

    if (!m_currentGhost) {
        return OptionError("No ghost specified for mode 'replay'!");
    }

    return true;
}

/// @brief Creates the singleton instance of the @ref KReplaySystem
/// @return A pointer to the newly created @ref KReplaySystem instance
/// @pre The singleton instance of the @ref KReplaySystem must not already exist
KReplaySystem *KReplaySystem::CreateInstance() {
    ASSERT(!s_instance);
    s_instance = EGG::egg_new<KReplaySystem>();
    return static_cast<KReplaySystem *>(s_instance);
}

/// @brief Destroys the singleton instance of the @ref KReplaySystem
/// @pre The singleton instance of the @ref KReplaySystem must already exist
void KReplaySystem::DestroyInstance() {
    ASSERT(s_instance);
    auto *instance = s_instance;
    s_instance = nullptr;
    EGG::egg_delete(instance);
}

/// @brief Private constructor
/// @details Sets the scene manager and ghost pointers to `nullptr` and the ghost size to zero.
KReplaySystem::KReplaySystem()
    : m_sceneMgr(nullptr),
      m_currentGhostFileName(nullptr),
      m_currentGhost(nullptr),
      m_currentRawGhost(nullptr),
      m_currentRawGhostSize(0) {}

/// @brief Private virtual destructor
/// @details Destroys the scene manager and the ghost, and frees the raw ghost data.
KReplaySystem::~KReplaySystem() {
    if (s_instance) {
        s_instance = nullptr;
        WARN("KReplaySystem instance not explicitly handled!");
    }

    EGG::egg_delete(m_sceneMgr);
    EGG::egg_delete(m_currentGhost);
    delete[] m_currentRawGhost;
}

/// @brief Determines whether the replay should end
/// @return Whether the replay should end
/// @details The replay ends once the race has finished, or after 10 minutes of race time.
bool KReplaySystem::calcEnd() const {
    constexpr u32 MAX_FRAME_COUNT = 10 * 60 * 60; // 10 minutes

    const auto *raceManager = System::RaceManager::Instance();
    if (raceManager->stage() == System::RaceManager::Stage::FinishGlobal) {
        return true;
    }

    if (raceManager->timerManager().frameCounter() > MAX_FRAME_COUNT) {
        return true;
    }

    return false;
}

/// @brief Appends a failure to `results.txt`
/// @param msg The message to report
/// @details Writes the ghost's path, followed by `msg` on the next line.
void KReplaySystem::reportFail(const std::string &msg) const {
    std::string report(m_currentGhostFileName);
    report += "\n" + std::string(msg);
    Abstract::File::Append("results.txt", report.c_str(), report.size());
}

/// @brief Determines whether the replay synced
/// @return Whether the replay synced
/// @details The replay syncs if the race finished and the race and lap times all match the
/// ghost's. Otherwise, reports the failure via @ref reportFail().
bool KReplaySystem::success() const {
    auto format = [](const System::Timer &timer) {
        std::ostringstream oss;
        oss << std::setw(2) << std::setfill('0') << timer.min << ":" << std::setw(2)
            << std::setfill('0') << timer.sec << "." << std::setw(3) << std::setfill('0')
            << timer.mil;
        return oss.str();
    };

    const auto *raceManager = System::RaceManager::Instance();
    if (raceManager->stage() != System::RaceManager::Stage::FinishGlobal) {
        m_sceneMgr->currentScene()->heap()->enableAllocation();
        reportFail("Race didn't finish");
        return false;
    }

    s32 desyncingTimerIdx = getDesyncingTimerIdx();
    if (desyncingTimerIdx != -1) {
        m_sceneMgr->currentScene()->heap()->enableAllocation();
        std::string msg;

        const auto [correct, incorrect] = getDesyncingTimer(desyncingTimerIdx);
        if (desyncingTimerIdx == 0) {
            msg = "Final timer desync!";
        } else {
            msg = "Lap " + std::to_string(desyncingTimerIdx) + " timer desync!";
        }

        msg += " Expected " + format(correct) + ", got " + format(incorrect);
        reportFail(msg);
        return false;
    }

    return true;
}

/// @brief Finds the first timer that doesn't match the ghost, if one exists
/// @return -1 if there's no desync, 0 if the final time desyncs, and 1-3 if a lap split desyncs
/// @details Checks the final time first, then each lap split in order.
s32 KReplaySystem::getDesyncingTimerIdx() const {
    const auto &player = System::RaceManager::Instance()->player();
    if (m_currentGhost->raceTimer() != player.raceTimer()) {
        return 0;
    }

    const auto &lapTimers = m_currentGhost->lapTimers();
    for (size_t i = 0; i < 3; ++i) {
        if (lapTimers[i] != player.getLapSplit(i + 1)) {
            return i + 1;
        }
    }

    return -1;
}

/// @brief Gets the desyncing timer for the given index
/// @param i The index from @ref getDesyncingTimerIdx()
/// @return The ghost's timer, then the player's timer
/// @pre `i` must not be -1
KReplaySystem::DesyncingTimerPair KReplaySystem::getDesyncingTimer(s32 i) const {
    auto cond = i <=> 0;
    ASSERT(cond != std::strong_ordering::less);

    if (cond == std::strong_ordering::equal) {
        const auto &correct = m_currentGhost->raceTimer();
        const auto &incorrect = System::RaceManager::Instance()->player().raceTimer();
        ASSERT(correct != incorrect);
        return DesyncingTimerPair(correct, incorrect);
    } else if (cond == std::strong_ordering::greater) {
        const auto &correct = m_currentGhost->lapTimers()[i - 1];
        const auto incorrect = System::RaceManager::Instance()->player().getLapSplit(i);
        ASSERT(correct != incorrect);
        return DesyncingTimerPair(correct, incorrect);
    }

    // This is unreachable
    return DesyncingTimerPair(System::Timer(), System::Timer());
}

/// @brief Sets up the race config for the replay
/// @param config The race config instance
/// @param arg Unused optional argument
/// @details Passes the raw ghost to the race config and makes the first player a ghost player.
void KReplaySystem::OnInit(System::RaceConfig *config, void * /* arg */) {
    config->setGhost(Instance()->m_currentRawGhost);
    config->raceScenario().players[0].type = System::RaceConfig::Player::Type::Ghost;
}

} // namespace Kinoko
