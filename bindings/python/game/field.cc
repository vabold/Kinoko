// source/game/field -> kinoko.field

#include "Bindings.hh"

#include <game/field/CourseColMgr.hh>
#include <game/field/ObjectCollisionBox.hh>
#include <game/field/ObjectCollisionCylinder.hh>
#include <game/field/ObjectCollisionSphere.hh>
#include <game/field/ObjectDirector.hh>
#include <game/field/ObjectDrivableDirector.hh>
#include <game/field/Rail.hh>
#include <game/field/RailInterpolator.hh>
#include <game/field/RailManager.hh>
#include <game/field/obj/ObjectObakeManager.hh>
#include <game/field/obj/ObjectPsea.hh>

#include <game/system/CourseMap.hh>

namespace Kinoko::Bindings {

namespace {

using namespace Field;

void BindKColType(nb::module_ &field) {
    KINOKO_ENUM(field, KColType, "KCL attribute types")
            .KINOKO_VALUE(KColType, Road)
            .KINOKO_VALUE(KColType, SlipperyRoad)
            .KINOKO_VALUE(KColType, WeakOffRoad)
            .KINOKO_VALUE(KColType, OffRoad)
            .KINOKO_VALUE(KColType, HeavyOffRoad)
            .KINOKO_VALUE(KColType, SlipperyRoad2)
            .KINOKO_VALUE(KColType, BoostPad)
            .KINOKO_VALUE(KColType, BoostRamp)
            .KINOKO_VALUE(KColType, JumpPad)
            .KINOKO_VALUE(KColType, ItemRoad)
            .KINOKO_VALUE(KColType, SolidOOB)
            .KINOKO_VALUE(KColType, MovingWater)
            .KINOKO_VALUE(KColType, Wall)
            .KINOKO_VALUE(KColType, InvisibleWall)
            .KINOKO_VALUE(KColType, ItemWall)
            .KINOKO_VALUE(KColType, Wall2)
            .KINOKO_VALUE(KColType, FallBoundary)
            .KINOKO_VALUE(KColType, CannonTrigger)
            .KINOKO_VALUE(KColType, ForceRecalculateRoute)
            .KINOKO_VALUE(KColType, HalfpipeRamp)
            .KINOKO_VALUE(KColType, PlayerWall)
            .KINOKO_VALUE(KColType, MovingRoad)
            .KINOKO_VALUE(KColType, StickyRoad)
            .KINOKO_VALUE(KColType, Road2)
            .KINOKO_VALUE(KColType, SoundTrigger)
            .KINOKO_VALUE(KColType, WeakWall)
            .KINOKO_VALUE(KColType, EffectTrigger)
            .KINOKO_VALUE(KColType, ItemStateModifier)
            .KINOKO_VALUE(KColType, HalfpipeInvisibleWall)
            .KINOKO_VALUE(KColType, RotatingRoad)
            .KINOKO_VALUE(KColType, SpecialWall)
            .KINOKO_VALUE(KColType, InvisibleWall2);
}

void BindKColData(nb::module_ &field) {
    using KCollisionPrismGeometry = KColData::KCollisionPrismGeometry;

    auto PrismCount = [](const KColData &self) { return self.prismGeometry().size(); };

    auto PrismGeometry = [](const KColData &self, size_t idx) {
        CheckIdx(idx, self.prismGeometry().size());
        return &self.prismGeometry()[idx];
    };

    auto PrismAttribute = [](const KColData &self, size_t idx) {
        CheckIdx(idx, self.prismAttributes().size());
        return self.prismAttributes()[idx];
    };

    auto kcolData = KINOKO_CLASS(field, KColData, "The parsed data from a `.kcl` file");

    KINOKO_CLASS(kcolData, KCollisionPrismGeometry,
            "Represents the geometry for a particular KCL prism")
            .def_ro("vtx", &KCollisionPrismGeometry::vtx, "The first vertex of the prism")
            .def_ro("enrm1", &KCollisionPrismGeometry::enrm1, "The first edge's normal")
            .def_ro("enrm2", &KCollisionPrismGeometry::enrm2, "The second edge's normal")
            .def_ro("enrm3", &KCollisionPrismGeometry::enrm3, "The third edge's normal")
            .def_ro("fnrm", &KCollisionPrismGeometry::fnrm, "The prism's face normal")
            .def_ro("height", &KCollisionPrismGeometry::height, "The height of the prism");

    kcolData.KINOKO_PROP(KColData, "bbox", bbox, "The bounding box containing all KCL prisms")
            .def_prop_ro("prism_count", PrismCount, "The number of KCL prisms on the course")
            .def("prism_geometry", PrismGeometry, nb::arg("idx"), nb::rv_policy::reference_internal,
                    "The geometry for the KCL prism at index `idx`")
            .def("prism_attribute", PrismAttribute, nb::arg("idx"),
                    "The KCL attributes for the prism at index `idx`");
}

void BindCourseColMgr(nb::module_ &field) {
    KINOKO_CLASS(field, CourseColMgr, "Manager singleton for course KCL queries")
            .KINOKO_STATIC_REF(CourseColMgr, "data", data, "The course's parsed KCL data");
}

void BindRail(nb::module_ &field) {
    KINOKO_CLASS(field, Rail,
            "A series of points in 3D space that define a path that an object travels along")
            .KINOKO_PROP(Rail, "is_oscillating", isOscillating,
                    "If `True`, objects move back-and-forth along the rail. If `False` the rail is "
                    "a loop.")
            .KINOKO_PROP(Rail, "points", points, "A `list` of the points that define the rail path")
            .KINOKO_PROP(Rail, "path_length", getPathLength, "The total length of the rail");

    KINOKO_SUBCLASS(field, RailLine, Rail, "A rail comprised of straight lines between points");
    KINOKO_SUBCLASS(field, RailSpline, Rail,
            "A smoothed rail comprised of cubic bezier curves between points")
            .KINOKO_PROP(RailSpline, "path_percentages", getPathPercentages,
                    "A `list` of the fraction of each cubic bezier curve's arc length at its 10 "
                    "sample points, restarting at 0 for each curve. The last entry is unused.");
}

void BindRailManager(nb::module_ &field) {
    auto RailAt = [](size_t idx) {
        const auto &railMgr = Singleton<RailManager>();
        CheckIdx(idx, Singleton<System::CourseMap>().getPointInfoCount());
        return railMgr.rail(idx);
    };

    KINOKO_CLASS(field, RailManager,
            "Singleton that exposes access to the parsed rails on the course")
            .def_static("rail", RailAt, nb::arg("idx"), nb::rv_policy::reference,
                    "Gets the rail corresponding to the provided `idx`");
}

void BindRailInterpolator(nb::module_ &field) {
    KINOKO_CLASS(field, RailInterpolator,
            "Responsible for interpolating an object's progression along a rail based on its "
            "current position and speed")
            .KINOKO_PROP(RailInterpolator, "rail_length", railLength,
                    "The sum of the length of all rail edges")
            .KINOKO_REF_PROP(RailInterpolator, "cur_point", curPoint,
                    "The rail point that the interpolator is currently at or past")
            .KINOKO_REF_PROP(RailInterpolator, "next_point", nextPoint,
                    "The rail point that the interpolator is approaching")
            .KINOKO_PTR_PROP(RailInterpolator, "rail", rail,
                    "The underlying rail associated with this interpolator instance")
            .KINOKO_PROP(RailInterpolator, "point_count", pointCount,
                    "The number of points along the rail")
            .KINOKO_PROP(RailInterpolator, "speed", speed,
                    "The default speed of the rail interpolator")
            .KINOKO_PROP(RailInterpolator, "cur_pos", curPos,
                    "The current position of the interpolator")
            .KINOKO_PROP(RailInterpolator, "cur_tangent_dir", curTangentDir,
                    "The current tangent direction of the interpolator along the rail")
            .KINOKO_PROP(RailInterpolator, "curr_speed", currSpeed,
                    "The current speed of the interpolator")
            .KINOKO_PROP(RailInterpolator, "curr_segment_length", getCurrSegmentLength,
                    "The length of the current rail segment")
            .KINOKO_PROP(RailInterpolator, "segment_t", segmentT,
                    "The normalized position along the current rail edge")
            .KINOKO_PROP(RailInterpolator, "is_movement_direction_forward",
                    isMovementDirectionForward,
                    "`True` if the object is moving forward along the rail, `False` if it is "
                    "moving backward")
            .KINOKO_PROP(RailInterpolator, "cur_point_idx", curPointIdx,
                    "The index of the rail point that the interpolator is at or past")
            .KINOKO_PROP(RailInterpolator, "next_point_idx", nextPointIdx,
                    "The index of the rail point that the interpolator is approaching");

    KINOKO_SUBCLASS(field, RailLinearInterpolator, RailInterpolator,
            "Interpolates along a rail linearly");
    KINOKO_SUBCLASS(field, RailSmoothInterpolator, RailInterpolator,
            "Interpolates along a rail using cubic bezier curves");
}

void BindObjectCollision(nb::module_ &field) {
    KINOKO_CLASS(field, ObjectCollisionBase,
            "Abstract base class for collision representations of in-game objects\n\n"
            "NOTE: World-space and scaled values, such as `center`, `world_points` and `velocity`, "
            "are stale until a kart gets close to the object. The game only updates an object's "
            "collision shape when it checks collision against it.")
            .KINOKO_PROP(ObjectCollisionBase, "velocity", velocity,
                    "The current velocity of the associated object")
            .KINOKO_PROP(ObjectCollisionBase, "bounding_radius", getBoundingRadius,
                    "The radius of the sphere bounding the collision object");

    KINOKO_SUBCLASS(field, ObjectCollisionConvexHull, ObjectCollisionBase,
            "Defines the collision for a convex hull, which is the smallest convex set of points "
            "that contains a shape")
            .KINOKO_PROP(ObjectCollisionConvexHull, "world_points", worldPoints,
                    "The hull's vertices in world space")
            .KINOKO_PROP(ObjectCollisionConvexHull, "scaled_radius", scaledRadius,
                    "The scaled radius of the hull's bounding sphere");

    KINOKO_SUBCLASS(field, ObjectCollisionBox, ObjectCollisionConvexHull,
            "Defines the smallest convex hull for a box-shaped object")
            .KINOKO_PROP(ObjectCollisionBox, "dimensions", dimensions,
                    "The half-width, quarter-height, and half-depth of the box")
            .KINOKO_PROP(ObjectCollisionBox, "scale", scale,
                    "Scale transform factor applied to the box's dimensions");

    KINOKO_SUBCLASS(field, ObjectCollisionCylinder, ObjectCollisionBase,
            "Defines the collision for a cylindrical object")
            .KINOKO_PROP(ObjectCollisionCylinder, "radius", radius,
                    "The base radius of the cylinder")
            .KINOKO_PROP(ObjectCollisionCylinder, "height", height,
                    "The base half-height of the cylinder")
            .KINOKO_PROP(ObjectCollisionCylinder, "scaled_radius", scaledRadius,
                    "The current scaled radius of the cylinder")
            .KINOKO_PROP(ObjectCollisionCylinder, "scaled_height", scaledHeight,
                    "The current scaled half-height of the cylinder")
            .KINOKO_PROP(ObjectCollisionCylinder, "center", center,
                    "The center of the cylinder in world space")
            .KINOKO_PROP(ObjectCollisionCylinder, "top", top,
                    "The top point of the cylinder in world space")
            .KINOKO_PROP(ObjectCollisionCylinder, "bottom", bottom,
                    "The bottom point of the cylinder in world space");

    KINOKO_SUBCLASS(field, ObjectCollisionSphere, ObjectCollisionBase,
            "Defines the collision for a spherical object")
            .KINOKO_PROP(ObjectCollisionSphere, "radius", radius, "The base radius of the sphere")
            .KINOKO_PROP(ObjectCollisionSphere, "scaled_radius", scaledRadius,
                    "The current scaled radius of the sphere")
            .KINOKO_PROP(ObjectCollisionSphere, "center", center,
                    "The position of the sphere in world space");
}

void BindObjectDirector(nb::module_ &field) {
    static constexpr auto RisingWaterDirector = []() -> const ObjectDirector & {
        const auto &objDir = Singleton<ObjectDirector>();
        if (!objDir.psea()) {
            throw std::runtime_error("This course has no rising water object");
        }

        return objDir;
    };

    auto Objects = []() {
        const auto &objects = Singleton<ObjectDirector>().objects();
        return std::span(objects.begin(), objects.end());
    };

    auto RisingWaterKillPlaneHeight = []() {
        return RisingWaterDirector().risingWaterKillPlaneHeight();
    };

    auto DistAboveRisingWater = [](f32 posY) {
        return RisingWaterDirector().distAboveRisingWater(posY);
    };

    KINOKO_CLASS(field, ObjectDirector,
            "Singleton class that manages collidable objects and their interactions")
            .def_static("objects", Objects, nb::rv_policy::reference,
                    "All objects registered to the director")
            .KINOKO_STATIC_REF(ObjectDirector, "managed_objects", managedObjects,
                    "All objects that are meant to be accessed by other objects")
            .KINOKO_STATIC_REF(ObjectDirector, "psea", psea,
                    "The rising water object on GCN Peach Beach")
            .def_static("rising_water_kill_plane_height", RisingWaterKillPlaneHeight,
                    "Returns the height of the kill plane for the rising water object")
            .def_static("dist_above_rising_water", DistAboveRisingWater, nb::arg("pos_y"),
                    "Calculates the difference in height between `pos_y` and the rising water "
                    "object. This is positive if `pos_y` is above the water and negative if below.")
            .def_static("wanwan_max_pitch", &ObjectDirector::WanwanMaxPitch,
                    "The maximum pitch angle of the MC and rMC Chain Chomp based on the current "
                    "course");
}

void BindObjectDrivableDirector(nb::module_ &field) {
    auto Objects = []() {
        const auto &objects = Singleton<ObjectDrivableDirector>().objects();
        return std::span(objects.begin(), objects.end());
    };

    KINOKO_CLASS(field, ObjectDrivableDirector,
            "Singleton that manages all drivable objects and their collision interactions")
            .def_static("objects", Objects, nb::rv_policy::reference,
                    "All drivable objects registered to the director, such as `ObjectKCL` objects")
            .KINOKO_STATIC_REF(ObjectDrivableDirector, "obake_manager", obakeManager,
                    "The SNES Ghost Valley 2 block manager object")
            .KINOKO_STATIC(ObjectDrivableDirector, "has_calc_objects", hasCalcObjects,
                    "Checks whether any drivable objects require per-frame calculation");
}

} // namespace

void BindField(nb::module_ &field) {
    BindKColType(field);
    BindKColData(field);
    BindCourseColMgr(field);
    BindRail(field);
    BindRailManager(field);
    BindRailInterpolator(field);
    BindObjectCollision(field);
    BindObjectDirector(field);
    BindObjectDrivableDirector(field);
}

} // namespace Kinoko::Bindings
