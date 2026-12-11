#include "CourseMap.hh"

#include "game/system/ResourceManager.hh"

namespace Kinoko::System {

/// @addr{0x805127EC}
/// @brief Loads the course KMP and parses each of its sections
/// @details Also sorts the areas by priority, and computes the spacing of the starting grid based
/// on @ref MapdataStageInfo::translationMode().
void CourseMap::init() {
    void *buffer = LoadFile("course.kmp");
    m_header = EGG::egg_new<MapdataFileAccessor>(
            reinterpret_cast<const MapdataFileAccessor::SData *>(buffer));

    constexpr u32 AREA_SIGNATURE = Signature("AREA");
    constexpr u32 CANNON_POINT_SIGNATURE = Signature("CNPT");
    constexpr u32 CHECK_PATH_SIGNATURE = Signature("CKPH");
    constexpr u32 CHECK_POINT_SIGNATURE = Signature("CKPT");
    constexpr u32 GEO_OBJ_SIGNATURE = Signature("GOBJ");
    constexpr u32 JUGEM_POINT_SIGNATURE = Signature("JGPT");
    constexpr u32 START_POINT_SIGNATURE = Signature("KTPT");
    constexpr u32 POINT_INFO_SIGNATURE = Signature("POTI");
    constexpr u32 STAGE_INFO_SIGNATURE = Signature("STGI");

    m_startPoint = parseMapdata<MapdataStartPointAccessor>(START_POINT_SIGNATURE);
    m_checkPath = parseMapdata<MapdataCheckPathAccessor>(CHECK_PATH_SIGNATURE);
    m_checkPoint = parseMapdata<MapdataCheckPointAccessor>(CHECK_POINT_SIGNATURE);
    m_geoObj = parseMapdata<MapdataGeoObjAccessor>(GEO_OBJ_SIGNATURE);
    m_pointInfo = parseMapdata<MapdataPointInfoAccessor>(POINT_INFO_SIGNATURE);
    m_area = parseMapdata<MapdataAreaAccessor>(AREA_SIGNATURE);
    m_jugemPoint = parseMapdata<MapdataJugemPointAccessor>(JUGEM_POINT_SIGNATURE);
    m_cannonPoint = parseMapdata<MapdataCannonPointAccessor>(CANNON_POINT_SIGNATURE);
    m_stageInfo = parseMapdata<MapdataStageInfoAccessor>(STAGE_INFO_SIGNATURE);

    ASSERT(m_area);
    m_area->sort();

    // OPT: Pre-emptively check whether the course have moving road AREA so we can skip the search
    // on other courses.
    m_hasMovingRoadArea = false;
    for (u16 i = 0; i < m_area->size(); ++i) {
        MapdataAreaBase::Type type = getArea(i)->type();
        if (type == MapdataAreaBase::Type::MovingRoad) {
            m_hasMovingRoadArea = true;
            break;
        }
    }

    const MapdataStageInfo *stageInfo = getStageInfo();
    constexpr u8 TRANSLATION_MODE_NARROW = 1;
    if (stageInfo && stageInfo->translationMode() == TRANSLATION_MODE_NARROW) {
        m_skewAngle = 25.0f;
        m_evenRowOffset = 250.0f;
        m_oddRowOffset = 0.0f;
    } else {
        m_skewAngle = 30.0f;
        m_evenRowOffset = 400.0f;
        m_oddRowOffset = 100.0f;
    }

    m_halfGridWidth = 800.0f;
    m_longitudinalSpacing = 1200.0f;
}

/// @addr{0x80511500}
/// @brief Finds the sector (checkpoint) that contains the given position
/// @param pos The position to check
/// @param checkpointIdx The index of the checkpoint to start the search from
/// @param distanceRatio Output parameter for the completion ratio within the sector
/// @return The ID of the sector containing the position, or `-1` if not found
s16 CourseMap::findSector(const EGG::Vector3f &pos, u16 checkpointIdx, f32 &distanceRatio) {
    clearSectorChecked();

    MapdataCheckPoint *checkpoint = getCheckPoint(checkpointIdx);
    s16 id = -1;

    MapdataCheckPoint::SectorOccupancy occupancy =
            checkpoint->checkSectorAndDistanceRatio(pos, distanceRatio);
    checkpoint->setSearched(m_sectorSearchId);

    switch (occupancy) {
    // The player is fully inside the current checkpoint, so just set to current checkpoint
    case MapdataCheckPoint::SectorOccupancy::InsideSector:
        id = checkpoint->id();
        break;

    // The player is between the sides of the quad, but NOT between this checkpoint and
    // next; player is likely in the same checkpoint group
    case MapdataCheckPoint::SectorOccupancy::BetweenSides:
        id = findSectorBetweenSides(pos, checkpoint, distanceRatio);
        break;

    // The player is not between the sides of the quad (may still be between this checkpoint
    // and next); player is likely in a different checkpoint group
    case MapdataCheckPoint::SectorOccupancy::OutsideSector:
        id = findSectorOutsideSector(pos, checkpoint, distanceRatio);
        break;

    default:
        break;
    }

    return id > -1 ? id : findSectorRegional(pos, checkpoint, distanceRatio);
}

/// @addr{0x80511110}
/// @brief Recursively searches the checkpoint graph for the sector that contains the given
/// position
/// @param pos The position to check
/// @param depth The current depth of the search, or `-1` for no depth limit
/// @param searchBackwardsFirst Whether to search previous checkpoints before next checkpoints
/// @param checkpoint The checkpoint to start the search from
/// @param distanceRatio Output parameter for the completion ratio within the sector
/// @param playerIsForwards Whether the player is known to be ahead of the starting checkpoint
/// @return The ID of the sector containing the position, or `-1` if not found
s16 CourseMap::findRecursiveSector(const EGG::Vector3f &pos, s16 depth, bool searchBackwardsFirst,
        MapdataCheckPoint *checkpoint, f32 &distanceRatio, bool playerIsForwards) const {
    constexpr s16 MAX_DEPTH = 6;

    if (depth > MAX_DEPTH) {
        return -1;
    }

    MapdataCheckPoint::SectorOccupancy completion =
            MapdataCheckPoint::SectorOccupancy::OutsideSector;

    if (!checkpoint->searched(m_sectorSearchId)) {
        completion = checkpoint->checkSectorAndDistanceRatio(pos, distanceRatio);
        checkpoint->setSearched(m_sectorSearchId);
    }

    // If player is inside current checkpoint, stop searching
    if (completion == MapdataCheckPoint::SectorOccupancy::InsideSector) {
        return checkpoint->id();
    }

    // Search type 0: Search forwards first, then backwards
    if (!searchBackwardsFirst) {
        // If "player is forwards" but completion < 0, force completion to 0 and return
        // current checkpoint (GHOST CHECKPOINT!)
        if (playerIsForwards && completion == MapdataCheckPoint::SectorOccupancy::BetweenSides &&
                distanceRatio < 0.0f) {
            distanceRatio = 0.0f;
            return checkpoint->id();
        }

        // Stop if current checkpoint is a KCP
        if (checkpoint->type() >= 0) {
            return -1;
        }

        // If player is between the sides of the quad but NOT between this checkpoint and next, AND
        // completion > 0, then "player is forwards"
        bool forward = completion == MapdataCheckPoint::SectorOccupancy::BetweenSides &&
                distanceRatio > 0.0f;

        // Search forwards, including checkpoints already searched
        s16 id = searchNextCheckpoint(pos, depth, checkpoint, distanceRatio, forward, false);

        // If that fails, search backwards, excluding checkpoints already searched
        return id == -1 ?
                searchPrevCheckpoint(pos, depth, checkpoint, distanceRatio, forward, true) :
                id;
    }

    // Search type 1: Search backwards first, then forwards

    // If "player is backwards" flag is true but completion > 1, force completion to 1 and return
    // current checkpoint (GHOST CHECKPOINT!)
    if (playerIsForwards && completion == MapdataCheckPoint::SectorOccupancy::BetweenSides &&
            distanceRatio > 1.0f) {
        distanceRatio = 1.0f;
        return checkpoint->id();
    }

    // Stop if current checkpoint is a KCP (skipped for online players, but they aren't supported)
    if (checkpoint->type() >= 0) {
        return -1;
    }

    // If player is between the sides of the quad but NOT between this checkpoint and next, AND
    // completion < 0, then set "player is backwards" flag
    bool forward =
            completion == MapdataCheckPoint::SectorOccupancy::BetweenSides && distanceRatio < 0.0f;

    // Search backwards, including checkpoints already searched
    s16 id = searchPrevCheckpoint(pos, depth, checkpoint, distanceRatio, forward, false);

    // If that fails, search forwards, excluding checkpoints already searched
    return id == -1 ? searchNextCheckpoint(pos, depth, checkpoint, distanceRatio, forward, true) :
                      id;
}

/// @addr{0x80511E7C}
/// @brief Finds how far into the frame the kart crossed the given checkpoint
/// @param i Index of the checkpoint
/// @param pos Current position of the kart
/// @param prevPos Previous position of the kart
/// @return Entry offset into the frame, in whole milliseconds
/// @details Assumes the kart entered the checkpoint from behind, not from the side.
u16 CourseMap::getCheckPointEntryOffsetMs(u16 i, const EGG::Vector3f &pos,
        const EGG::Vector3f &prevPos) const {
    EGG::Vector2f prevPosXZ = EGG::Vector2f(prevPos.x, prevPos.z);
    EGG::Vector2f posXZ = EGG::Vector2f(pos.x, pos.z);

    const MapdataCheckPoint *checkPoint = getCheckPoint(i);
    ASSERT(checkPoint);
    return checkPoint->getEntryOffsetMs(prevPosXZ, posXZ);
}

/// @brief Finds how far into the frame the kart crossed the given checkpoint
/// @param i Index of the checkpoint
/// @param pos Current position of the kart
/// @param prevPos Previous position of the kart
/// @return Entry offset into the frame, in fractional milliseconds
/// @details Assumes the kart entered the checkpoint from behind, not from the side. This function
/// is not in the base game, but it can be used to compare runs more precisely.
f32 CourseMap::getCheckPointEntryOffsetExact(u16 i, const EGG::Vector3f &pos,
        const EGG::Vector3f &prevPos) const {
    EGG::Vector2f prevPosXZ = EGG::Vector2f(prevPos.x, prevPos.z);
    EGG::Vector2f posXZ = EGG::Vector2f(pos.x, pos.z);

    const MapdataCheckPoint *checkPoint = getCheckPoint(i);
    ASSERT(checkPoint);
    return checkPoint->getEntryOffsetExact(prevPosXZ, posXZ);
}

/// @addr{0x80516808}
/// @brief Finds the area of the given type that contains the given position
/// @param i Index of the area to check first, or a negative value to skip this check
/// @param pos The position to check
/// @param type The type of area to search for
/// @return The index of the area containing the position, or `-1` if not found
s16 CourseMap::getCurrentAreaID(s16 i, const EGG::Vector3f &pos, MapdataAreaBase::Type type) const {
    // OPT: We skip the search entirely if the course has no moving road area
    if (!m_hasMovingRoadArea) {
        return -1;
    }

    // Check if we're colliding with the provided area ID
    if (i >= 0) {
        const MapdataAreaBase *area = getArea(i);
        if (area->type() == type && area->test(pos)) {
            return i;
        }
    }

    // Search all areas of the same type
    for (i = 0; i < getAreaCount(); ++i) {
        const MapdataAreaBase *area = getAreaSorted(i);
        if (area->type() == type && area->test(pos)) {
            return area->index();
        }
    }

    return -1;
}

/// @addr{0x80515CBC}
/// @brief Finds the checkpath that contains the specified checkpoint id
/// @param checkpointId The checkpoint id to search for
/// @return Pointer to the checkpath containing the checkpoint id, or `nullptr` if not found
MapdataCheckPath *CourseMap::findCheckpathForCheckpoint(u16 checkpointId) const {
    return m_checkPath->findCheckpathForCheckpoint(checkpointId);
}

/// @addr{0x80512694}
/// @brief Creates the singleton instance of the @ref CourseMap
/// @return A pointer to the newly created instance
/// @pre The singleton instance does not already exist.
CourseMap *CourseMap::CreateInstance() {
    ASSERT(!s_instance);
    s_instance = EGG::egg_new<CourseMap>();
    return s_instance;
}

/// @addr{0x8051271C}
/// @brief Destroys the singleton instance of the @ref CourseMap
/// @pre The singleton instance exists.
void CourseMap::DestroyInstance() {
    ASSERT(s_instance);
    auto *instance = s_instance;
    s_instance = nullptr;
    EGG::egg_delete(instance);
}

/// @addr{0x8051276C}
/// @brief Private constructor
CourseMap::CourseMap()
    : m_header(nullptr),
      m_startPoint(nullptr),
      m_stageInfo(nullptr),
      m_skewAngle(0.0f),
      m_halfGridWidth(0.0f),
      m_longitudinalSpacing(0.0f),
      m_evenRowOffset(0.0f),
      m_oddRowOffset(0.0f),
      m_sectorSearchId(0) {}

/// @addr{0x805127AC}
/// @brief Private destructor which destroys the accessor of each section
CourseMap::~CourseMap() {
    if (s_instance) {
        s_instance = nullptr;
        WARN("CourseMap instance not explicitly handled!");
    }

    EGG::egg_delete(m_header);
    EGG::egg_delete(m_startPoint);
    EGG::egg_delete(m_checkPath);
    EGG::egg_delete(m_checkPoint);
    EGG::egg_delete(m_pointInfo);
    EGG::egg_delete(m_geoObj);
    EGG::egg_delete(m_area);
    EGG::egg_delete(m_jugemPoint);
    EGG::egg_delete(m_cannonPoint);
    EGG::egg_delete(m_stageInfo);
}

/// @brief Searches nearby checkpoints for the sector containing the given position, when the
/// position is @ref MapdataCheckPoint::SectorOccupancy::BetweenSides of the starting checkpoint
/// @param pos The position to check
/// @param checkpoint The checkpoint to start the search from
/// @param distanceRatio Output parameter for the completion ratio within the sector
/// @return The ID of the sector containing the position, or `-1` if not found
s16 CourseMap::findSectorBetweenSides(const EGG::Vector3f &pos, MapdataCheckPoint *checkpoint,
        f32 &distanceRatio) {
    s16 id = -1;

    // Search order varies depending on whether player is closer to the next or previous checkpoint.
    if (distanceRatio > 0.5f) {
        // Step 1: Starting at current checkpoint, search forwards
        id = searchNextCheckpoint(pos, 0, checkpoint, distanceRatio, false, false);

        if (id != -1) {
            return id;
        }

        // Step 2: If step 1 fails, start at next checkpoint(s) and search backwards
        for (size_t i = 0; i < checkpoint->nextCount(); ++i) {
            MapdataCheckPoint *next = checkpoint->nextPoint(i);

            for (size_t j = 0; j < next->prevCount(); ++j) {
                MapdataCheckPoint *prev = next->prevPoint(j);

                if (prev == checkpoint) {
                    continue;
                }

                id = findRecursiveSector(pos, 1, true, prev, distanceRatio, false);
                if (id != -1) {
                    return id;
                }
            }
        }

        // Step 3: If step 2 fails, start at previous checkpoint(s) and search forwards
        for (size_t i = 0; i < checkpoint->prevCount(); ++i) {
            MapdataCheckPoint *prev = checkpoint->prevPoint(i);

            for (size_t j = 0; j < prev->nextCount(); ++j) {
                MapdataCheckPoint *next = prev->nextPoint(j);

                if (next == checkpoint) {
                    continue;
                }

                id = findRecursiveSector(pos, 1, false, next, distanceRatio, false);
                if (id != -1) {
                    return id;
                }
            }
        }

        // Step 4: If step 3 fails, start at current checkpoint and search backwards
        return searchPrevCheckpoint(pos, 0, checkpoint, distanceRatio, false, false);
    } else {
        // Step 1: Starting at current checkpoint, search backwards
        id = searchPrevCheckpoint(pos, 0, checkpoint, distanceRatio, false, false);

        if (id != -1) {
            return id;
        }

        // Step 2: If step 1 fails, start at prev checkpoint(s) and search forwards
        for (size_t i = 0; i < checkpoint->prevCount(); ++i) {
            MapdataCheckPoint *prev = checkpoint->prevPoint(i);

            for (size_t j = 0; j < prev->nextCount(); ++j) {
                MapdataCheckPoint *next = prev->nextPoint(j);

                if (next == checkpoint) {
                    continue;
                }

                id = findRecursiveSector(pos, 1, false, next, distanceRatio, false);

                if (id != -1) {
                    return id;
                }
            }
        }

        // Step 3: If step 2 fails, start at next checkpoint(s) and search backwards
        for (size_t i = 0; i < checkpoint->nextCount(); ++i) {
            MapdataCheckPoint *next = checkpoint->nextPoint(i);

            for (size_t j = 0; j < next->prevCount(); ++j) {
                MapdataCheckPoint *prev = next->prevPoint(j);

                if (prev == checkpoint) {
                    continue;
                }

                id = findRecursiveSector(pos, 1, true, prev, distanceRatio, false);

                if (id != -1) {
                    return id;
                }
            }
        }

        // Step 4: If step 3 fails, start at current checkpoint and search forwards
        return searchNextCheckpoint(pos, 0, checkpoint, distanceRatio, false, false);
    }

    return id;
}

/// @brief Searches nearby checkpoints for the sector containing the given position, when the
/// position is @ref MapdataCheckPoint::SectorOccupancy::OutsideSector of the starting checkpoint
/// @param pos The position to check
/// @param checkpoint The checkpoint to start the search from
/// @param distanceRatio Output parameter for the completion ratio within the sector
/// @return The ID of the sector containing the position, or `-1` if not found
s16 CourseMap::findSectorOutsideSector(const EGG::Vector3f &pos, MapdataCheckPoint *checkpoint,
        f32 &distanceRatio) {
    // Step 1: Starting at next checkpoint(s), search backwards
    for (size_t i = 0; i < checkpoint->nextCount(); ++i) {
        MapdataCheckPoint *next = checkpoint->nextPoint(i);

        for (size_t j = 0; j < next->prevCount(); ++j) {
            MapdataCheckPoint *prev = next->prevPoint(j);

            if (prev == checkpoint) {
                continue;
            }

            s16 id = findRecursiveSector(pos, 1, true, prev, distanceRatio, false);

            if (id != -1) {
                return id;
            }
        }
    }

    // Step 2: If step 1 fails, start at prev checkpoint(s) and search forwards
    for (size_t i = 0; i < checkpoint->prevCount(); ++i) {
        MapdataCheckPoint *prev = checkpoint->prevPoint(i);

        for (size_t j = 0; j < prev->nextCount(); ++j) {
            MapdataCheckPoint *next = prev->nextPoint(j);

            if (next == checkpoint) {
                continue;
            }

            s16 id = findRecursiveSector(pos, 1, false, next, distanceRatio, false);

            if (id != -1) {
                return id;
            }
        }
    }

    // Step 3: If step 2 fails, start at next checkpoint(s) and search forwards
    for (size_t i = 0; i < checkpoint->nextCount(); ++i) {
        s16 id = findRecursiveSector(pos, 1, false, checkpoint->nextPoint(i), distanceRatio, false);

        if (id != -1) {
            return id;
        }
    }

    // Step 4: If step 3 fails, start at prev checkpoint(s) and search backwards
    for (size_t i = 0; i < checkpoint->prevCount(); ++i) {
        s16 id = findRecursiveSector(pos, 1, true, checkpoint->prevPoint(i), distanceRatio, false);

        if (id != -1) {
            return id;
        }
    }

    return -1;
}

/// @brief Fallback search with no depth limit, used if the local search fails
/// @param pos The position to check
/// @param checkpoint The checkpoint to start the search from
/// @param distanceRatio Output parameter for the completion ratio within the sector
/// @return The ID of the sector containing the position, or `-1` if not found
s16 CourseMap::findSectorRegional(const EGG::Vector3f &pos, MapdataCheckPoint *checkpoint,
        f32 &distanceRatio) {
    s16 id = -1;

    // Step 1: Search all next checkpoints until player or key checkpoint is found
    for (size_t i = 0; i < checkpoint->nextCount(); ++i) {
        id = findRecursiveSector(pos, -1, false, checkpoint->nextPoint(i), distanceRatio, false);

        if (id != -1) {
            return id;
        }
    }

    // Step 2: Search all previous checkpoints until player or key checkpoint is found
    for (size_t i = 0; i < checkpoint->prevCount(); ++i) {
        id = findRecursiveSector(pos, -1, true, checkpoint->prevPoint(i), distanceRatio, false);

        if (id != -1) {
            return id;
        }
    }

    return id;
}

/// @addr{0x80510F58}
/// @brief Searches each of the next checkpoints for the sector containing the given position
/// @param pos The position to check
/// @param depth The current depth of the search, or `-1` for no depth limit
/// @param checkpoint The checkpoint whose next checkpoints are searched
/// @param distanceRatio Output parameter for the completion ratio within the sector
/// @param playerIsForwards Whether the player is known to be ahead of the starting checkpoint
/// @param useCache Whether to skip checkpoints that were already searched
/// @return The ID of the sector containing the position, or `-1` if not found
s16 CourseMap::searchNextCheckpoint(const EGG::Vector3f &pos, s16 depth,
        const MapdataCheckPoint *checkpoint, f32 &distanceRatio, bool playerIsForwards,
        bool useCache) const {
    s16 id = -1;
    depth = depth >= 0 ? depth + 1 : -1;

    for (size_t i = 0; i < checkpoint->nextCount(); ++i) {
        MapdataCheckPoint *next = checkpoint->nextPoint(i);

        if (!useCache || !next->searched(m_sectorSearchId)) {
            id = findRecursiveSector(pos, depth, false, next, distanceRatio, playerIsForwards);

            if (id != -1) {
                return id;
            }
        }
    }

    return id;
}

/// @addr{0x80511034}
/// @brief Searches each of the previous checkpoints for the sector containing the given position
/// @param pos The position to check
/// @param depth The current depth of the search, or `-1` for no depth limit
/// @param checkpoint The checkpoint whose previous checkpoints are searched
/// @param distanceRatio Output parameter for the completion ratio within the sector
/// @param playerIsForwards Whether the player is known to be ahead of the starting checkpoint
/// @param useCache Whether to skip checkpoints that were already searched
/// @return The ID of the sector containing the position, or `-1` if not found
s16 CourseMap::searchPrevCheckpoint(const EGG::Vector3f &pos, s16 depth,
        const MapdataCheckPoint *checkpoint, f32 &distanceRatio, bool playerIsForwards,
        bool useCache) const {
    s16 id = -1;
    depth = depth >= 0 ? depth + 1 : -1;

    for (size_t i = 0; i < checkpoint->prevCount(); ++i) {
        MapdataCheckPoint *prev = checkpoint->prevPoint(i);

        if (!useCache || !prev->searched(m_sectorSearchId)) {
            id = findRecursiveSector(pos, depth, true, prev, distanceRatio, playerIsForwards);

            if (id != -1) {
                return id;
            }
        }
    }

    return id;
}

/// @addr{0x80511E00}
/// @brief Marks all checkpoints as not yet searched, before a new sector search
/// @note OPT: Rather than clearing every checkpoint, we leverage @ref m_sectorSearchId to indicate
/// a new search is being performed. This way, we don't need to explicitly clear a "searched" flag
/// for each checkpoint.
void CourseMap::clearSectorChecked() {
    if (++m_sectorSearchId != 0) {
        return;
    }

    for (size_t i = 0; i < m_checkPoint->size(); ++i) {
        getCheckPoint(i)->clearSearched();
    }

    m_sectorSearchId = 1;
}

/// @brief Parses the section with the given signature into an accessor
/// @tparam T The type of accessor to construct
/// @param sectionName The signature of the section
/// @return The accessor for the section, or `nullptr` if the course KMP has no such section
template <MapdataDerived T>
T *CourseMap::parseMapdata(u32 sectionName) const {
    const MapSectionHeader *sectionPtr = m_header->findSection(sectionName);
    return sectionPtr ? EGG::egg_new<T>(sectionPtr) : nullptr;
}

/// @addr{0x80512C10}
/// @brief Loads a file from the course archive
/// @param filename The name of the file to load
/// @return A pointer to the file's data
void *CourseMap::LoadFile(const char *filename) {
    return ResourceManager::Instance()->getFile(filename, nullptr, ArchiveId::Course);
}

CourseMap *CourseMap::s_instance = nullptr;

} // namespace Kinoko::System
