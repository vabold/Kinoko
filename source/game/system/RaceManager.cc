#include "RaceManager.hh"

#include "game/system/CourseMap.hh"
#include "game/system/KPadDirector.hh"
#include "game/system/map/MapdataCheckPath.hh"
#include "game/system/map/MapdataStartPoint.hh"

#include "game/kart/KartObject.hh"
#include "game/kart/KartObjectManager.hh"
#include "game/kart/KartState.hh"

namespace Kinoko::System {

/// @addr{0x80532F88}
/// @brief Initializes all player instances
/// @details For Kinoko, we only have one player, so this just calls @ref Player::init() on
/// @ref m_player.
void RaceManager::init() {
    m_player.init();
}

/// @addr{0x805362DC}
/// @brief Fetches the starting position and rotation for the player
/// @param pos Out parameter that will be set to the starting position of the player's kart
/// @param angles Out parameter that will be set to the starting rotation of the player's kart
/// @details Uses the course's first start point. If the course has no start points, sets the
/// position to zero and the angles to `(1, 0, 0)`.
/// @todo When expanding to other gamemodes, we will need to pass the player index
void RaceManager::findKartStartPoint(EGG::Vector3f &pos, EGG::Vector3f &angles) {
    u32 placement = 1;
    u32 playerCount = 1;
    u32 startPointIdx = 0;

    const MapdataStartPoint *kartpoint = CourseMap::Instance()->getStartPoint(startPointIdx);

    if (kartpoint) {
        kartpoint->findKartStartPoint(pos, angles, placement - 1, playerCount);
    } else {
        pos.setZero();
        angles = EGG::Vector3f::ex;
    }
}

/// @addr{0x80533C6C}
/// @brief Ends the race for the specified player
/// @param idx The index of the player who finished (unused)
/// @details For Kinoko, we only have one player, so this simply sets the race stage to
/// @ref Stage::FinishGlobal.
void RaceManager::endPlayerRace(u32 /*idx*/) {
    // We only have one player, so most of the logic is much simpler
    m_stage = Stage::FinishGlobal;
}

/// @addr{0x805331B4}
/// @brief Every frame, updates the timers and the player's race state, and advances the race
/// stage
/// @details After the intro, moves to @ref Stage::Countdown and signals via
/// @ref KPadDirector::startGhostProxies() that ghost inputs should start being read. After the
/// countdown, starts the race timer and moves to @ref Stage::Race.
void RaceManager::calc() {
    constexpr u16 STAGE_INTRO_DURATION = 172;

    m_timerManager.calc();
    m_player.calc();

    switch (m_stage) {
    case Stage::Intro:
        if (++m_introTimer >= STAGE_INTRO_DURATION) {
            m_stage = Stage::Countdown;
            KPadDirector::Instance()->startGhostProxies();
        }
        break;
    case Stage::Countdown:
        if (++m_timer >= STAGE_COUNTDOWN_DURATION) {
            m_timerManager.setStarted(true);
            m_stage = Stage::Race;
        }
        break;
    case Stage::Race:
        ++m_timer;
        break;
    default:
        break;
    }
}

/// @addr{0x8053621C}
/// @brief Gets the respawn point associated with the player's current respawn ID
/// @return A pointer to the corresponding @ref MapdataJugemPoint, or `nullptr` if the respawn ID
/// is out of range
/// @details A negative respawn ID is treated as zero.
const MapdataJugemPoint *RaceManager::jugemPoint() const {
    s8 jugemId = std::max<s8>(m_player.jugemId(), 0);
    return System::CourseMap::Instance()->getJugemPoint(static_cast<u16>(jugemId));
}

/// @addr{0x80532084}
/// @brief Creates the singleton instance of the @ref RaceManager
/// @return A pointer to the newly created @ref RaceManager instance
/// @pre The singleton instance of the @ref RaceManager must not already exist
RaceManager *RaceManager::CreateInstance() {
    ASSERT(!s_instance);
    s_instance = EGG::egg_new<RaceManager>();
    return s_instance;
}

/// @addr{0x805320D4}
/// @brief Destroys the singleton instance of the @ref RaceManager
/// @pre The singleton instance of the @ref RaceManager must already exist
void RaceManager::DestroyInstance() {
    ASSERT(s_instance);
    auto *instance = s_instance;
    s_instance = nullptr;
    EGG::egg_delete(instance);
}

/// @addr{0x805327A0}
/// @brief Private constructor
/// @details Seeds the random number generator with @ref RNG_SEED, sets the stage to
/// @ref Stage::Intro, and zeroes both timers.
RaceManager::RaceManager()
    : m_random(RNG_SEED), m_stage(Stage::Intro), m_introTimer(0), m_timer(0) {}

/// @addr{0x80532E3C}
/// @brief Private virtual destructor
RaceManager::~RaceManager() {
    if (s_instance) {
        s_instance = nullptr;
        WARN("RaceManager instance not explicitly handled!");
    }
}

/// @addr{0x80533ED8}
/// @brief Constructor
/// @details Zeroes the checkpoint ID, race completion, and checkpoint start lap completion. Sets
/// @ref m_checkpointFactor to `-1.0f` so that the first @ref calc() computes the checkpoint data,
/// and sets @ref m_lapCompletion to `0.999999f` since the player starts behind the finish line.
/// Sets @ref m_maxKcp to the last key checkpoint, so that crossing the finish line starts lap 1.
/// Finally, stores a pointer to the player's @ref KPadPlayer in @ref m_inputs.
/// @note The base game sets @ref m_maxKcp to `-1` if the course's `KMP` file has no checkpoints or
/// checkpaths. The effect this has on the race is not yet known.
RaceManager::Player::Player() {
    m_checkpointId = 0;
    m_raceCompletion = 0.0f;
    m_checkpointFactor = -1.0f;
    m_checkpointStartLapCompletion = 0.0f;
    m_lapCompletion = 0.999999f;

    auto *courseMap = CourseMap::Instance();

    if (courseMap->getCheckPointCount() > 0 && courseMap->getCheckPathCount() > 0) {
        m_maxKcp = courseMap->checkPointAccessor()->lastKcpType();
    } else {
        m_maxKcp = -1;
    }

    m_currentLap = 0;
    m_maxLap = 1;
    m_drivingWrongWay = false;
    m_inputs = &KPadDirector::Instance()->playerInput();
}

/// @brief Default virtual destructor
RaceManager::Player::~Player() = default;

/// @addr{0x80534194}
/// @brief Initializes the player's starting checkpoint and respawn ID
/// @details Finds the checkpoint containing the kart's starting position, and uses that
/// checkpoint's respawn ID.
/// @note The base game sets @ref m_jugemId to zero if the course's `KMP` file has no checkpoints
/// or checkpaths. The effect this has on the race is not yet known.
void RaceManager::Player::init() {
    auto *courseMap = CourseMap::Instance();

    if (courseMap->getCheckPointCount() != 0 && courseMap->getCheckPathCount() != 0) {
        const EGG::Vector3f &pos = Kart::KartObjectManager::Instance()->object(0)->pos();
        f32 distanceRatio;
        s16 checkpointId = courseMap->findSector(pos, 0, distanceRatio);

        m_checkpointId = std::max<s16>(0, checkpointId);
        m_jugemId = courseMap->getCheckPoint(m_checkpointId)->jugemIdx();
    } else {
        m_jugemId = 0;
    }
}

/// @addr{0x80535304}
/// @brief Every frame, updates the player's race state
/// @details Finds the player's current checkpoint and, if it changed, updates the checkpoint and
/// lap data via @ref calcCheckpoint(). Then updates the race completion and whether the player is
/// driving the wrong way. Does nothing if the course has no checkpoints, the kart is about to
/// respawn, or the kart is outside of every checkpoint.
void RaceManager::Player::calc() {
    auto *courseMap = CourseMap::Instance();
    const auto *kart = Kart::KartObjectManager::Instance()->object(0);

    if (courseMap->getCheckPointCount() == 0 || courseMap->getCheckPathCount() == 0 ||
            kart->status().onBit(Kart::eStatus::BeforeRespawn)) {
        return;
    }

    f32 distanceRatio;
    s16 checkpointId = courseMap->findSector(kart->pos(), m_checkpointId, distanceRatio);

    if (checkpointId == -1) {
        return;
    }

    System::MapdataCheckPoint *checkpoint = nullptr;

    if (m_checkpointFactor < 0.0f || m_checkpointId != checkpointId) {
        checkpoint = calcCheckpoint(checkpointId, distanceRatio);
    } else {
        checkpoint = CourseMap::Instance()->getCheckPoint(m_checkpointId);
    }

    m_raceCompletion = static_cast<f32>(m_currentLap) +
            (m_checkpointStartLapCompletion + m_checkpointFactor * distanceRatio);
    m_raceCompletion = std::min(m_raceCompletion, static_cast<f32>(m_currentLap) + 0.99999f);

    const EGG::Vector3f &bodyFront = kart->bodyForward();
    if (bodyFront.x != 0.0f && bodyFront.z != 0.0f) {
        EGG::Vector2f frontXZ = EGG::Vector2f(bodyFront.x, bodyFront.z);
        frontXZ.normalise();
        m_drivingWrongWay = checkpoint->dir().dot(frontXZ) <= -0.5f;
    }
}

/// @addr{0x8053572C}
/// @brief Gets the lap split, which is the difference between the given lap and the previous one
/// @param lap One-indexed lap
/// @return The split timer, or `Timer(65535, 0, 0)` if either lap timer is invalid
/// @details Lap 1 (or 0) returns the first lap timer.
/// @pre `lap` must be at most the number of lap timers (3)
Timer RaceManager::Player::getLapSplit(size_t lap) const {
    ASSERT(lap <= m_lapTimers.size());

    if (lap < 2) {
        return m_lapTimers[0];
    }

    const Timer &currentLap = m_lapTimers[lap - 1];
    const Timer &previousLap = m_lapTimers[lap - 2];
    if (!currentLap.valid || !previousLap.valid) {
        return Timer(std::numeric_limits<u16>::max(), 0, 0);
    }

    return currentLap - previousLap;
}

/// @addr{0x80534DF8}
/// @brief Updates the player's checkpoint and lap progress after entering a new checkpoint
/// @param checkpointId The ID of the checkpoint the player is in this frame
/// @param distanceRatio How far through the checkpoint the player is
/// @return A pointer to the new checkpoint
/// @details Computes the new lap completion, and updates @ref m_jugemId if the new checkpoint has
/// a respawn point. If the new checkpoint is a key checkpoint, either raises @ref m_maxKcp or, if
/// the player has already reached the last key checkpoint, calls @ref incrementLap() when the
/// player crosses the finish line forward. If the player crosses the finish line backward, calls
/// @ref decrementLap().
/// @note A jump in lap completion of more than 95% between frames is also treated as crossing the
/// finish line. This catches the lap completion wrapping around when the old and new checkpoints
/// aren't adjacent.
MapdataCheckPoint *RaceManager::Player::calcCheckpoint(u16 checkpointId, f32 distanceRatio) {
    auto *courseMap = CourseMap::Instance();

    u16 oldCheckpointId = m_checkpointId;
    m_checkpointId = checkpointId;

    f32 lapProportion = courseMap->checkPathAccessor()->lapProportion();
    MapdataCheckPath *checkPath =
            courseMap->checkPathAccessor()->findCheckpathForCheckpoint(checkpointId);
    m_checkpointFactor = checkPath->invCount() * lapProportion;

    m_checkpointStartLapCompletion = static_cast<f32>(checkPath->depth()) * lapProportion +
            (m_checkpointFactor * static_cast<f32>(checkpointId - checkPath->start()));

    f32 newLapCompletion = m_checkpointStartLapCompletion + distanceRatio * m_checkpointFactor;
    f32 deltaLapCompletion = m_lapCompletion - newLapCompletion;

    MapdataCheckPoint *newCheckpoint = courseMap->getCheckPoint(checkpointId);
    const MapdataCheckPoint *oldCheckpoint = courseMap->getCheckPoint(oldCheckpointId);

    s8 newJugemIdx = newCheckpoint->jugemIdx();
    if (newJugemIdx >= 0) {
        m_jugemId = newJugemIdx;
    }

    if (!newCheckpoint->isNormalCheckpoint()) {
        if (newCheckpoint->type() > m_maxKcp) {
            m_maxKcp = newCheckpoint->type();
        } else if (m_maxKcp == courseMap->checkPointAccessor()->lastKcpType()) {
            if ((newCheckpoint->isFinishLine() &&
                        AreCheckpointsSubsequent(oldCheckpoint, checkpointId)) ||
                    deltaLapCompletion > 0.95f) {
                incrementLap();
            }
        }
    }

    if ((oldCheckpoint->isFinishLine() &&
                AreCheckpointsSubsequent(newCheckpoint, oldCheckpointId)) ||
            deltaLapCompletion < -0.95f) {
        decrementLap();
    }

    m_lapCompletion = newLapCompletion;

    return newCheckpoint;
}

/// @addr{0x80534D6C}
/// @brief Decreases the player's lap by one
/// @details Called when the player crosses the finish line backward. Resets @ref m_maxKcp to the
/// last key checkpoint, so that crossing the finish line forward again increments the lap.
void RaceManager::Player::decrementLap() {
    // OPT: The game has a failsafe to set m_maxKcp to -1 if there are zero checkpoints or
    // checkpaths. However, calc() early returns if either of those are zero, so the check here is
    // redundant.
    m_maxKcp = CourseMap::Instance()->checkPointAccessor()->lastKcpType();
    --m_currentLap;
}

/// @addr{0x805349B8}
/// @brief Increases the player's lap by one
/// @details Returns early if the player hasn't passed @ref m_maxLap, meaning the lap was already
/// counted. Otherwise, records the lap time, adding how far the player crossed beyond the finish
/// line this frame. After the third lap, calls @ref endRace(). Otherwise, updates
/// @ref m_maxLap.
void RaceManager::Player::incrementLap() {
    m_maxKcp = 0;
    if (++m_currentLap <= m_maxLap) {
        return;
    }

    const auto *kart = Kart::KartObjectManager::Instance()->object(0);
    u16 addMs = CourseMap::Instance()->getCheckPointEntryOffsetMs(m_checkpointId, kart->pos(),
            kart->prevPos());

    const Timer &currentTimer = RaceManager::Instance()->timerManager().currentTimer();
    Timer timer = currentTimer + static_cast<f32>(addMs);

    // TODO: Handle this case more gracefully
    ASSERT(static_cast<size_t>(m_maxLap - 1) < m_lapTimers.size());
    m_lapTimers[m_maxLap - 1] = timer;

    if (m_maxLap >= 3) {
        endRace(timer);
    } else {
        m_maxLap = m_currentLap;
    }
}

/// @addr{0x805347F4}
/// @brief Ends the race for the player and records the finish time
/// @param finishTime The time at which the player finished the race
/// @details Saves the timer to @ref m_raceTimer and calls @ref RaceManager::endPlayerRace().
void RaceManager::Player::endRace(const Timer &finishTime) {
    m_raceTimer = finishTime;
    RaceManager::Instance()->endPlayerRace(0);
}

/// @addr{Inlined in 0x80534DF8}
/// @brief Checks if a checkpoint leads directly into another checkpoint
/// @param checkpoint The current checkpoint
/// @param nextCheckpointId The ID of the next checkpoint
/// @return `true` if @p nextCheckpointId is one of @p checkpoint's next checkpoints, `false`
/// otherwise
bool RaceManager::Player::AreCheckpointsSubsequent(const MapdataCheckPoint *checkpoint,
        u16 nextCheckpointId) {
    for (size_t i = 0; i < checkpoint->nextCount(); ++i) {
        if (nextCheckpointId == checkpoint->nextPoint(i)->id()) {
            return true;
        }
    }

    return false;
}

RaceManager *RaceManager::s_instance = nullptr;

} // namespace Kinoko::System
