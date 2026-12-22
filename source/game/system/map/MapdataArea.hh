#pragma once

#include "game/system/map/MapdataAccessorBase.hh"

#include <egg/math/Vector.hh>

namespace Kinoko::System {

class MapdataPointInfo;

/// @brief Base class that describes an area of the course
class MapdataAreaBase {
public:
    /// @brief The shape of the area
    enum class Shape : s8 {
        Box = 0,      ///< Box-shaped area
        Cylinder = 1, ///< Cylinder-shaped area
    };

    /// @brief The type of the area
    enum class Type : u8 {
        MovingRoad = 3, ///< Moving road area
    };

    /// @brief Raw data structure for an area of the course
    struct SData {
        s8 shape;               ///< Corresponds to @ref Shape
        s8 type;                ///< Corresponds to @ref Type
        u8 _02[0x03 - 0x02];    ///< Unused in Kinoko
        u8 priority;            ///< The priority of the area
        EGG::Vector3f position; ///< Position of the area
        EGG::Vector3f rotation; ///< Rotation of the area
        EGG::Vector3f scale;    ///< Scale of the area
        s16 parameters[2];      ///< Setting parameters
        // Pre Revision 2200: End of structure
        s8 railId;           ///< Rail ID associated with the area
        u8 _2d[0x30 - 0x2d]; ///< Unused in Kinoko
    };

    STATIC_ASSERT(sizeof(SData) == 0x30);

    MapdataAreaBase(const SData *data, s16 index);
    virtual ~MapdataAreaBase();

    void read(EGG::RamStream &stream);
    [[nodiscard]] bool test(const EGG::Vector3f &pos) const;

    /// @beginGetters

    [[nodiscard]] const MapdataPointInfo *getPointInfo() const;

    /// @brief Gets the type of area (e.g. @ref Type::MovingRoad)
    /// @return The type of the area
    [[nodiscard]] Type type() const {
        return m_type;
    }

    /// @brief Gets the priority of the area
    /// @return The priority of the area
    [[nodiscard]] u8 priority() const {
        return m_priority;
    }

    /// @brief Fetches the area setting at the specified index
    /// @param i The index of the setting to fetch
    /// @return The value of the specified setting
    [[nodiscard]] s16 param(size_t i) const {
        ASSERT(i < m_params.size());
        return m_params[i];
    }

    /// @brief Gets the array of area settings
    /// @return A const ref to the array of area settings, @ref m_params
    [[nodiscard]] const std::array<s16, 2> &params() const {
        return m_params;
    }

    /// @brief Gets the index of the entry in the AREA section of the KMP
    /// @return The index of the entry in the AREA section of the KMP
    [[nodiscard]] s16 index() const {
        return m_index;
    }

    /// @brief Gets the position of the area
    /// @return The position of the area, @ref m_position
    [[nodiscard]] const EGG::Vector3f &position() const {
        return m_position;
    }

    /// @brief Gets the rotation of the area
    /// @return The rotation of the area in degrees, @ref m_rotation
    [[nodiscard]] const EGG::Vector3f &rotation() const {
        return m_rotation;
    }

    /// @brief Gets the scale of the area
    /// @return The scale of the area, @ref m_scale
    [[nodiscard]] const EGG::Vector3f &scale() const {
        return m_scale;
    }

    /// @brief Gets the index of the route associated with the area
    /// @return The index of the @ref MapdataPointInfo, or -1 if there is no route, @ref m_railId
    [[nodiscard]] s8 railId() const {
        return m_railId;
    }

    /// @brief Gets the dimensions of the area
    /// @return The half-width (X), height (Y), and half-depth (Z) of the area, @ref m_dimensions
    [[nodiscard]] const EGG::Vector3f &dimensions() const {
        return m_dimensions;
    }

    /// @endGetters

protected:
    /// @brief Tests whether the provided position lies within the area
    /// @param pos The position to check
    /// @return `true` if the position lies within the area, `false` otherwise
    [[nodiscard]] virtual bool testImpl(const EGG::Vector3f &pos) const = 0;

    [[maybe_unused]] const SData *const m_rawData; ///< Pointer to the raw area data
    Type m_type;                                   ///< Type of the area
    u8 m_priority;                                 ///< Priority of the area
    EGG::Vector3f m_position;                      ///< Position of the area
    EGG::Vector3f m_rotation;                      ///< Rotation of the area in degrees
    EGG::Vector3f m_scale;                         ///< Scale of the area
    std::array<s16, 2> m_params;                   ///< Area settings parameters
    s8 m_railId; ///< Index of the @ref MapdataPointInfo associated with the area (or -1 if no rail)

    EGG::Vector3f m_right;      ///< Right direction vector of the area
    EGG::Vector3f m_up;         ///< Up direction vector of the area
    EGG::Vector3f m_forward;    ///< Forward direction vector of the area
    EGG::Vector3f m_dimensions; ///< Half-width (X), height (Y), and half-depth (Z) of the area
    f32 m_ellipseRadiusSq;      ///< Square of the x-axis dimension (used for cylinders only)
    f32 m_ellipseRatio;         ///< Ratio between the x and z-axis dimensions (used for cylinders
                                ///< only)
    f32 m_boundingRadiusSq;     ///< Squared radius of the sphere containing the entire area shape
    const s16 m_index;          ///< Index of the entry in the AREA section of the KMP
};

/// @brief Represents a box-shaped area in the map
class MapdataAreaBox final : public MapdataAreaBase {
public:
    MapdataAreaBox(const SData *data, s16 index);
    ~MapdataAreaBox() override;

private:
    [[nodiscard]] bool testImpl(const EGG::Vector3f &pos) const override;
};

/// @brief Represents a cylinder-shaped area in the map
class MapdataAreaCylinder final : public MapdataAreaBase {
public:
    MapdataAreaCylinder(const SData *data, s16 index);
    ~MapdataAreaCylinder() override;

private:
    [[nodiscard]] bool testImpl(const EGG::Vector3f &pos) const override;
};

/// @brief Provides access to entries in the `AREA` section of the course KMP
class MapdataAreaAccessor final
    : public MapdataAccessorBase<MapdataAreaBase, MapdataAreaBase::SData> {
public:
    MapdataAreaAccessor(const MapSectionHeader *header);
    ~MapdataAreaAccessor() override;

    void init(const MapdataAreaBase::SData *start, u16 count);
    void sort();

    /// @beginGetters

    /// @brief Gets the sorted entry at the specified index
    /// @param i The index of the sorted entry to retrieve
    /// @return A pointer to the sorted entry at the specified index, or `nullptr` if the
    /// index is out of bounds
    /// @pre Requires that @ref m_sortedEntries has already been initialized.
    [[nodiscard]] MapdataAreaBase *getSorted(u16 i) const {
        ASSERT(!m_sortedEntries.empty());
        return i < m_sortedEntries.size() ? m_sortedEntries[i] : nullptr;
    }

    /// @endGetters

private:
    /// @brief Array of sorted entries in the AREA (higher priority first)
    owning_span<MapdataAreaBase *> m_sortedEntries;
};

} // namespace Kinoko::System
