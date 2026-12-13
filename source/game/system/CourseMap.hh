#pragma once

#include "game/system/map/MapdataAccessorBase.hh"
#include "game/system/map/MapdataArea.hh"
#include "game/system/map/MapdataCannonPoint.hh"
#include "game/system/map/MapdataCheckPath.hh"
#include "game/system/map/MapdataCheckPoint.hh"
#include "game/system/map/MapdataFileAccessor.hh"
#include "game/system/map/MapdataGeoObj.hh"
#include "game/system/map/MapdataJugemPoint.hh"
#include "game/system/map/MapdataPointInfo.hh"
#include "game/system/map/MapdataStageInfo.hh"
#include "game/system/map/MapdataStartPoint.hh"

#include <egg/math/Vector.hh>

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

/// @brief High-level handling for generic system operations, such as input reading, race
/// configuration, and resource management.
namespace System {

/// @brief Concept which enforces that a type is derived from @ref
/// Kinoko::System::MapdataAccessorBase
/// @tparam T The type to check
template <typename T>
concept MapdataDerived = is_derived_from_template_v<MapdataAccessorBase, T>;

/// @addr{0x809BD6E8}
/// @brief Top-level interface for accessing data from `course.kmp`
/// @details Parses each section of the course KMP into its accessor, and provides access to the
/// entries of each section, such as checkpoints, starting points, and areas. Also computes the
/// spacing of the starting grid.
class CourseMap : EGG::Disposer {
    /// @brief Grants access to the singleton so a @ref Host::Context can restore the instance's
    /// state on context switch
    friend class Host::Context;

public:
    void init();

    [[nodiscard]] s16 findSector(const EGG::Vector3f &pos, u16 checkpointIdx, f32 &distanceRatio);
    [[nodiscard]] u16 getCheckPointEntryOffsetMs(u16 i, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos) const;
    [[nodiscard]] f32 getCheckPointEntryOffsetExact(u16 i, const EGG::Vector3f &pos,
            const EGG::Vector3f &prevPos) const;
    [[nodiscard]] s16 getCurrentAreaID(s16 i, const EGG::Vector3f &pos,
            MapdataAreaBase::Type type) const;
    [[nodiscard]] MapdataCheckPath *findCheckpathForCheckpoint(u16 checkpointId) const;

    /// @brief Identifies whether the entries in the `KTPT` section contain a player index
    /// @return `true` if the KMP version is @ref REVISION_PLAYER_IDX or later, `false` otherwise
    [[nodiscard]] bool hasPlayerIdx() const {
        return version() >= REVISION_PLAYER_IDX;
    }

    /// @brief Identifies whether the entries in the `AREA` section contain a rail index
    /// @return `true` if the KMP version is @ref REVISION_RAIL_IDX or later, `false` otherwise
    [[nodiscard]] bool hasRailIdx() const {
        return version() >= REVISION_RAIL_IDX;
    }

    /// @beginGetters

    /// @addr{0x80518AE0}
    /// @brief Gets the cannon point at the given index
    /// @param i Index of the cannon point
    /// @return The cannon point at the given index, or `nullptr` if out of bounds
    [[nodiscard]] const MapdataCannonPoint *getCannonPoint(u16 i) const {
        return i < getCannonPointCount() ? m_cannonPoint->get(i) : nullptr;
    }

    /// @addr{0x80515C70}
    /// @brief Gets the check path at the given index
    /// @param i Index of the check path
    /// @return The check path at the given index, or `nullptr` if out of bounds
    [[nodiscard]] const MapdataCheckPath *getCheckPath(u16 i) const {
        return i < getCheckPathCount() ? m_checkPath->get(i) : nullptr;
    }

    /// @addr{0x80515C24}
    /// @brief Gets the checkpoint at the given index
    /// @param i Index of the checkpoint
    /// @return The checkpoint at the given index, or `nullptr` if out of bounds
    [[nodiscard]] MapdataCheckPoint *getCheckPoint(u16 i) {
        return i < getCheckPointCount() ? m_checkPoint->get(i) : nullptr;
    }

    /// @addr{0x80515C24}
    /// @brief Gets the checkpoint at the given index
    /// @param i Index of the checkpoint
    /// @return The checkpoint at the given index, or `nullptr` if out of bounds
    [[nodiscard]] const MapdataCheckPoint *getCheckPoint(u16 i) const {
        return i < getCheckPointCount() ? m_checkPoint->get(i) : nullptr;
    }

    /// @addr{0x80514148}
    /// @brief Gets the geo object at the given index
    /// @param i Index of the geo object
    /// @return The geo object at the given index, or `nullptr` if out of bounds
    [[nodiscard]] const MapdataGeoObj *getGeoObj(u16 i) const {
        return i < getGeoObjCount() ? m_geoObj->get(i) : nullptr;
    }

    /// @addr{0x80516768}
    /// @brief Gets the area at the given index
    /// @param i Index of the area, in KMP order
    /// @return The area at the given index, or `nullptr` if out of bounds
    [[nodiscard]] const MapdataAreaBase *getArea(u16 i) const {
        return i < getAreaCount() ? m_area->get(i) : nullptr;
    }

    /// @addr{0x805167B4}
    /// @brief Gets the area at the given index, with areas sorted by priority
    /// @param i Index of the area, in priority order
    /// @return The area at the given index, or `nullptr` if out of bounds
    [[nodiscard]] const MapdataAreaBase *getAreaSorted(u16 i) const {
        return i < getAreaCount() ? m_area->getSorted(i) : nullptr;
    }

    /// @addr{0x80515E04}
    /// @brief Gets the route at the given index
    /// @param i Index of the route
    /// @return The route at the given index, or `nullptr` if out of bounds
    [[nodiscard]] const MapdataPointInfo *getPointInfo(u16 i) const {
        return i < getPointInfoCount() ? m_pointInfo->get(i) : nullptr;
    }

    /// @addr{0x80518920}
    /// @brief Gets the respawn point at the given index
    /// @param i Index of the respawn point
    /// @return The respawn point at the given index, or `nullptr` if out of bounds
    [[nodiscard]] const MapdataJugemPoint *getJugemPoint(u16 i) const {
        return i < getJugemPointCount() ? m_jugemPoint->get(i) : nullptr;
    }

    /// @addr{0x80518B78}
    /// @brief Gets the stage information
    /// @return The first (and only) stage information entry, or `nullptr` if there is none
    [[nodiscard]] const MapdataStageInfo *getStageInfo() const {
        return getStageInfoCount() != 0 ? m_stageInfo->get(0) : nullptr;
    }

    /// @addr{0x80514B30}
    /// @brief Gets the starting point at the given index
    /// @param i Index of the starting point
    /// @return The starting point at the given index, or `nullptr` if out of bounds
    [[nodiscard]] const MapdataStartPoint *getStartPoint(u16 i) const {
        return i < getStartPointCount() ? m_startPoint->get(i) : nullptr;
    }

    /// @brief Gets the number of cannon points
    /// @return The number of cannon points, or `0` if the section is absent
    [[nodiscard]] u16 getCannonPointCount() const {
        return m_cannonPoint ? m_cannonPoint->size() : 0;
    }

    /// @brief Gets the number of check paths
    /// @return The number of check paths, or `0` if the section is absent
    [[nodiscard]] u16 getCheckPathCount() const {
        return m_checkPath ? m_checkPath->size() : 0;
    }

    /// @brief Gets the number of checkpoints
    /// @return The number of checkpoints, or `0` if the section is absent
    [[nodiscard]] u16 getCheckPointCount() const {
        return m_checkPoint ? m_checkPoint->size() : 0;
    }

    /// @brief Gets the number of geo objects
    /// @return The number of geo objects, or `0` if the section is absent
    [[nodiscard]] u16 getGeoObjCount() const {
        return m_geoObj ? m_geoObj->size() : 0;
    }

    /// @addr{0x80512CB4}
    /// @brief Gets the number of areas
    /// @return The number of areas, or `0` if the section is absent
    [[nodiscard]] u16 getAreaCount() const {
        return m_area ? m_area->size() : 0;
    }

    /// @brief Gets the number of routes
    /// @return The number of routes, or `0` if the section is absent
    [[nodiscard]] u16 getPointInfoCount() const {
        return m_pointInfo ? m_pointInfo->size() : 0;
    }

    /// @brief Gets the number of respawn points
    /// @return The number of respawn points, or `0` if the section is absent
    [[nodiscard]] u16 getJugemPointCount() const {
        return m_jugemPoint ? m_jugemPoint->size() : 0;
    }

    /// @brief Gets the number of stage information entries
    /// @return The number of stage information entries, or `0` if the section is absent
    [[nodiscard]] u16 getStageInfoCount() const {
        return m_stageInfo ? m_stageInfo->size() : 0;
    }

    /// @brief Gets the number of starting points
    /// @return The number of starting points, or `0` if the section is absent
    [[nodiscard]] u16 getStartPointCount() const {
        return m_startPoint ? m_startPoint->size() : 0;
    }

    /// @brief Gets the revision of the KMP file format
    /// @return The KMP revision, from @ref m_header
    [[nodiscard]] u32 version() const {
        return m_header->version();
    }

    /// @brief Gets the check path accessor
    /// @return The check path accessor, @ref m_checkPath
    [[nodiscard]] MapdataCheckPathAccessor *checkPathAccessor() const {
        return m_checkPath;
    }

    /// @brief Gets the checkpoint accessor
    /// @return The checkpoint accessor, @ref m_checkPoint
    [[nodiscard]] MapdataCheckPointAccessor *checkPointAccessor() const {
        return m_checkPoint;
    }

    /// @brief Gets the skew angle of the starting grid
    /// @return The skew angle in degrees, @ref m_skewAngle
    [[nodiscard]] f32 skewAngle() const {
        return m_skewAngle;
    }

    /// @brief Gets the half-width of the starting grid
    /// @return The half-width of the starting grid, @ref m_halfGridWidth
    [[nodiscard]] f32 halfGridWidth() const {
        return m_halfGridWidth;
    }

    /// @brief Gets the longitudinal spacing of the starting grid
    /// @return The longitudinal spacing, @ref m_longitudinalSpacing
    [[nodiscard]] f32 longitudinalSpacing() const {
        return m_longitudinalSpacing;
    }

    /// @brief Gets the offset for even grid rows
    /// @return The offset for even grid rows, @ref m_evenRowOffset
    [[nodiscard]] f32 evenRowOffset() const {
        return m_evenRowOffset;
    }

    /// @brief Gets the offset for odd grid rows
    /// @return The offset for odd grid rows, @ref m_oddRowOffset
    [[nodiscard]] f32 oddRowOffset() const {
        return m_oddRowOffset;
    }

    /// @endGetters

    /// @beginSingletonFuncs

    static CourseMap *CreateInstance();
    static void DestroyInstance();

    /// @brief Gets the singleton instance of the @ref CourseMap
    /// @return A pointer to the singleton instance of the @ref CourseMap
    [[nodiscard]] static CourseMap *Instance() {
        return s_instance;
    }

    /// @endSingletonFuncs

private:
    EGG_NEW_DELETE_FRIEND

    CourseMap();
    ~CourseMap() override;

    template <MapdataDerived T>
    [[nodiscard]] T *parseMapdata(u32 sectionName) const;

    [[nodiscard]] s16 findRecursiveSector(const EGG::Vector3f &pos, s16 depth,
            bool searchBackwardsFirst, MapdataCheckPoint *checkpoint, f32 &distanceRatio,
            bool playerIsForwards) const;
    [[nodiscard]] s16 findSectorBetweenSides(const EGG::Vector3f &pos,
            MapdataCheckPoint *checkpoint, f32 &distanceRatio) const;
    [[nodiscard]] s16 findSectorOutsideSector(const EGG::Vector3f &pos,
            MapdataCheckPoint *checkpoint, f32 &distanceRatio) const;
    [[nodiscard]] s16 findSectorRegional(const EGG::Vector3f &pos, MapdataCheckPoint *checkpoint,
            f32 &distanceRatio) const;
    [[nodiscard]] s16 searchNextCheckpoint(const EGG::Vector3f &pos, s16 depth,
            const MapdataCheckPoint *checkpoint, f32 &distanceRatio, bool playerIsForwards,
            bool useCache) const;
    [[nodiscard]] s16 searchPrevCheckpoint(const EGG::Vector3f &pos, s16 depth,
            const MapdataCheckPoint *checkpoint, f32 &distanceRatio, bool playerIsForwards,
            bool useCache) const;
    void clearSectorChecked();

    MapdataFileAccessor *m_header;             ///< Accessor for the header of the course KMP
    MapdataStartPointAccessor *m_startPoint;   ///< Accessor for the `KTPT` section
    MapdataCheckPathAccessor *m_checkPath;     ///< Accessor for the `CKPH` section
    MapdataCheckPointAccessor *m_checkPoint;   ///< Accessor for the `CKPT` section
    MapdataPointInfoAccessor *m_pointInfo;     ///< Accessor for the `POTI` section
    MapdataGeoObjAccessor *m_geoObj;           ///< Accessor for the `GOBJ` section
    MapdataAreaAccessor *m_area;               ///< Accessor for the `AREA` section
    MapdataJugemPointAccessor *m_jugemPoint;   ///< Accessor for the `JGPT` section
    MapdataCannonPointAccessor *m_cannonPoint; ///< Accessor for the `CNPT` section
    MapdataStageInfoAccessor *m_stageInfo;     ///< Accessor for the `STGI` section

    f32 m_skewAngle;           ///< Per-row skew angle
    f32 m_halfGridWidth;       ///< Half the width of the starting grid
    f32 m_longitudinalSpacing; ///< Front-to-back distance between consecutive starting rows
    f32 m_evenRowOffset;       ///< Extra front-to-back distance added before each even-numbered row
    f32 m_oddRowOffset;        ///< Extra front-to-back distance added before each odd-numbered row

    /// @brief Identifies the current sector search for @ref MapdataCheckPoint::searched()
    /// @details OPT: Rather than clearing the "searched" flag for every checkpoint whenever we call
    /// @ref findSector(), we can instead store an ID that represents the last time the sector was
    /// searched.
    u32 m_sectorSearchId;

    /// @brief Whether the loaded course has a moving road AREA
    /// @details OPT: Lets @ref getCurrentAreaID() skip searching for AREA types that are not
    /// present in the course.
    bool m_hasMovingRoadArea;

    [[nodiscard]] static void *LoadFile(const char *filename);

    /// @brief Converts a four-character section name into its `u32` signature
    /// @param s The four-character section name, e.g. `"AREA"`
    /// @return The big-endian `u32` signature of the section
    [[nodiscard]] static consteval u32 Signature(const char (&s)[5]) {
        return (static_cast<u32>(s[0]) << 24) | (static_cast<u32>(s[1]) << 16) |
                (static_cast<u32>(s[2]) << 8) | static_cast<u32>(s[3]);
    }

    /// @addr{0x809BD6E8}
    /// @brief The pointer to the singleton instance of the class
    static CourseMap *s_instance;

    /// @brief First KMP revision in which `KTPT` entries contain a player index
    /// @details All vanilla course KMP files have revision 2520, but older revisions are still
    /// supported.
    static constexpr u32 REVISION_PLAYER_IDX = 1831;

    /// @brief First KMP revision in which `AREA` entries contain a rail index
    /// @details All vanilla course KMP files have revision 2520, but older revisions are still
    /// supported.
    static constexpr u32 REVISION_RAIL_IDX = 2200;
};

} // namespace System

} // namespace Kinoko
