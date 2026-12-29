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
/// @see @ref krkg_file_format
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
    /// @brief The minor versions of the `.krkg` format, each named after what it added
    enum Changelog {
        Initial = 1,          ///< Position and full rotation
        AddedExtVel = 2,      ///< External velocity
        AddedIntVel = 3,      ///< Internal velocity
        AddedSpeed = 4,       ///< Speed, acceleration, and soft speed limit
        AddedRotation = 5,    ///< Main rotation and second angular velocity
        AddedCheckpoints = 6, ///< Race completion, checkpoint ID, and respawn ID

        Latest = AddedCheckpoints, ///< Internal only, used to identify the current minor version
    };

    /// @brief The header of a test suite binary
    struct TestSuiteHeader {
        u16 numTestCases; ///< The number of test cases in the binary
        u16 versionMajor; ///< The major version of the suite binary format
        u16 versionMinor; ///< The minor version of the suite binary format

        /// @brief Initializes the header object from the provided stream
        /// @param stream The stream to read suite header data from
        void read(EGG::RamStream &stream) {
            numTestCases = stream.read_u16();
            versionMajor = stream.read_u16();
            versionMinor = stream.read_u16();
        }
    };

    STATIC_ASSERT(sizeof(TestSuiteHeader) == 0x6);

    /// @brief The header of a `.krkg` file
    struct TestHeader {
        u32 signature;     ///< Always `KRKG`
        u16 byteOrderMark; ///< 0xFEFF if the file is big-endian (always the case)
        u16 frameCount;    ///< The number of frames of test data
        u16 versionMajor;  ///< The major version of the file
        u16 versionMinor;  ///< The minor version of the file (see `Changelog`)
        u32 dataOffset;    ///< The offset of the test data from the start of the file

        /// @brief Initializes the header struct from the provided big-endian stream
        /// @param stream The big-endian stream to read from
        void read(EGG::RamStream &stream) {
            signature = stream.read_u32();
            byteOrderMark = stream.read_u16();
            frameCount = stream.read_u16();
            versionMajor = stream.read_u16();
            versionMinor = stream.read_u16();
            dataOffset = stream.read_u32();
        }
    };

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

    STATIC_ASSERT(sizeof(TestData) == 0x64);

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
    void validateHeader(const TestHeader &header, size_t fileSize);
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

    u16 m_versionMinor; ///< The minor version of the current `.krkg` file
    u16 m_frameCount;   ///< The number of frames in the current `.krkg` file
    u32 m_currentFrame; ///< The frame currently being tested
    bool m_sync;        ///< Whether the current test case has matched on every frame so far

    /// @brief The major version of the `.krkg` file expected by Kinoko
    /// @details If we ever bump KRKGs to a new version that breaks the current incremental parsing
    /// logic, then this version should be incremented in the same commit as the new parsing
    /// changes. This will prevent older versions of Kinoko from attempting to parse newer
    /// incompatible KRKG formats.
    static constexpr u16 CURRENT_MAJOR_VERSION = 0;

    /// @brief Expected @ref TestData size for previous and current minor revisions
    /// @details Used to check header validity while still supporting older minor versions.
    static constexpr std::array<size_t, Latest> MINOR_VERSION_DATA_SIZE = {0x1C, 0x28, 0x34, 0x40,
            0x5C, 0x64};
};

} // namespace Kinoko
