#pragma once

#include "host/KSystem.hh"

#include <egg/core/SceneManager.hh>

#include <game/system/RaceConfig.hh>

#include <string>

namespace Kinoko {

/// @brief Kinoko system designed to execute replays
/// @details Replays a single ghost `.rkg` file and checks that the race and lap times match the
/// ghost's. Failures are appended to `results.txt`.
class KReplaySystem final : public KSystem {
public:
    void init() override;
    void calc() override;
    bool run() override;
    void parseOptions(int argc, char **argv) override;

    /// @beginSingletonFuncs

    static KReplaySystem *CreateInstance();
    static void DestroyInstance();

    /// @brief Returns the singleton instance of the @ref KReplaySystem
    /// @return A pointer to the singleton instance of the @ref KReplaySystem
    [[nodiscard]] static KReplaySystem *Instance() {
        return static_cast<KReplaySystem *>(s_instance);
    }

    /// @endSingletonFuncs

private:
    /// @brief The expected and observed values of a desyncing timer, in that order
    typedef std::pair<System::Timer, System::Timer> DesyncingTimerPair;

    EGG_NEW_DELETE_FRIEND

    KReplaySystem();
    ~KReplaySystem() override;

    /// @brief Deleted copy constructor
    KReplaySystem(const KReplaySystem &) = delete;

    /// @brief Deleted move constructor
    KReplaySystem(KReplaySystem &&) = delete;

    [[nodiscard]] bool calcEnd() const;
    void reportFail(const std::string &msg) const;

    [[nodiscard]] bool success() const;
    [[nodiscard]] s32 getDesyncingTimerIdx() const;
    [[nodiscard]] DesyncingTimerPair getDesyncingTimer(s32 i) const;

    static void OnInit(System::RaceConfig *config, void *arg);

    EGG::SceneManager *m_sceneMgr; ///< The scene manager that runs the race

    const char *m_currentGhostFileName;      ///< The path of the ghost file, as passed in
    const System::GhostFile *m_currentGhost; ///< The parsed ghost, used to check the timers
    const u8 *m_currentRawGhost;             ///< The raw ghost data, passed to the race config
    size_t m_currentRawGhostSize;            ///< The size of @ref m_currentRawGhost in bytes
};

} // namespace Kinoko
