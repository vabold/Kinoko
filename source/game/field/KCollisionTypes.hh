#pragma once

/// @file KCollisionTypes.hh
/// This file houses information about KCL types. KCL files define collision for Mario Kart Wii and
/// other games. They organize collision triangles using an octree, which allows for efficient
/// indexing. Each triangle is associated with a 16-bit flag, which determines the effect the
/// triangle has on the player colliding with it.
/// <center><table><caption id="kcl_flag_components">KCL Flag Components</caption>
/// <tr><th>15<th>14<th>13<th>12<th>11<th>10<th>9<th>8<th>7<th>6<th>5<th>4<th>3<th>2<th>1<th>0
/// <tr><td colspan="3"><center>Collision Effect</center><td colspan="2"><center>Wheel
/// Depth</center><td colspan="3"><center>BLIGHT Index</center><td
/// colspan="3"><center>Variant</center><td colspan="5"><center>@ref
/// Kinoko::Field::KColType</center>
/// </table></center>
/// - **@ref Kinoko::Field::KColType** - 0x00 to 0x1F. The main effect the triangle will have.
/// - **Variant** - 0 to 7. Determines the variant of the base type.
/// - **BLIGHT Index** - Ranges from 0 to 7. Has to do with lighting.
/// - **Wheel Depth** - 0 to 3. A higher value means player's wheel sinks further into the ground.
/// - **Collision effect** - Bitfield that makes surfaces trickable, reject road, and/or soft wall.

#include <egg/core/BitFlag.hh>
#include <egg/math/Vector.hh>

namespace Kinoko::Field {

/// @brief KCL attribute types
enum class KColType : u8 {
    Road = 0,                     ///< Default road
    SlipperyRoad = 1,             ///< Like Dry Dry Ruins
    WeakOffRoad = 2,              ///< Slight off-road slowdown
    OffRoad = 3,                  ///< Moderate off-road slowdown
    HeavyOffRoad = 4,             ///< Heavy off-road slowdown
    SlipperyRoad2 = 5,            ///< N64 Sherbet Land ice
    BoostPad = 6,                 ///< Boost panel
    BoostRamp = 7,                ///< Trickable. Variant affects boost duration
    JumpPad = 8,                  ///< Like GBA Shy Guy Beach
    ItemRoad = 9,                 ///< Road that is only solid for items
    SolidOOB = 0xa,               ///< Solid out-of-bounds trigger
    MovingWater = 0xb,            ///< Koopa Cape and DS Yoshi Falls
    Wall = 0xc,                   ///< Default wall
    InvisibleWall = 0xd,          ///< Solid wall that is (typically) invisible
    ItemWall = 0xe,               ///< Wall that is only solid for items
    Wall2 = 0xf,                  ///< Difference to @ref KColType::Wall is unknown
    FallBoundary = 0x10,          ///< Non-solid out-of-bounds trigger
    CannonTrigger = 0x11,         ///< Launches player to a destination "cannon point"
    ForceRecalculateRoute = 0x12, ///< Forces CPU pathing recalculation
    HalfpipeRamp = 0x13,          ///< Bowser's Castle half-pipe ramps
    PlayerWall = 0x14,            ///< Allows items to pass through but not players
    MovingRoad = 0x15,            ///< TF conveyor belts and CM escalators
    StickyRoad = 0x16,            ///< Player sticks if within 200 units (rBC stairs)
    Road2 = 0x17,                 ///< @ref KColType::Road but with more variants
    SoundTrigger = 0x18,          ///< Triggers for changing sound effects per-course
    WeakWall = 0x19,              ///< Pushes player away only at low speeds
    EffectTrigger = 0x1a,         ///< Activates various effects based on variant
    ItemStateModifier = 0x1b,     ///< Stops items when leaving curved TF conveyor belts
    HalfpipeInvisibleWall = 0x1c, ///< Invisible wall after a half-pipe jump, like in BC
    RotatingRoad = 0x1d,          ///< Chain Chomp Roulette
    SpecialWall = 0x1e,           ///< Various other wall types, determined by variant
    InvisibleWall2 = 0x1f,        ///< Identical to @ref KColType::InvisibleWall
};

/// @brief A bitmask representing the @ref KColType of collision surfaces
typedef EGG::TBitFlag<u32, KColType> KCLTypeMask;

/// @brief Converts the full 16-bit KCL flag for a prism into the type mask bit for its base type
/// @param attribute The full 16-bit KCL flag
/// @return The type mask with only the bit for the flag's base type set
/// @details The base type is the @ref KColType stored in the lower 5 bits of the flag.
[[nodiscard]] constexpr KCLTypeMask KCLAttributeTypeBit(u32 attribute) {
    return 1u << (attribute & 0x1F);
}

/// @brief Masks the soft wall bit within the "Collision Effect" field
constexpr u16 KCL_SOFT_WALL_MASK = 0x8000;

/// @brief Named @ref KCLTypeMask values for the groups of @ref KColType that the game checks
/// collision against
namespace KCLMask {

using enum KColType;

constexpr KCLTypeMask ANY = 0xFFFFFFFF; ///< Represents all KCL type flags being set (`0xFFFFFFFF`)

/// @brief KCL that is only treated as a collision if the object is moving towards it (`0x05070000`)
constexpr KCLTypeMask DIRECTIONAL = KCLTypeMask(FallBoundary, SoundTrigger, ForceRecalculateRoute,
        EffectTrigger, CannonTrigger);

/// @brief A tangible surface that the player or items can interact with (`0xF0F8FFFF`)
constexpr KCLTypeMask SOLID_SURFACE =
        ANY.withoutMask(DIRECTIONAL).withoutBit(WeakWall, ItemStateModifier);

/// @brief Surfaces that are drivable by players and/or items (`0x20E80FFF`)
constexpr KCLTypeMask FLOOR = KCLTypeMask(Road, SlipperyRoad, WeakOffRoad, OffRoad, HeavyOffRoad,
        SlipperyRoad2, BoostPad, BoostRamp, JumpPad, ItemRoad, SolidOOB, MovingWater, HalfpipeRamp,
        MovingRoad, StickyRoad, Road2, RotatingRoad);

/// @brief Surfaces that are drivable by players but not items (`0x20E80DFF`)
constexpr KCLTypeMask DRIVER_FLOOR = FLOOR.withoutBit(ItemRoad);

/// @brief Surfaces that act like walls for players and/or items (`0xD010F000`)
constexpr KCLTypeMask WALL = KCLTypeMask(Wall, InvisibleWall, ItemWall, Wall2, PlayerWall,
        HalfpipeInvisibleWall, SpecialWall, InvisibleWall2);

/// @brief Surfaces that act like walls for players (`0xC010B000`)
constexpr KCLTypeMask DRIVER_WALL = WALL.withoutBit(ItemWall, HalfpipeInvisibleWall);

/// @brief @ref DRIVER_WALL but without @ref KColType::InvisibleWall (`0xC0109000`)
constexpr KCLTypeMask DRIVER_WALL_NO_INVISIBLE_WALL = DRIVER_WALL.withoutBit(InvisibleWall);

/// @brief @ref DRIVER_WALL but without @ref KColType::InvisibleWall2 (`0x4010B000`)
constexpr KCLTypeMask DRIVER_WALL_NO_INVISIBLE_WALL2 = DRIVER_WALL.withoutBit(InvisibleWall2);

/// @brief Both @ref KColType::InvisibleWall and @ref KColType::InvisibleWall2 (`0x80002000`)
constexpr KCLTypeMask INVISIBLE_WALL = KCLTypeMask(InvisibleWall, InvisibleWall2);

/// @brief Represents all types of invisible walls (`0x90002000`)
constexpr KCLTypeMask ANY_INVISIBLE_WALL = INVISIBLE_WALL.withBit(HalfpipeInvisibleWall);

/// @brief All visible wall KCL types (`0x4010D000`)
constexpr KCLTypeMask VISIBLE_WALL = WALL.withoutMask(ANY_INVISIBLE_WALL);

/// @brief Surfaces that act like walls when objects collide with them (`0x4000D000`)
constexpr KCLTypeMask OBJECT_WALL = VISIBLE_WALL.withoutBit(PlayerWall);

/// @brief All surfaces that vehicles can interact with (`0xEFFFBDFF`)
constexpr KCLTypeMask VEHICLE_INTERACTABLE =
        ANY.withoutBit(ItemRoad, ItemWall, HalfpipeInvisibleWall);

/// @brief @ref VEHICLE_INTERACTABLE but without triggers or fall boundaries (`0xEAF8BDFF`)
constexpr KCLTypeMask VEHICLE_COLLIDABLE = VEHICLE_INTERACTABLE.withoutMask(DIRECTIONAL);

/// @brief Collision types that @ref Render::KartCamera checks for collision with (`0x62F8BDFF`)
constexpr KCLTypeMask CAMERA_COLLIDABLE =
        VEHICLE_COLLIDABLE.withoutBit(InvisibleWall2, ItemStateModifier);

/// @brief KCL types whose collision is not conditional on the direction of impact (`0xE0F8BDFF`)
constexpr KCLTypeMask NON_DIRECTIONAL = VEHICLE_COLLIDABLE.withoutBit(ItemStateModifier, WeakWall);

/// @brief Collision types that the kart's body can collide with (`0xEAFABDFF`)
constexpr KCLTypeMask BODY_COLLIDABLE = VEHICLE_COLLIDABLE.withBit(CannonTrigger);

/// @brief Types that a kart body hitbox flagged "walls only" can collide with (`0x4A109000`)
constexpr KCLTypeMask BODY_WALLS_ONLY_COLLIDABLE =
        KCLTypeMask(Wall, Wall2, PlayerWall, SpecialWall, WeakWall, ItemStateModifier);

/// @brief KCL types for which @ref Kart::KartReject can apply a rejection (`0xB0E82DFF`)
constexpr KCLTypeMask REJECTABLE = DRIVER_FLOOR.withMask(ANY_INVISIBLE_WALL);

/// @brief A tangible surface that objects can interact with (`0x60E8DFFF`)
constexpr KCLTypeMask OBJECT_SOLID_SURFACE = FLOOR.withBit(Wall, ItemWall, Wall2, SpecialWall);

/// @brief All KCL types that objects can collide with (`0x64EBDFFF`)
constexpr KCLTypeMask OBJECT_COLLIDABLE =
        OBJECT_SOLID_SURFACE.withBit(EffectTrigger, CannonTrigger, FallBoundary);

/// @brief Types that objects can collide with, plus @ref KColType::ItemStateModifier (`0x6CEBDFFF`)
constexpr KCLTypeMask OBJECT_COLLIDABLE_MODIFIABLE = OBJECT_COLLIDABLE.withBit(ItemStateModifier);

STATIC_ASSERT(DIRECTIONAL == 0x05070000);
STATIC_ASSERT(SOLID_SURFACE == 0xF0F8FFFF);
STATIC_ASSERT(FLOOR == 0x20E80FFF);
STATIC_ASSERT(DRIVER_FLOOR == 0x20E80DFF);
STATIC_ASSERT(WALL == 0xD010F000);
STATIC_ASSERT(DRIVER_WALL == 0xC010B000);
STATIC_ASSERT(DRIVER_WALL_NO_INVISIBLE_WALL == 0xC0109000);
STATIC_ASSERT(DRIVER_WALL_NO_INVISIBLE_WALL2 == 0x4010B000);
STATIC_ASSERT(INVISIBLE_WALL == 0x80002000);
STATIC_ASSERT(ANY_INVISIBLE_WALL == 0x90002000);
STATIC_ASSERT(VISIBLE_WALL == 0x4010D000);
STATIC_ASSERT(OBJECT_WALL == 0x4000D000);
STATIC_ASSERT(VEHICLE_INTERACTABLE == 0xEFFFBDFF);
STATIC_ASSERT(VEHICLE_COLLIDABLE == 0xEAF8BDFF);
STATIC_ASSERT(CAMERA_COLLIDABLE == 0x62F8BDFF);
STATIC_ASSERT(NON_DIRECTIONAL == 0xE0F8BDFF);
STATIC_ASSERT(BODY_COLLIDABLE == 0xEAFABDFF);
STATIC_ASSERT(BODY_WALLS_ONLY_COLLIDABLE == 0x4A109000);
STATIC_ASSERT(REJECTABLE == 0xB0E82DFF);
STATIC_ASSERT(OBJECT_SOLID_SURFACE == 0x60E8DFFF);
STATIC_ASSERT(OBJECT_COLLIDABLE == 0x64EBDFFF);
STATIC_ASSERT(OBJECT_COLLIDABLE_MODIFIABLE == 0x6CEBDFFF);

} // namespace KCLMask

/// @brief The header of the KCL file format. It is 0x3C bytes long (for Mario Kart Wii).
struct KColHeader {
    u32 pos_data_offset;        ///< 0-indexed offset to array of position vectors
    u32 nrm_data_offset;        ///< 0-indexed offset to array of normal vectors
    u32 prism_data_offset;      ///< 1-indexed offset to array of prisms
    u32 block_data_offset;      ///< Offset to collision octree blocks
    f32 prism_thickness;        ///< Depth of a triangular prism along its normal vector
    EGG::Vector3f area_min_pos; ///< Smallest possible coordinate in the model
    u32 area_x_width_mask;      ///< The x dimension of the octree's bounding box
    u32 area_y_width_mask;      ///< The y dimension of the octree's bounding box
    u32 area_z_width_mask;      ///< The z dimension of the octree's bounding box
    u32 block_width_shift;      ///< Used to initialize octree navigation
    u32 area_x_blocks_shift;    ///< Used to initialize octree navigation
    u32 area_xy_blocks_shift;   ///< Used to initialize octree navigation
    f32 sphere_radius;          ///< Clamps the sphere we check collision against
};

STATIC_ASSERT(sizeof(KColHeader) == 0x3C);

} // namespace Kinoko::Field
