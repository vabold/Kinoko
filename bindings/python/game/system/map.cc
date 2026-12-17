// source/game/system/map -> kinoko.system (Kinoko::System)

#include "Bindings.hh"

#include <game/system/CourseMap.hh>

#include <nanobind/stl/array.h>

namespace Kinoko::Bindings {

namespace {

using namespace System;

void BindCannonPoint(nb::module_ &system) {
    nb::class_<MapdataCannonPoint>(system, "MapdataCannonPoint")
            .KINOKO_PROP(MapdataCannonPoint, "pos", pos)
            .KINOKO_PROP(MapdataCannonPoint, "rot", rot)
            .KINOKO_PROP(MapdataCannonPoint, "id", id)
            .KINOKO_PROP(MapdataCannonPoint, "parameter_idx", parameterIdx);
}

void BindCheckPath(nb::module_ &system) {
    nb::class_<MapdataCheckPath>(system, "MapdataCheckPath")
            .def("is_point_in_path", &MapdataCheckPath::isPointInPath, nb::arg("checkpoint_id"))
            .KINOKO_PROP(MapdataCheckPath, "start", start)
            .KINOKO_PROP(MapdataCheckPath, "end", end)
            .KINOKO_PROP(MapdataCheckPath, "size", size)
            .KINOKO_PROP(MapdataCheckPath, "next", next)
            .KINOKO_PROP(MapdataCheckPath, "prev", prev)
            .KINOKO_PROP(MapdataCheckPath, "depth", depth)
            .KINOKO_PROP(MapdataCheckPath, "inv_count", invCount);

    nb::class_<MapdataCheckPathAccessor>(system, "MapdataCheckPathAccessor")
            .KINOKO_PROP(MapdataCheckPathAccessor, "lap_proportion", lapProportion);
}

void BindCheckPoint(nb::module_ &system) {
    auto PrevPoint = [](const MapdataCheckPoint &self, size_t idx) {
        CheckIdx(idx, self.prevCount());
        return self.prevPoint(idx);
    };

    auto NextPoint = [](const MapdataCheckPoint &self, size_t idx) {
        CheckIdx(idx, self.nextCount());
        return self.nextPoint(idx);
    };

    nb::class_<MapdataCheckPoint>(system, "MapdataCheckPoint")
            .KINOKO_PROP(MapdataCheckPoint, "is_normal_checkpoint", isNormalCheckpoint)
            .KINOKO_PROP(MapdataCheckPoint, "is_finish_line", isFinishLine)
            .KINOKO_PROP(MapdataCheckPoint, "jugem_idx", jugemIdx)
            .KINOKO_PROP(MapdataCheckPoint, "type", type)
            .KINOKO_PROP(MapdataCheckPoint, "next_count", nextCount)
            .KINOKO_PROP(MapdataCheckPoint, "prev_count", prevCount)
            .KINOKO_PROP(MapdataCheckPoint, "dir", dir)
            .KINOKO_PROP(MapdataCheckPoint, "left", left)
            .KINOKO_PROP(MapdataCheckPoint, "right", right)
            .KINOKO_PROP(MapdataCheckPoint, "midpoint", midpoint)
            .KINOKO_PROP(MapdataCheckPoint, "prev_id", prevId)
            .KINOKO_PROP(MapdataCheckPoint, "next_id", nextId)
            .KINOKO_PROP(MapdataCheckPoint, "id", id)
            .def("prev_point", PrevPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def("next_point", NextPoint, nb::arg("idx"), nb::rv_policy::reference);

    nb::class_<MapdataCheckPointAccessor>(system, "MapdataCheckPointAccessor")
            .KINOKO_PROP(MapdataCheckPointAccessor, "last_kcp_type", lastKcpType)
            .KINOKO_PROP(MapdataCheckPointAccessor, "finish_line_checkpoint_id",
                    finishLineCheckpointId);
}

void BindGeoObj(nb::module_ &system) {
    auto GeoObjSetting = [](const MapdataGeoObj &self, size_t idx) {
        CheckIdx(idx, 8);
        return self.setting(idx);
    };

    nb::class_<MapdataGeoObj>(system, "MapdataGeoObj")
            .KINOKO_PROP(MapdataGeoObj, "id", id)
            .KINOKO_PROP(MapdataGeoObj, "pos", pos)
            .KINOKO_PROP(MapdataGeoObj, "rot", rot)
            .KINOKO_PROP(MapdataGeoObj, "scale", scale)
            .KINOKO_PROP(MapdataGeoObj, "path_id", pathId)
            .def("setting", GeoObjSetting, nb::arg("idx"))
            .KINOKO_PROP(MapdataGeoObj, "presence_flag", presenceFlag);
}

void BindJugemPoint(nb::module_ &system) {
    nb::class_<MapdataJugemPoint>(system, "MapdataJugemPoint")
            .KINOKO_PROP(MapdataJugemPoint, "pos", pos)
            .KINOKO_PROP(MapdataJugemPoint, "rot", rot);
}

void BindPointInfo(nb::module_ &system) {
    auto PointInfoSetting = [](const MapdataPointInfo &self, size_t idx) {
        CheckIdx(idx, 2);
        return self.setting(idx);
    };

    auto PointInfoPoints = [](nb::handle self) {
        nb::typed<nb::list, MapdataPointInfo::Point> points;
        for (const auto &point : nb::cast<const MapdataPointInfo &>(self).points()) {
            points.append(nb::cast(&point, nb::rv_policy::reference_internal, self));
        }
        return points;
    };

    nb::class_<MapdataPointInfo> pointInfo(system, "MapdataPointInfo");

    nb::class_<MapdataPointInfo::Point>(pointInfo, "Point")
            .def_ro("pos", &MapdataPointInfo::Point::pos)
            .def_ro("setting", &MapdataPointInfo::Point::setting);

    pointInfo.KINOKO_PROP(MapdataPointInfo, "point_count", pointCount)
            .def("setting", PointInfoSetting, nb::arg("idx"))
            .def_prop_ro("points", PointInfoPoints);
}

void BindAreaBase(nb::module_ &system) {
    auto AreaType = [](const MapdataAreaBase &self) { return static_cast<int>(self.type()); };
    auto AreaParam = [](const MapdataAreaBase &self, size_t idx) {
        CheckIdx(idx, 2);
        return self.param(idx);
    };

    nb::class_<MapdataAreaBase>(system, "MapdataAreaBase")
            .def("test", &MapdataAreaBase::test, nb::arg("pos"),
                    "Checks whether a position is inside the area")
            .def_prop_ro("point_info", &MapdataAreaBase::getPointInfo, nb::rv_policy::reference)
            .def_prop_ro("type", AreaType)
            .KINOKO_PROP(MapdataAreaBase, "priority", priority)
            .KINOKO_PROP(MapdataAreaBase, "position", position)
            .KINOKO_PROP(MapdataAreaBase, "rotation", rotation)
            .KINOKO_PROP(MapdataAreaBase, "scale", scale)
            .KINOKO_PROP(MapdataAreaBase, "rail_id", railId)
            .KINOKO_PROP(MapdataAreaBase, "dimensions", dimensions)
            .def("param", AreaParam, nb::arg("idx"))
            .KINOKO_PROP(MapdataAreaBase, "index", index);
}

void BindStartPoint(nb::module_ &system) {
    nb::class_<MapdataStartPoint>(system, "MapdataStartPoint")
            .KINOKO_PROP(MapdataStartPoint, "position", position)
            .KINOKO_PROP(MapdataStartPoint, "rotation", rotation);
}

void BindStageInfo(nb::module_ &system) {
    nb::class_<MapdataStageInfo>(system, "MapdataStageInfo")
            .KINOKO_PROP(MapdataStageInfo, "pole_position", polePosition)
            .KINOKO_PROP(MapdataStageInfo, "translation_mode", translationMode);
}

void BindCourseMap(nb::module_ &system) {
    auto CannonPoint = [](u16 idx) {
        const auto &map = Singleton<CourseMap>();
        CheckIdx(idx, map.getCannonPointCount());
        return map.getCannonPoint(idx);
    };

    auto CheckPath = [](u16 idx) {
        const auto &map = Singleton<CourseMap>();
        CheckIdx(idx, map.getCheckPathCount());
        return map.getCheckPath(idx);
    };

    auto CheckPoint = [](u16 idx) {
        const auto &map = Singleton<CourseMap>();
        CheckIdx(idx, map.getCheckPointCount());
        return map.getCheckPoint(idx);
    };

    auto GeoObj = [](u16 idx) {
        const auto &map = Singleton<CourseMap>();
        CheckIdx(idx, map.getGeoObjCount());
        return map.getGeoObj(idx);
    };

    auto Area = [](u16 idx) {
        const auto &map = Singleton<CourseMap>();
        CheckIdx(idx, map.getAreaCount());
        return map.getArea(idx);
    };

    auto AreaSorted = [](u16 idx) {
        const auto &map = Singleton<CourseMap>();
        CheckIdx(idx, map.getAreaCount());
        return map.getAreaSorted(idx);
    };

    auto PointInfo = [](u16 idx) {
        const auto &map = Singleton<CourseMap>();
        CheckIdx(idx, map.getPointInfoCount());
        return map.getPointInfo(idx);
    };

    auto JugemPoint = [](u16 idx) {
        const auto &map = Singleton<CourseMap>();
        CheckIdx(idx, map.getJugemPointCount());
        return map.getJugemPoint(idx);
    };

    auto StartPoint = [](u16 idx) {
        const auto &map = Singleton<CourseMap>();
        CheckIdx(idx, map.getStartPointCount());
        return map.getStartPoint(idx);
    };

    auto FindCheckpathForCheckpoint = [](u16 checkpointId) {
        const auto &map = Singleton<CourseMap>();
        CheckIdx(checkpointId, map.getCheckPointCount());
        return map.findCheckpathForCheckpoint(checkpointId);
    };

    nb::class_<CourseMap>(system, "CourseMap")
            .def_static("has_player_idx", SingletonGetter<&CourseMap::hasPlayerIdx>())
            .def_static("has_rail_idx", SingletonGetter<&CourseMap::hasRailIdx>())
            .def_static("version", SingletonGetter<&CourseMap::version>())
            .def_static("skew_angle", SingletonGetter<&CourseMap::skewAngle>())
            .def_static("half_grid_width", SingletonGetter<&CourseMap::halfGridWidth>())
            .def_static("longitudinal_spacing", SingletonGetter<&CourseMap::longitudinalSpacing>())
            .def_static("even_row_offset", SingletonGetter<&CourseMap::evenRowOffset>())
            .def_static("odd_row_offset", SingletonGetter<&CourseMap::oddRowOffset>())
            .def_static("cannon_point_count", SingletonGetter<&CourseMap::getCannonPointCount>())
            .def_static("check_path_count", SingletonGetter<&CourseMap::getCheckPathCount>())
            .def_static("check_point_count", SingletonGetter<&CourseMap::getCheckPointCount>())
            .def_static("geo_obj_count", SingletonGetter<&CourseMap::getGeoObjCount>())
            .def_static("area_count", SingletonGetter<&CourseMap::getAreaCount>())
            .def_static("point_info_count", SingletonGetter<&CourseMap::getPointInfoCount>())
            .def_static("jugem_point_count", SingletonGetter<&CourseMap::getJugemPointCount>())
            .def_static("stage_info_count", SingletonGetter<&CourseMap::getStageInfoCount>())
            .def_static("start_point_count", SingletonGetter<&CourseMap::getStartPointCount>())
            .def_static("cannon_point", CannonPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("check_path", CheckPath, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("check_point", CheckPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("geo_obj", GeoObj, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("area", Area, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("area_sorted", AreaSorted, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("point_info", PointInfo, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("jugem_point", JugemPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("start_point", StartPoint, nb::arg("idx"), nb::rv_policy::reference)
            .def_static("stage_info", SingletonGetter<&CourseMap::getStageInfo>(),
                    nb::rv_policy::reference)
            .def_static("find_checkpath_for_checkpoint", FindCheckpathForCheckpoint,
                    nb::arg("checkpoint_id"), nb::rv_policy::reference)
            .def_static("check_path_accessor", SingletonGetter<&CourseMap::checkPathAccessor>(),
                    nb::rv_policy::reference)
            .def_static("check_point_accessor", SingletonGetter<&CourseMap::checkPointAccessor>(),
                    nb::rv_policy::reference);
}

} // namespace

void BindSystemMap(nb::module_ &system) {
    BindCannonPoint(system);
    BindCheckPath(system);
    BindCheckPoint(system);
    BindGeoObj(system);
    BindJugemPoint(system);
    BindPointInfo(system);
    BindAreaBase(system);
    BindStartPoint(system);
    BindStageInfo(system);
    BindCourseMap(system);
}

} // namespace Kinoko::Bindings
