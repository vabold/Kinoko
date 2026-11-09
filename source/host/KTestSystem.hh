#pragma once

#include "host/KSystem.hh"
#include "host/Option.hh"

#include <egg/core/SceneManager.hh>
#include <egg/math/Quat.hh>

#include <game/system/RaceConfig.hh>

#include <queue>
#include <string_view>

namespace Kinoko {

/// @brief Kinoko system designed to execute tests
/// @details A test case is made of a ghost `.rkg` file, a `.krkg` file with the expected state of
/// the kart on each frame, and a target frame at which the test ends. Each frame, the kart's state
/// is compared against the `.krkg` data, and the test fails on the first frame that doesn't match.
/// The system runs either a single test case or a suite of test cases, and writes the results to
/// `results.txt`.
class KTestSystem final : public KSystem {
public:
    void init() override;
    void calc() override;
    bool run() override;
    [[nodiscard]] bool parseOptions(int argc, char **argv) override;

    /// @beginSingletonFuncs

    static KTestSystem *CreateInstance();
    static void DestroyInstance();

    /// @brief Returns the singleton instance of the @ref KTestSystem
    /// @return A pointer to the singleton instance of the @ref KTestSystem
    [[nodiscard]] static KTestSystem *Instance() {
        return static_cast<KTestSystem *>(s_instance);
    }

    /// @endSingletonFuncs

    /// @brief The command line usage for test mode
    static constexpr std::string_view HELP =
            "Usage: kinoko test -s <suite>\n"
            "       kinoko test -g <ghost> -k <krkg> [-f <frame>]\n"
            "\n"
            "Validates ghosts frame-by-frame against reference data captured from the game.\n"
            "\n"
            "Options:\n"
            "  -s, --suite <file>        Run all test cases in a suite (e.g. testCases.bin)\n"
            "  -g, --ghost <file>        Ghost (.rkg) to test; requires --krkg\n"
            "  -k, --krkg <file>         Reference data (.krkg) for --ghost\n"
            "  -f, --framecount <frame>  Frame to validate up to (0-65535); requires --ghost\n"
            "                            0 or past the end validates the entire ghost\n"
            "  -h, --help                Show this help message\n"
            "\n"
            "Examples:\n"
            "  kinoko test -s testCases.bin\n"
            "  kinoko test -g ghost.rkg -k ghost.krkg -f 1000\n";

private:
    /// @brief A single test case
    struct TestCase {
        std::string name;     ///< The name of the test case, used in reports
        std::string rkgPath;  ///< The path of the ghost `.rkg` file
        std::string krkgPath; ///< The path of the `.krkg` file
        u16 targetFrame;      ///< The last frame to test (0 means every frame in the `.krkg` file)
    };

    /// @brief The expected state of the kart on one frame, as read from the `.krkg` file
    /// @details Fields added after version 0.1 are zero when testing an older `.krkg` file.
    struct TestData {
        EGG::Vector3f pos;  ///< Expected @ref Kart::KartDynamics::m_pos
        EGG::Quatf fullRot; ///< Expected @ref Kart::KartDynamics::m_fullRot
        // Added in 0.2
        EGG::Vector3f extVel; ///< Expected @ref Kart::KartDynamics::m_extVel
        // Added in 0.3
        EGG::Vector3f intVel; ///< Expected @ref Kart::KartDynamics::m_intVel
        // Added in 0.4
        f32 speed;          ///< Expected @ref Kart::KartMove::m_speed
        f32 acceleration;   ///< Expected @ref Kart::KartMove::m_acceleration
        f32 softSpeedLimit; ///< Expected @ref Kart::KartMove::m_softSpeedLimit
        // Added in 0.5
        EGG::Quatf mainRot;    ///< Expected @ref Kart::KartDynamics::m_mainRot
        EGG::Vector3f angVel2; ///< Expected @ref Kart::KartDynamics::m_angVel2
        // Added in 0.6
        f32 raceCompletion; ///< Expected @ref System::RaceManager::Player::m_raceCompletion
        u16 checkpointId;   ///< Expected @ref System::RaceManager::Player::m_checkpointId
        u8 jugemId;         ///< Expected @ref System::RaceManager::Player::m_jugemId
    };

    EGG_NEW_DELETE_FRIEND

    KTestSystem();
    ~KTestSystem() override;

    /// @brief Deleted copy constructor
    KTestSystem(const KTestSystem &) = delete;

    /// @brief Deleted move constructor
    KTestSystem(KTestSystem &&) = delete;

    template <typename T>
    void checkDesync(const T &t0, const T &t1, const char *name);

    void checkDesync(const f32 &t0, const f32 &t1, const char *name);

    void initSuite();

    void startNextTestCase();
    bool popTestCase();

    bool calcTest();
    [[nodiscard]] TestData findCurrentFrameEntry();
    void testFrame(const TestData &data);

    bool runTest();
    void writeTestOutput() const;

    [[nodiscard]] const TestCase &getCurrentTestCase() const;

    static void OnInit(System::RaceConfig *config, void *arg);

    EGG::SceneManager *m_sceneMgr; ///< The scene manager that runs the race

    /// @brief The data being read
    /// @details Holds the suite file while @ref initSuite() runs, and the current test case's
    /// `.krkg` file after that.
    EGG::RamStream m_stream;

    std::queue<TestCase, alloc_deque<TestCase>> m_testCases; ///< The test cases left to run
    Host::EOption m_testMode; ///< Differentiates between test suite and ghost+krkg

    u16 m_versionMajor; ///< The major version of the current `.krkg` file
    u16 m_versionMinor; ///< The minor version of the current `.krkg` file
    u16 m_frameCount;   ///< The number of frames in the current `.krkg` file
    u16 m_currentFrame; ///< The frame currently being tested
    bool m_sync;        ///< Whether the current test case has matched on every frame so far
};

} // namespace Kinoko
