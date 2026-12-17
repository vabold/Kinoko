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
    nb::enum_<KColType>(field, "KColType")
            .value("Road", KColType::Road)
            .value("SlipperyRoad", KColType::SlipperyRoad)
            .value("WeakOffRoad", KColType::WeakOffRoad)
            .value("OffRoad", KColType::OffRoad)
            .value("HeavyOffRoad", KColType::HeavyOffRoad)
            .value("SlipperyRoad2", KColType::SlipperyRoad2)
            .value("BoostPad", KColType::BoostPad)
            .value("BoostRamp", KColType::BoostRamp)
            .value("JumpPad", KColType::JumpPad)
            .value("ItemRoad", KColType::ItemRoad)
            .value("SolidOOB", KColType::SolidOOB)
            .value("MovingWater", KColType::MovingWater)
            .value("Wall", KColType::Wall)
            .value("InvisibleWall", KColType::InvisibleWall)
            .value("ItemWall", KColType::ItemWall)
            .value("Wall2", KColType::Wall2)
            .value("FallBoundary", KColType::FallBoundary)
            .value("CannonTrigger", KColType::CannonTrigger)
            .value("ForceRecalculateRoute", KColType::ForceRecalculateRoute)
            .value("HalfpipeRamp", KColType::HalfpipeRamp)
            .value("PlayerWall", KColType::PlayerWall)
            .value("MovingRoad", KColType::MovingRoad)
            .value("StickyRoad", KColType::StickyRoad)
            .value("Road2", KColType::Road2)
            .value("SoundTrigger", KColType::SoundTrigger)
            .value("WeakWall", KColType::WeakWall)
            .value("EffectTrigger", KColType::EffectTrigger)
            .value("ItemStateModifier", KColType::ItemStateModifier)
            .value("HalfpipeInvisibleWall", KColType::HalfpipeInvisibleWall)
            .value("RotatingRoad", KColType::RotatingRoad)
            .value("SpecialWall", KColType::SpecialWall)
            .value("InvisibleWall2", KColType::InvisibleWall2);
}

void BindKColData(nb::module_ &field) {
    using Geometry = KColData::KCollisionPrismGeometry;

    auto PrismCount = [](const KColData &self) { return self.prismGeometry().size(); };

    auto PrismGeometry = [](const KColData &self, size_t idx) {
        CheckIdx(idx, self.prismGeometry().size());
        return &self.prismGeometry()[idx];
    };

    auto PrismAttribute = [](const KColData &self, size_t idx) {
        CheckIdx(idx, self.prismAttributes().size());
        return self.prismAttributes()[idx];
    };

    nb::class_<KColData> kcolData(field, "KColData");

    nb::class_<Geometry>(kcolData, "KCollisionPrismGeometry")
            .def_ro("vtx", &Geometry::vtx)
            .def_ro("enrm1", &Geometry::enrm1)
            .def_ro("enrm2", &Geometry::enrm2)
            .def_ro("enrm3", &Geometry::enrm3)
            .def_ro("fnrm", &Geometry::fnrm)
            .def_ro("height", &Geometry::height);

    kcolData.KINOKO_PROP(KColData, "bbox", bbox)
            .def_prop_ro("prism_count", PrismCount)
            .def("prism_geometry", PrismGeometry, nb::arg("idx"), nb::rv_policy::reference_internal)
            .def("prism_attribute", PrismAttribute, nb::arg("idx"));
}

void BindCourseColMgr(nb::module_ &field) {
    nb::class_<CourseColMgr>(field, "CourseColMgr")
            .def_static("data", SingletonGetter<&CourseColMgr::data>(), nb::rv_policy::reference);
}

void BindRail(nb::module_ &field) {
    nb::class_<Rail>(field, "Rail")
            .KINOKO_PROP(Rail, "point_count", pointCount)
            .KINOKO_PROP(Rail, "is_oscillating", isOscillating)
            .KINOKO_PROP(Rail, "points", points)
            .KINOKO_PROP(Rail, "path_length", getPathLength)
            .KINOKO_PROP(Rail, "path_percentages", getPathPercentages);

    nb::class_<RailLine, Rail>(field, "RailLine");
    nb::class_<RailSpline, Rail>(field, "RailSpline");
}

void BindRailManager(nb::module_ &field) {
    auto RailAt = [](size_t idx) {
        const auto &railMgr = Singleton<RailManager>();
        CheckIdx(idx, Singleton<System::CourseMap>().getPointInfoCount());
        return railMgr.rail(idx);
    };

    nb::class_<RailManager>(field, "RailManager")
            .def_static("rail", RailAt, nb::arg("idx"), nb::rv_policy::reference);
}

void BindRailInterpolator(nb::module_ &field) {
    nb::class_<RailInterpolator>(field, "RailInterpolator")
            .KINOKO_PROP(RailInterpolator, "rail_length", railLength)
            .KINOKO_REF_PROP(RailInterpolator, "cur_point", curPoint)
            .KINOKO_REF_PROP(RailInterpolator, "next_point", nextPoint)
            .KINOKO_PTR_PROP(RailInterpolator, "rail", rail)
            .KINOKO_PROP(RailInterpolator, "point_count", pointCount)
            .KINOKO_PROP(RailInterpolator, "speed", speed)
            .KINOKO_PROP(RailInterpolator, "cur_pos", curPos)
            .KINOKO_PROP(RailInterpolator, "cur_tangent_dir", curTangentDir)
            .KINOKO_PROP(RailInterpolator, "curr_speed", currSpeed)
            .KINOKO_PROP(RailInterpolator, "curr_segment_length", getCurrSegmentLength)
            .KINOKO_PROP(RailInterpolator, "segment_t", segmentT)
            .KINOKO_PROP(RailInterpolator, "is_movement_direction_forward",
                    isMovementDirectionForward)
            .KINOKO_PROP(RailInterpolator, "cur_point_idx", curPointIdx)
            .KINOKO_PROP(RailInterpolator, "next_point_idx", nextPointIdx);

    nb::class_<RailLinearInterpolator, RailInterpolator>(field, "RailLinearInterpolator");
    nb::class_<RailSmoothInterpolator, RailInterpolator>(field, "RailSmoothInterpolator");
}

void BindObjectCollision(nb::module_ &field) {
    nb::class_<ObjectCollisionBase>(field, "ObjectCollisionBase")
            .KINOKO_PROP(ObjectCollisionBase, "velocity", velocity)
            .KINOKO_PROP(ObjectCollisionBase, "bounding_radius", getBoundingRadius);

    nb::class_<ObjectCollisionConvexHull, ObjectCollisionBase>(field, "ObjectCollisionConvexHull")
            .KINOKO_PROP(ObjectCollisionConvexHull, "world_points", worldPoints);

    nb::class_<ObjectCollisionBox, ObjectCollisionConvexHull>(field, "ObjectCollisionBox");

    nb::class_<ObjectCollisionCylinder, ObjectCollisionBase>(field, "ObjectCollisionCylinder")
            .KINOKO_PROP(ObjectCollisionCylinder, "center", center)
            .KINOKO_PROP(ObjectCollisionCylinder, "top", top)
            .KINOKO_PROP(ObjectCollisionCylinder, "bottom", bottom);

    nb::class_<ObjectCollisionSphere, ObjectCollisionBase>(field, "ObjectCollisionSphere")
            .KINOKO_PROP(ObjectCollisionSphere, "center", center);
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

    nb::class_<ObjectDirector>(field, "ObjectDirector")
            .def_static("objects", Objects, nb::rv_policy::reference)
            .def_static("managed_objects", SingletonGetter<&ObjectDirector::managedObjects>(),
                    nb::rv_policy::reference)
            .def_static("psea", SingletonGetter<&ObjectDirector::psea>(), nb::rv_policy::reference)
            .def_static("rising_water_kill_plane_height", RisingWaterKillPlaneHeight)
            .def_static("dist_above_rising_water", DistAboveRisingWater, nb::arg("pos_y"))
            .def_static("wanwan_max_pitch", &ObjectDirector::WanwanMaxPitch);
}

void BindObjectDrivableDirector(nb::module_ &field) {
    nb::class_<ObjectDrivableDirector>(field, "ObjectDrivableDirector")
            .def_static("obake_manager", SingletonGetter<&ObjectDrivableDirector::obakeManager>(),
                    nb::rv_policy::reference)
            .def_static("has_calc_objects",
                    SingletonGetter<&ObjectDrivableDirector::hasCalcObjects>());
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
