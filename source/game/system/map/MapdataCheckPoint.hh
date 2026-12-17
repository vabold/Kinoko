#pragma once

#include "game/system/map/MapdataAccessorBase.hh"

#include <egg/math/Vector.hh>

namespace Kinoko::System {

class MapdataCheckPointAccessor;

/// @brief Describes a checkpoint in a course
class MapdataCheckPoint {
public:
    /// @brief Raw data structure representing a checkpoint in the course
    struct SData {
        EGG::Vector2f left;  ///< Position of the left boundary of the checkpoint
        EGG::Vector2f right; ///< Position of the right boundary of the checkpoint
        s8 jugemIdx;         ///< The respawn point associated with this checkpoint
        s8 checkArea;        ///< The type of checkpoint (see @ref Type)
        u8 prevId;           ///< ID of the previous checkpoint
        u8 nextId;           ///< ID of the next checkpoint
    };

    STATIC_ASSERT(sizeof(SData) == 0x14);

    /// @brief Describes the player's position relative to the checkpoint area
    enum class SectorOccupancy {
        InsideSector,  ///< Player is inside the given checkpoint group
        OutsideSector, ///< Player is outside the given checkpoint group
        BetweenSides,  ///< Player is between sides of the checkpoint group but not
                       ///< between this checkpoint and next
    };

    /// @brief Describes the type of checkpoint
    /// @details Any positive value denotes a key checkpoint (1-127), used to ensure racers travel
    /// around the entire course before proceeding to the next lap. The value represents the index,
    /// meaning racers must pass key checkpoint 1, then 2, then 3, etc.
    enum class Type {
        NormalCheckpoint = -1, ///< Used to calculate respawns
        FinishLine = 0,        ///< Triggers a lap change
    };

    MapdataCheckPoint(const SData *data);

    void read(EGG::RamStream &stream);
    void initCheckpointLinks(MapdataCheckPointAccessor &accessor, int id);

    [[nodiscard]] SectorOccupancy checkSectorAndDistanceRatio(const EGG::Vector3f &pos,
            f32 &distanceRatio) const;
    [[nodiscard]] u16 getEntryOffsetMs(const EGG::Vector2f &prevPos,
            const EGG::Vector2f &pos) const;
    [[nodiscard]] f32 getEntryOffsetExact(const EGG::Vector2f &prevPos,
            const EGG::Vector2f &pos) const;

    /// @brief Checks whether this checkpoint is a normal checkpoint
    /// @return `true` if this checkpoint is a @ref Type::NormalCheckpoint, `false` otherwise
    [[nodiscard]] bool isNormalCheckpoint() const {
        return static_cast<Type>(m_type) == Type::NormalCheckpoint;
    }

    /// @brief Checks whether this checkpoint is the finish line
    /// @return `true` if this checkpoint is a @ref Type::FinishLine, `false` otherwise
    [[nodiscard]] bool isFinishLine() const {
        return static_cast<Type>(m_type) == Type::FinishLine;
    }

    /// @beginSetters

    /// @brief Marks this checkpoint as searched in the current sector search
    /// @param epoch The current @ref CourseMap::m_sectorSearchId
    void setSearched(u32 epoch) {
        m_lastSearchedId = epoch;
    }

    /// @brief Clears the searched status of this checkpoint
    /// @details Resets @ref m_lastSearchedId so that it does not match any search ID.
    void clearSearched() {
        m_lastSearchedId = 0;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Checks whether this checkpoint has been searched in the current sector search
    /// @param epoch The current @ref CourseMap::m_sectorSearchId
    /// @return `true` if this checkpoint has been searched, `false` otherwise
    [[nodiscard]] bool searched(u32 epoch) const {
        return m_lastSearchedId == epoch;
    }

    /// @brief Gets the index of the respawn point associated with this checkpoint
    /// @return The index of the respawn point associated with this checkpoint, @ref m_jugemIdx
    [[nodiscard]] s8 jugemIdx() const {
        return m_jugemIdx;
    }

    /// @brief Gets the type of this checkpoint
    /// @return The type of this checkpoint, @ref m_type (see @ref Type)
    [[nodiscard]] s8 type() const {
        return m_type;
    }

    /// @brief Gets the number of next checkpoints linked to this checkpoint
    /// @return The number of next checkpoints linked to this checkpoint, @ref m_nextCount
    [[nodiscard]] u16 nextCount() const {
        return m_nextCount;
    }

    /// @brief Gets the number of previous checkpoints linked to this checkpoint
    /// @return The number of previous checkpoints linked to this checkpoint, @ref m_prevCount
    [[nodiscard]] u16 prevCount() const {
        return m_prevCount;
    }

    /// @brief Gets the unit vector perpendicular to the checkpoint line
    /// @return The unit vector perpendicular to the checkpoint line, @ref m_dir
    [[nodiscard]] const EGG::Vector2f &dir() const {
        return m_dir;
    }

    /// @brief Gets the ID of this checkpoint
    /// @return The ID of this checkpoint, @ref m_id
    [[nodiscard]] u16 id() const {
        return m_id;
    }

    /// @brief Gets the left boundary of the checkpoint
    /// @return The left boundary of the checkpoint in XZ coordinates, @ref m_left
    [[nodiscard]] const EGG::Vector2f &left() const {
        return m_left;
    }

    /// @brief Gets the right boundary of the checkpoint
    /// @return The right boundary of the checkpoint in XZ coordinates, @ref m_right
    [[nodiscard]] const EGG::Vector2f &right() const {
        return m_right;
    }

    /// @brief Gets the midpoint of the checkpoint
    /// @return The midpoint of the checkpoint in XZ coordinates, @ref m_midpoint
    [[nodiscard]] const EGG::Vector2f &midpoint() const {
        return m_midpoint;
    }

    /// @brief Gets the ID of the previous checkpoint
    /// @return The ID of the previous checkpoint, or `0xFF` if first in its path, @ref m_prevId
    [[nodiscard]] u8 prevId() const {
        return m_prevId;
    }

    /// @brief Gets the ID of the next checkpoint
    /// @return The ID of the next checkpoint, or `0xFF` if last in its path, @ref m_nextId
    [[nodiscard]] u8 nextId() const {
        return m_nextId;
    }

    /// @brief Gets the previous checkpoint at the given index
    /// @param i The index of the previous checkpoint
    /// @return A pointer to the previous checkpoint
    /// @pre `i` is less than @ref MAX_NEIGHBORS.
    [[nodiscard]] MapdataCheckPoint *prevPoint(size_t i) const {
        ASSERT(i < m_prevPoints.size());
        return m_prevPoints[i];
    }

    /// @brief Gets the next checkpoint at the given index
    /// @param i The index of the next checkpoint
    /// @return A pointer to the next checkpoint
    /// @pre `i` is less than @ref MAX_NEIGHBORS.
    [[nodiscard]] MapdataCheckPoint *nextPoint(size_t i) const {
        ASSERT(i < m_nextPoints.size());
        return m_nextPoints[i].checkpoint;
    }

    /// @endGetters

private:
    /// @brief Bundles the next checkpoint pointer with data describing the quadrilateral formed
    /// between _this_ checkpoint and that next checkpoint
    struct LinkedCheckpoint {
        MapdataCheckPoint *checkpoint; ///< Pointer to the next checkpoint
        EGG::Vector2f p0diff; ///< Vector from this checkpoint's left boundary to the next's
        EGG::Vector2f p1diff; ///< Vector from this checkpoint's right boundary to the next's
        f32 distance;         ///< Distance between the midpoints of this checkpoint and the next
    };

    [[nodiscard]] SectorOccupancy checkSectorAndDistanceRatio(const LinkedCheckpoint &next,
            const EGG::Vector2f &p0, const EGG::Vector2f &p1, f32 &distanceRatio) const;
    [[nodiscard]] bool checkDistanceRatio(const LinkedCheckpoint &next, const EGG::Vector2f &p0,
            const EGG::Vector2f &p1, f32 &distanceRatio) const;

    [[nodiscard]] static bool CheckSector(const LinkedCheckpoint &next, const EGG::Vector2f &p0,
            const EGG::Vector2f &p1);

    /// @brief The maximum number of previous or next checkpoints linked to a checkpoint
    static constexpr size_t MAX_NEIGHBORS = 6;

    [[maybe_unused]] const SData *const m_rawData; ///< Pointer to the raw checkpoint data
    EGG::Vector2f m_left;     ///< The left boundary of the checkpoint in XZ coordinates
    EGG::Vector2f m_right;    ///< The right boundary of the checkpoint in XZ coordinates
    s8 m_jugemIdx;            ///< Index of the respawn point associated with this checkpoint
    s8 m_type;                ///< The type of checkpoint (see @ref Type)
    u8 m_prevId;              ///< ID of the previous checkpoint, or `0xFF` if first in its path
    u8 m_nextId;              ///< ID of the next checkpoint, or `0xFF` if last in its path
    u16 m_nextCount;          ///< Number of valid entries in @ref m_nextPoints
    u16 m_prevCount;          ///< Number of valid entries in @ref m_prevPoints
    EGG::Vector2f m_midpoint; ///< The midpoint of the checkpoint in XZ coordinates
    EGG::Vector2f m_dir;      ///< Unit vector perpendicular to the checkpoint line, in XZ
    u16 m_id;                 ///< ID of the checkpoint

    /// @brief The @ref CourseMap::m_sectorSearchId in which this checkpoint was last searched
    /// @details OPT: The base game stores a boolean that is cleared on every checkpoint before each
    /// search in @ref CourseMap::findSector(). By referencing @ref m_lastSearchedId instead, we can
    /// determine if the checkpoint has been found in the current search without having to clear it
    /// explicitly.
    u32 m_lastSearchedId;

    /// @brief Previous checkpoints (only the first @ref m_prevCount are valid)
    std::array<MapdataCheckPoint *, MAX_NEIGHBORS> m_prevPoints;

    /// @brief Next checkpoints and their quadrilaterals (only the first @ref m_nextCount are valid)
    std::array<LinkedCheckpoint, MAX_NEIGHBORS> m_nextPoints;
};

/// @brief Provides access to entries in the `CKPT` section of the course KMP
class MapdataCheckPointAccessor
    : public MapdataAccessorBase<MapdataCheckPoint, MapdataCheckPoint::SData> {
public:
    MapdataCheckPointAccessor(const MapSectionHeader *header);
    ~MapdataCheckPointAccessor() override;

    /// @beginGetters

    /// @brief Gets the highest checkpoint type in the course
    /// @return The highest checkpoint type in the course (i.e. the last key checkpoint index)
    [[nodiscard]] s8 lastKcpType() const {
        return m_lastKcpType;
    }

    /// @brief Gets the ID of the finish line checkpoint
    /// @return The ID of the finish line checkpoint, or `0xFFFF` if there is none, @ref
    /// m_finishLineCheckpointId
    [[nodiscard]] u16 finishLineCheckpointId() const {
        return m_finishLineCheckpointId;
    }

    /// @endGetters

private:
    void init();

    s8 m_lastKcpType;             ///< The highest checkpoint type in the course
    u16 m_finishLineCheckpointId; ///< The ID of the finish line checkpoint
};

} // namespace Kinoko::System
