#include "KTestSystem.hh"

#include "host/SceneCreatorDynamic.hh"

#include <egg/core/Heap.hh>

#include <game/kart/KartObject.hh>
#include <game/kart/KartObjectManager.hh>
#include <game/system/RaceManager.hh>

#include <abstract/File.hh>

#include <cstring>

namespace Kinoko {

/// @brief Initializes the system
/// @details Creates the scene manager, registers @ref OnInit() as the race config's init callback,
/// and clears `results.txt`. In suite mode, reads the test cases with @ref initSuite(). Then starts
/// the first test case and changes to the root scene.
void KTestSystem::init() {
    auto *sceneCreator = EGG::egg_new<Host::SceneCreatorDynamic>();
    m_sceneMgr = EGG::egg_new<EGG::SceneManager>(sceneCreator);

    System::RaceConfig::RegisterInitCallback(OnInit, nullptr);
    Abstract::File::Remove("results.txt");

    if (m_testMode == Host::EOption::Suite) {
        initSuite();
    }

    startNextTestCase();
    m_sceneMgr->changeScene(0);
}

/// @brief Reads the list of test cases from the suite file
/// @details Panics in the following scenarios:
/// - If the suite's version isn't supported
/// - If a test case's signatures or lengths don't match its data
/// - If the file is truncated
/// - If the suite has no test cases
void KTestSystem::initSuite() {
    constexpr size_t SUITE_HEADER_SIZE = 3 * sizeof(u16);
    constexpr u32 TEST_HEADER_SIGNATURE = 0x54535448; // TSTH
    constexpr u32 TEST_FOOTER_SIGNATURE = 0x54535446; // TSTF
    constexpr u16 SUITE_MAJOR_VER = 1;
    constexpr u16 SUITE_MAX_MINOR_VER = 0;

    if (!m_stream.safe(SUITE_HEADER_SIZE)) {
        PANIC("The suite file is too short to read its header!");
    }

    TestSuiteHeader header;
    header.read(m_stream);

    if (header.versionMajor != SUITE_MAJOR_VER || header.versionMinor > SUITE_MAX_MINOR_VER) {
        PANIC("Version not supported! Provided file is %d.%d while Kinoko supports up to %d.%d",
                header.versionMajor, header.versionMinor, SUITE_MAJOR_VER, SUITE_MAX_MINOR_VER);
    }

    if (header.numTestCases == 0) {
        PANIC("The suite file has no test cases!");
    }

    for (u16 i = 0; i < header.numTestCases; ++i) {
        // Check it's safe to read the signature, totalSize, and nameLen
        if (!m_stream.safe(sizeof(u32) + 2 * sizeof(u16))) {
            PANIC("Prematurely reached suite EOF!");
        }

        // Validate alignment
        u32 sig = m_stream.read_u32();
        if (sig != TEST_HEADER_SIGNATURE) {
            PANIC("Invalid suite test case signature! Got 0x%X, expected 0x%X", sig,
                    TEST_HEADER_SIGNATURE);
        }

        u16 totalSize = m_stream.read_u16();
        TestCase testCase;

        u16 nameLen = m_stream.read_u16();
        testCase.name = m_stream.read_string();
        if (nameLen != testCase.name.size() + 1) {
            PANIC("Test case name length mismatch!");
        }

        if (!m_stream.safe(sizeof(u16))) {
            PANIC("Prematurely reached suite EOF!");
        }

        u16 rkgPathLen = m_stream.read_u16();
        testCase.rkgPath = m_stream.read_string();
        if (rkgPathLen != testCase.rkgPath.size() + 1) {
            PANIC("Test case RKG Path length mismatch!");
        }

        if (!m_stream.safe(sizeof(u16))) {
            PANIC("Prematurely reached suite EOF!");
        }

        u16 krkgPathLen = m_stream.read_u16();
        testCase.krkgPath = m_stream.read_string();
        if (krkgPathLen != testCase.krkgPath.size() + 1) {
            PANIC("Test case KRKG Path length mismatch!");
        }

        if (!m_stream.safe(sizeof(u16) + sizeof(u32))) {
            PANIC("Prematurely reached suite EOF!");
        }

        testCase.targetFrame = m_stream.read_u16();

        // Validate alignment
        if (m_stream.read_u32() != TEST_FOOTER_SIGNATURE) {
            PANIC("Invalid binary data for test case!");
        }

        if (totalSize != sizeof(u16) * 4 + nameLen + rkgPathLen + krkgPathLen) {
            PANIC("Unexpected bytes in test case");
        }

        m_testCases.push(testCase);
    }

    // Free the buffer before m_stream is overwritten in startNextTestCase()
    delete[] m_stream.data();
}

/// @brief Executes a frame
/// @details Calls `EGG::SceneManager::calc()` on @ref m_sceneMgr.
void KTestSystem::calc() {
    m_sceneMgr->calc();
}

/// @brief Executes a run
/// @return Whether every test case synced
/// @details Runs every test case in order, recreating the race scene between test cases. A test
/// case that desyncs doesn't stop the remaining test cases from running.
bool KTestSystem::run() {
    bool success = true;

    while (true) {
        success &= runTest();

        if (!popTestCase()) {
            break;
        }

        // TODO: Use a system heap! We currently have a dependency on the scene heap
        m_sceneMgr->destroyScene(m_sceneMgr->currentScene());
        startNextTestCase();
        m_sceneMgr->createScene(2, m_sceneMgr->currentScene());
    }

    return success;
}

/// @brief Parses non-generic command line options
/// @param argc The number of arguments
/// @param argv The arguments
/// @return Whether the options are valid
/// @details Accepts either a suite file, or a ghost and a `.krkg` file with an optional target
/// frame. A target frame of 0 or above the `.krkg` file's frame count tests every frame.
bool KTestSystem::parseOptions(int argc, char **argv) {
    if (argc == 0) {
        return OptionError("No options specified for mode 'test'!");
    }

    std::optional<char *> rkgPath;
    std::optional<char *> krkgPath;
    std::optional<u16> target;

    for (int i = 0; i < argc; ++i) {
        std::optional<Host::EOption> flag = Host::Option::CheckFlag(argv[i]);
        if (!flag) {
            return OptionError("Expected a flag! Got: %s", argv[i]);
        }

        switch (*flag) {
        case Host::EOption::Suite: {
            if (m_testMode != Host::EOption::Invalid) {
                return OptionError("--suite cannot be repeated or combined with --ghost/--krkg!");
            }

            m_testMode = Host::EOption::Suite;

            if (i + 1 >= argc) {
                return OptionError("No suite file specified for mode 'test'!");
            }

            size_t size;
            u8 *data = Abstract::File::LoadHost(argv[++i], size);

            if (size == 0) {
                PANIC("Failed to load suite data!");
            }

            m_stream = EGG::RamStream(data, size);
            m_stream.setEndian(std::endian::big);

        } break;
        case Host::EOption::Ghost:
            if (m_testMode != Host::EOption::Invalid && m_testMode != Host::EOption::Ghost) {
                return OptionError("--ghost cannot be combined with --suite!");
            }

            if (rkgPath) {
                return OptionError("--ghost cannot be repeated!");
            }

            m_testMode = Host::EOption::Ghost;

            if (i + 1 >= argc) {
                return OptionError("No ghost file specified for mode 'test'!");
            }

            rkgPath = argv[++i];

            break;
        case Host::EOption::KRKG:
            if (m_testMode != Host::EOption::Invalid && m_testMode != Host::EOption::Ghost) {
                return OptionError("--krkg cannot be combined with --suite!");
            }

            if (krkgPath) {
                return OptionError("--krkg cannot be repeated!");
            }

            m_testMode = Host::EOption::Ghost;

            if (i + 1 >= argc) {
                return OptionError("No KRKG file specified for mode 'test'!");
            }

            krkgPath = argv[++i];

            break;
        case Host::EOption::TargetFrame: {
            if (target) {
                return OptionError("--framecount cannot be repeated!");
            }

            if (i + 1 >= argc) {
                return OptionError("No target frame specified for mode 'test'!");
            }

            if (strlen(argv[++i]) > 5) {
                return OptionError("Target frame has too many digits! Got: %s", argv[i]);
            }

            s32 value = atoi(argv[i]);
            if (value < 0 || value > std::numeric_limits<u16>::max()) {
                return OptionError("Target frame is out of bounds (expected 0-65535)! Got: %d",
                        value);
            }

            target = static_cast<u16>(value);
        } break;
        case Host::EOption::Help:
            // main.cc only handles the help flag immediately after the mode, so ignore it here
            break;
        case Host::EOption::Invalid:
            return OptionError("Invalid flag! Got: %s", argv[i]);
        default:
            return OptionError("%s is not supported in mode 'test'!", argv[i]);
        }
    }

    if (target && m_testMode != Host::EOption::Ghost) {
        return OptionError("--framecount is only supported in a single ghost test!");
    }

    if (m_testMode == Host::EOption::Ghost) {
        if (!rkgPath) {
            return OptionError("--krkg requires --ghost!");
        }

        if (!krkgPath) {
            return OptionError("--ghost requires --krkg!");
        }

        if (!target) {
            target = 0;
        }

        m_testCases.emplace(*rkgPath, *rkgPath, *krkgPath, *target);
    }

    return true;
}

/// @brief Creates the singleton instance of the @ref KTestSystem
/// @return A pointer to the newly created @ref KTestSystem instance
/// @pre The singleton instance of the @ref KTestSystem must not already exist
KTestSystem *KTestSystem::CreateInstance() {
    ASSERT(!s_instance);
    s_instance = EGG::egg_new<KTestSystem>();
    return static_cast<KTestSystem *>(s_instance);
}

/// @brief Destroys the singleton instance of the @ref KTestSystem
/// @pre The singleton instance of the @ref KTestSystem must already exist
void KTestSystem::DestroyInstance() {
    ASSERT(s_instance);
    auto *instance = s_instance;
    s_instance = nullptr;
    EGG::egg_delete(instance);
}

/// @brief Private constructor
/// @details Sets @ref m_sceneMgr to `nullptr`, and @ref m_testMode to `Host::EOption::Invalid`
/// until @ref parseOptions() picks a mode.
KTestSystem::KTestSystem() : m_sceneMgr(nullptr), m_testMode(Host::EOption::Invalid) {}

/// @brief Private virtual destructor that destroys the scene manager
KTestSystem::~KTestSystem() {
    if (s_instance) {
        s_instance = nullptr;
        WARN("KTestSystem instance not explicitly handled!");
    }

    EGG::egg_delete(m_sceneMgr);
}

/// @brief Compares a value against the expected value and reports a mismatch
/// @tparam T The type of the values, either an integral type or a type convertible to
/// `std::string`
/// @param t0 The expected value
/// @param t1 The observed value
/// @param name The name of the value, used in the report
/// @details On a mismatch, reports both values and sets @ref m_sync to `false`. Integers are
/// reported directly, and other types are converted to `std::string` first. The failed test case
/// is only reported for the first mismatch.
template <typename T>
void KTestSystem::checkDesync(const T &t0, const T &t1, const char *name) {
    if (t0 == t1) {
        return;
    }

    if (m_sync) {
        REPORT("Test Case Failed: %s [%u / %hu]", getCurrentTestCase().name.c_str(), m_currentFrame,
                m_frameCount);
    }

    REPORT("DESYNC! Name: %s", name);

    if constexpr (IntegralType<T>) {
        REPORT("Expected: %d", t0);
        REPORT("Observed: %d", t1);
    } else {
        m_sceneMgr->currentScene()->heap()->enableAllocation();

        std::string s0(t0);
        std::string s1(t1);
        REPORT("Expected: %s", s0.c_str());
        REPORT("Observed: %s", s1.c_str());

        m_sceneMgr->currentScene()->heap()->disableAllocation();
    }

    m_sync = false;
}

/// @brief Compares a float against the expected value and reports a mismatch
/// @param t0 The expected value
/// @param t1 The observed value
/// @param name The name of the value, used in the report
/// @details On a mismatch, reports both values as raw hex and as decimal, and sets @ref m_sync
/// to `false`. The failed test case is only reported for the first mismatch.
void KTestSystem::checkDesync(const f32 &t0, const f32 &t1, const char *name) {
    if (t0 == t1) {
        return;
    }

    m_sceneMgr->currentScene()->heap()->enableAllocation();

    if (m_sync) {
        REPORT("Test Case Failed: %s [%u / %hu]", getCurrentTestCase().name.c_str(), m_currentFrame,
                m_frameCount);
    }

    REPORT("DESYNC! Name: %s", name);
    std::string s0 = std::to_string(t0);
    std::string s1 = std::to_string(t1);
    REPORT("Expected: 0x%08X | %s", f2u(t0), s0.c_str());
    REPORT("Observed: 0x%08X | %s", f2u(t1), s1.c_str());

    m_sceneMgr->currentScene()->heap()->disableAllocation();

    m_sync = false;
}

/// @brief Loads the `.krkg` file of the current test case
/// @details Checks that the size of the KRKG file is at least the size of the header. Reads the
/// header and calls @ref validateHeader() to check header validity. Resets @ref m_currentFrame and
/// @ref m_sync. Also resolves the target frame to at most the file's frame count, where 0 means
/// every frame. In suite mode, a target frame past the end of the file is logged as a warning,
/// since it's likely a mistake in the suite.
/// @see @ref krkg_file_format
void KTestSystem::startNextTestCase() {
    size_t size;
    u8 *krkg = Abstract::File::LoadHost(getCurrentTestCase().krkgPath.data(), size);

    if (size < sizeof(TestHeader)) {
        PANIC("The specified KRKG file was too short to read the header! %s",
                getCurrentTestCase().krkgPath.c_str());
    }

    m_stream = EGG::RamStream(krkg, static_cast<u32>(size));

    TestHeader header;
    header.read(m_stream);
    validateHeader(header, size);

    m_frameCount = header.frameCount;
    m_versionMinor = header.versionMinor;
    m_currentFrame = -1;
    m_sync = true;
    m_stream.jump(header.dataOffset);

    // A target frame of 0 means all frames.
    // A target past the end of the KRKG is clamped to its frame count.
    auto &testCase = m_testCases.front();
    if (testCase.targetFrame == 0) {
        testCase.targetFrame = m_frameCount;
    } else if (testCase.targetFrame > m_frameCount) {
        testCase.targetFrame = m_frameCount;
    }
}

/// @brief Checks that the KRKG header is valid
/// @param header The header of the KRKG file
/// @param fileSize The total size in bytes of the KRKG file
/// @details Checks that the header begins with the `KRKG` signature and that the file is
/// big-endian. Checks that the major and minor versions are supported by this version of Kinoko.
/// Lastly, checks that @ref TestHeader::dataOffset points after the header, and that @ref
/// TestHeader::frameCount corresponds with all the packet data contained in the file.
void KTestSystem::validateHeader(const TestHeader &header, size_t fileSize) {
    constexpr u16 BOM_BIG = 0xFEFF;
    constexpr u32 KRKG_SIGNATURE = 0x4B524B47; // KRKG

    // Validate header
    if (header.signature != KRKG_SIGNATURE) {
        PANIC("Invalid KRKG signature in header! Expected 0x%X, got 0x%X", KRKG_SIGNATURE,
                header.signature);
    }

    if (header.byteOrderMark != BOM_BIG) {
        PANIC("Invalid byte order mark! KRKG files must be big-endian (0x%04X), got 0x%04X.",
                BOM_BIG, header.byteOrderMark);
    }

    if (header.versionMajor != CURRENT_MAJOR_VERSION) {
        PANIC("Attempted to read %s KRKG version (%hu)! This version of Kinoko only "
              "supports KRKG versions %hu.x.",
                header.versionMajor > CURRENT_MAJOR_VERSION ? "a newer" : "an older",
                header.versionMajor, CURRENT_MAJOR_VERSION);
    }

    if (header.versionMinor < 1 || header.versionMinor > Latest) {
        PANIC("This version of Kinoko only supports minor versions between 1 and %d, got %d",
                Latest, header.versionMinor);
    }

    if (header.dataOffset < sizeof(TestHeader)) {
        PANIC("KRKG header's data offset points to within the header!");
    }

    if (header.dataOffset > fileSize) {
        PANIC("KRKG header's data offset points beyond the KRKG file's size!");
    }

    // The size of a frame's packet data varies based on the minor version
    size_t headerDataSize = fileSize - header.dataOffset;
    size_t frameDataSize = MINOR_VERSION_DATA_SIZE[header.versionMinor - 1];
    if (headerDataSize != (header.frameCount + 1) * frameDataSize) {
        PANIC("KRKG framecount (%hu) does not match the size of its frame data!",
                header.frameCount);
    }
}

/// @brief Pops the current test case and frees its `.krkg` data
/// @return Whether there are test cases left to run
bool KTestSystem::popTestCase() {
    ASSERT(m_testCases.size() > 0);
    m_testCases.pop();
    delete[] m_stream.data();

    return !m_testCases.empty();
}

/// @brief Advances to the next frame and tests it
/// @return Whether the test case should keep running
/// @details The test case stops once it passes its target frame, which reports a pass, or once
/// a frame desyncs. @ref m_currentFrame starts at -1, so the first call tests frame 0.
bool KTestSystem::calcTest() {
    ++m_currentFrame;

    // Check if we're out of frames
    u16 targetFrame = getCurrentTestCase().targetFrame;
    ASSERT(targetFrame <= m_frameCount);
    if (m_currentFrame > targetFrame) {
        REPORT("Test Case Passed: %s [%d / %d]", getCurrentTestCase().name.c_str(), targetFrame,
                m_frameCount);
        return false;
    }

    // Test the current frame
    testFrame(findCurrentFrameEntry());
    return m_sync;
}

/// @brief Reads the next frame's test data from @ref m_stream
/// @return The test data of the current frame
/// @details Only reads the fields that the `.krkg` file's version includes. The rest stay zero.
KTestSystem::TestData KTestSystem::findCurrentFrameEntry() {
    EGG::Vector3f pos;
    EGG::Quatf fullRot;
    EGG::Vector3f extVel;
    EGG::Vector3f intVel;
    f32 speed = 0.0f;
    f32 acceleration = 0.0f;
    f32 softSpeedLimit = 0.0f;
    EGG::Quatf mainRot = EGG::Quatf::ident; // Initialize to avoid maybe-uninitialized warning
    EGG::Vector3f angVel2;
    f32 raceCompletion = 0.0f;
    u16 checkpointId = 0;
    u8 jugemId = 0;

    pos.read(m_stream);
    fullRot.read(m_stream);

    if (m_versionMinor >= Changelog::AddedExtVel) {
        extVel.read(m_stream);
    }

    if (m_versionMinor >= Changelog::AddedIntVel) {
        intVel.read(m_stream);
    }

    if (m_versionMinor >= Changelog::AddedSpeed) {
        speed = m_stream.read_f32();
        acceleration = m_stream.read_f32();
        softSpeedLimit = m_stream.read_f32();
    }

    if (m_versionMinor >= Changelog::AddedRotation) {
        mainRot.read(m_stream);
        angVel2.read(m_stream);
    }

    if (m_versionMinor >= Changelog::AddedCheckpoints) {
        raceCompletion = m_stream.read_f32();
        checkpointId = m_stream.read_u16();
        jugemId = m_stream.read_u8();
        m_stream.skip(1);
    }

    TestData data;
    data.pos = pos;
    data.fullRot = fullRot;
    data.extVel = extVel;
    data.intVel = intVel;
    data.speed = speed;
    data.acceleration = acceleration;
    data.softSpeedLimit = softSpeedLimit;
    data.mainRot = mainRot;
    data.angVel2 = angVel2;
    data.raceCompletion = raceCompletion;
    data.checkpointId = checkpointId;
    data.jugemId = jugemId;
    return data;
}

/// @brief Compares the kart's state against the frame's test data
/// @param data The test data to compare against
/// @details Only compares the fields that the `.krkg` file's version includes. Every field is
/// checked, even after a mismatch, so that every desyncing value is reported.
void KTestSystem::testFrame(const TestData &data) {
    auto *object = Kart::KartObjectManager::Instance()->object(0);
    const auto &pos = object->pos();
    const auto &fullRot = object->fullRot();
    const auto &extVel = object->extVel();
    const auto &intVel = object->intVel();
    f32 speed = object->speed();
    f32 acceleration = object->acceleration();
    f32 softSpeedLimit = object->softSpeedLimit();
    const auto &mainRot = object->mainRot();
    const auto &angVel2 = object->angVel2();

    const auto &player = System::RaceManager::Instance()->player();
    f32 raceCompletion = player.raceCompletion();
    u16 checkpointId = player.checkpointId();
    u8 jugemId = player.jugemId();

    switch (m_versionMinor) {
    case Changelog::AddedCheckpoints:
        checkDesync(data.raceCompletion, raceCompletion, "raceCompletion");
        checkDesync(data.checkpointId, checkpointId, "checkpointId");
        checkDesync(data.jugemId, jugemId, "jugemId");
        [[fallthrough]];
    case Changelog::AddedRotation:
        checkDesync(data.mainRot, mainRot, "mainRot");
        checkDesync(data.angVel2, angVel2, "angVel2");
        [[fallthrough]];
    case Changelog::AddedSpeed:
        checkDesync(data.speed, speed, "speed");
        checkDesync(data.acceleration, acceleration, "acceleration");
        checkDesync(data.softSpeedLimit, softSpeedLimit, "softSpeedLimit");
        [[fallthrough]];
    case Changelog::AddedIntVel:
        checkDesync(data.intVel, intVel, "intVel");
        [[fallthrough]];
    case Changelog::AddedExtVel:
        checkDesync(data.extVel, extVel, "extVel");
        [[fallthrough]];
    default:
        checkDesync(data.pos, pos, "pos");
        checkDesync(data.fullRot, fullRot, "fullRot");
    }
}

/// @brief Runs the current test case until it passes its target frame or desyncs
/// @return Whether the test case synced
/// @details Appends the result to `results.txt` via @ref writeTestOutput().
bool KTestSystem::runTest() {
    while (calcTest()) {
        calc();
    }

    // TODO: Use a system heap! std::string relies on heap allocation
    // The heap is destroyed after this and there is no further allocation, so it's not re-disabled
    m_sceneMgr->currentScene()->heap()->enableAllocation();
    writeTestOutput();
    return m_sync;
}

/// @brief Appends the current test case's result to `results.txt`
/// @details Writes four lines: the test case's name, 1 if it synced or 0 if it didn't, the target
/// frame, and the `.krkg` file's frame count.
void KTestSystem::writeTestOutput() const {
    std::string outStr(getCurrentTestCase().name.data());
    outStr += "\n" + std::string(m_sync ? "1" : "0") + "\n";
    outStr += std::to_string(getCurrentTestCase().targetFrame) + "\n";
    outStr += std::to_string(m_frameCount) + "\n";
    Abstract::File::Append("results.txt", outStr.c_str(), outStr.size());
}

/// @brief Gets the current test case
/// @return The test case at the front of the queue
/// @pre There must be at least one test case in the queue
const KTestSystem::TestCase &KTestSystem::getCurrentTestCase() const {
    ASSERT(!m_testCases.empty());
    return m_testCases.front();
}

/// @brief Sets up the race config for the current test case
/// @param config The race config instance
/// @param arg Unused optional argument
/// @details Loads the test case's ghost, passes it to the race config, and makes the first player
/// a ghost player.
void KTestSystem::OnInit(System::RaceConfig *config, void * /* arg */) {
    size_t size;
    u8 *rkg = Abstract::File::LoadHost(Instance()->getCurrentTestCase().rkgPath.data(), size);
    config->setGhost({rkg, size});
    delete[] rkg;

    config->raceScenario().players[0].type = System::RaceConfig::Player::Type::Ghost;
}

} // namespace Kinoko
