// source/game/system/map -> kinoko.system (Kinoko::System)

#include "Bindings.hh"

#include <game/system/CourseMap.hh>

#include <nanobind/stl/array.h>

namespace Kinoko::Bindings {

namespace {

using namespace System;

void BindCannonPoint(nb::module_ &system) {
    KINOKO_CLASS(system, MapdataCannonPoint, "Describes a cannon's target point in the course")
            .KINOKO_PROP(MapdataCannonPoint, "pos", pos, "The world position of the cannon target")
            .KINOKO_PROP(MapdataCannonPoint, "rot", rot, "The rotation of karts in this cannon")
            .KINOKO_PROP(MapdataCannonPoint, "id", id, "The index of the cannon point")
            .KINOKO_PROP(MapdataCannonPoint, "parameter_idx", parameterIdx,
                    "Index into the table of cannon properties, stored in KartMove");
}

void BindCheckPath(nb::module_ &system) {
    KINOKO_CLASS(system, MapdataCheckPath, "Describes a checkpoint path in a course")
            .def("is_point_in_path", &MapdataCheckPath::isPointInPath, nb::arg("checkpoint_id"),
                    "Checks if the provided `checkpoint_id` lies within this checkpoint path")
            .KINOKO_PROP(MapdataCheckPath, "start", start,
                    "The index of the first checkpoint in this checkpath")
            .KINOKO_PROP(MapdataCheckPath, "end", end,
                    "The index of the last checkpoint in this checkpath")
            .KINOKO_PROP(MapdataCheckPath, "size", size,
                    "The number of checkpoints in this checkpath")
            .KINOKO_PROP(MapdataCheckPath, "next", next,
                    "The indices of the next connected checkpaths")
            .KINOKO_PROP(MapdataCheckPath, "prev", prev,
                    "The indices of the previous connected checkpaths")
            .KINOKO_PROP(MapdataCheckPath, "depth", depth,
                    "The depth of this checkpath in the traversal order");

    KINOKO_CLASS(system, MapdataCheckPathAccessor,
            "Provides access to entries in the `CKPH` section of the course KMP")
            .KINOKO_PROP(MapdataCheckPathAccessor, "lap_proportion", lapProportion,
                    "The minimum proportion of a lap a checkpath can be");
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

    KINOKO_CLASS(system, MapdataCheckPoint, "Describes a checkpoint in a course")
            .KINOKO_PROP(MapdataCheckPoint, "is_normal_checkpoint", isNormalCheckpoint,
                    "`True` if this is a normal checkpoint, `False` if this is a key checkpoint or "
                    "the finish line")
            .KINOKO_PROP(MapdataCheckPoint, "is_finish_line", isFinishLine,
                    "Checks whether this checkpoint corresponds with the finish line")
            .KINOKO_PROP(MapdataCheckPoint, "jugem_idx", jugemIdx,
                    "The respawn id associated with this checkpoint")
            .KINOKO_PROP(MapdataCheckPoint, "type", type,
                    "The type of checkpoint. `-1` for normal checkpoints, `1-127` for key "
                    "checkpoints, and `0` for the finish line")
            .KINOKO_PROP(MapdataCheckPoint, "next_count", nextCount,
                    "The number of next checkpoints linked to this checkpoint")
            .KINOKO_PROP(MapdataCheckPoint, "prev_count", prevCount,
                    "The number of previous checkpoints linked to this checkpoint")
            .KINOKO_PROP(MapdataCheckPoint, "dir", dir,
                    "The unit vector perpendicular to the checkpoint line")
            .KINOKO_PROP(MapdataCheckPoint, "left", left,
                    "The left boundary of the checkpoint in XZ coordinates")
            .KINOKO_PROP(MapdataCheckPoint, "right", right,
                    "The right boundary of the checkpoint in XZ coordinates")
            .KINOKO_PROP(MapdataCheckPoint, "midpoint", midpoint,
                    "The midpoint of the checkpoint in XZ coordinates")
            .KINOKO_PROP(MapdataCheckPoint, "prev_id", prevId,
                    "The ID of the previous checkpoint, or `0xFF` if first in its path")
            .KINOKO_PROP(MapdataCheckPoint, "next_id", nextId,
                    "The ID of the next checkpoint, or `0xFF` if last in its path")
            .KINOKO_PROP(MapdataCheckPoint, "id", id, "The ID of this checkpoint")
            .def("prev_point", PrevPoint, nb::arg("idx"), nb::rv_policy::reference,
                    "The previous checkpoint at the given `idx`, which must be `< prev_count`")
            .def("next_point", NextPoint, nb::arg("idx"), nb::rv_policy::reference,
                    "The next checkpoint at the given `idx`, which must be `< next_count`");

    KINOKO_CLASS(system, MapdataCheckPointAccessor,
            "Provides access to entries in the `CKPT` section of the course KMP")
            .KINOKO_PROP(MapdataCheckPointAccessor, "last_kcp_type", lastKcpType,
                    "The highest checkpoint type in the course (i.e. the last key checkpoint "
                    "index)")
            .KINOKO_PROP(MapdataCheckPointAccessor, "finish_line_checkpoint_id",
                    finishLineCheckpointId, "The ID of the finish line checkpoint");
}

void BindGeoObj(nb::module_ &system) {
    KINOKO_CLASS(system, MapdataGeoObj, "Describes an object placed in the course")
            .KINOKO_PROP(MapdataGeoObj, "id", id, "The ID of the object")
            .KINOKO_PROP(MapdataGeoObj, "pos", pos, "The position of the object in world space")
            .KINOKO_PROP(MapdataGeoObj, "rot", rot, "The rotation of the object")
            .KINOKO_PROP(MapdataGeoObj, "scale", scale, "The scale of the object")
            .KINOKO_PROP(MapdataGeoObj, "path_id", pathId,
                    "The rail ID associated with this object, or `-1` if none")
            .KINOKO_PROP(MapdataGeoObj, "settings", settings, "A `list` of the object's settings")
            .KINOKO_PROP(MapdataGeoObj, "presence_flag", presenceFlag,
                    "The presence flag of the object");
}

void BindJugemPoint(nb::module_ &system) {
    KINOKO_CLASS(system, MapdataJugemPoint, "Describes a respawn point in a course")
            .KINOKO_PROP(MapdataJugemPoint, "pos", pos, "The position of the respawn point")
            .KINOKO_PROP(MapdataJugemPoint, "rot", rot, "The rotation of the respawn point");
}

void BindPointInfo(nb::module_ &system) {
    using Point = MapdataPointInfo::Point;

    auto pointInfo = KINOKO_CLASS(system, MapdataPointInfo,
            "Describes a route (an entry in the `POTI` section of the course KMP)");

    KINOKO_CLASS(pointInfo, Point, "Represents a single point in a route")
            .def_ro("pos", &Point::pos, "The position of the point")
            .def_ro("setting", &Point::setting, "The point's settings");

    pointInfo
            .KINOKO_PROP(MapdataPointInfo, "point_count", pointCount,
                    "The number of points along the route")
            .KINOKO_PROP(MapdataPointInfo, "settings", settings, "A `list` of route settings")
            .KINOKO_PROP(MapdataPointInfo, "points", points, "A `list` of route points");
}

void BindAreaBase(nb::module_ &system) {
    auto AreaType = [](const MapdataAreaBase &self) { return static_cast<int>(self.type()); };

    KINOKO_CLASS(system, MapdataAreaBase, "Base class that describes an area of the course")
            .def("test", &MapdataAreaBase::test, nb::arg("pos"),
                    "Checks whether a position is inside the area")
            .def_prop_ro("point_info", &MapdataAreaBase::getPointInfo, nb::rv_policy::reference,
                    "The MapdataPointInfo for the associated rail, or `None` if there is no rail")
            .def_prop_ro("type", AreaType, "The type of the area")
            .KINOKO_PROP(MapdataAreaBase, "priority", priority, "The priority of the area")
            .KINOKO_PROP(MapdataAreaBase, "position", position, "The position of the area")
            .KINOKO_PROP(MapdataAreaBase, "rotation", rotation,
                    "The rotation of the area in degrees")
            .KINOKO_PROP(MapdataAreaBase, "scale", scale, "The scale of the area")
            .KINOKO_PROP(MapdataAreaBase, "rail_id", railId,
                    "The index of the associated MapdataPointInfo, or `-1` if there is none")
            .KINOKO_PROP(MapdataAreaBase, "dimensions", dimensions,
                    "The half-width, height, and half-depth of the area")
            .KINOKO_PROP(MapdataAreaBase, "params", params, "The `list` of area settings")
            .KINOKO_PROP(MapdataAreaBase, "index", index,
                    "The index of the entry in the `AREA` section of the KMP");
}

void BindStartPoint(nb::module_ &system) {
    KINOKO_CLASS(system, MapdataStartPoint, "Describes a starting point in a course")
            .KINOKO_PROP(MapdataStartPoint, "position", position,
                    "The position of the starting point")
            .KINOKO_PROP(MapdataStartPoint, "rotation", rotation,
                    "The rotation of the starting point");
}

void BindStageInfo(nb::module_ &system) {
    KINOKO_CLASS(system, MapdataStageInfo, "Describes the stage information of a course")
            .KINOKO_PROP(MapdataStageInfo, "pole_position", polePosition,
                    "`0` if first place starts on the left side of the grid, `1` if on the right")
            .KINOKO_PROP(MapdataStageInfo, "translation_mode", translationMode,
                    "The translation mode, which specifies whether players start closer together");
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

    KINOKO_CLASS(system, CourseMap, "Top-level interface for accessing data from `course.kmp`")
            .KINOKO_STATIC(CourseMap, "has_player_idx", hasPlayerIdx,
                    "Identifies whether the entries in the `KTPT` section contain a player index "
                    "based on the `KMP` file version")
            .KINOKO_STATIC(CourseMap, "has_rail_idx", hasRailIdx,
                    "Identifies whether the entries in the `AREA` section contain a rail index "
                    "based on the `KMP` file version")
            .KINOKO_STATIC(CourseMap, "version", version, "The KMP file revision")
            .KINOKO_STATIC(CourseMap, "skew_angle", skewAngle,
                    "The skew angle of the starting grid, in degrees")
            .KINOKO_STATIC(CourseMap, "half_grid_width", halfGridWidth,
                    "The half-width of the starting grid")
            .KINOKO_STATIC(CourseMap, "longitudinal_spacing", longitudinalSpacing,
                    "The longitudinal spacing of the starting grid")
            .KINOKO_STATIC(CourseMap, "even_row_offset", evenRowOffset,
                    "The offset for even grid rows in the starting grid")
            .KINOKO_STATIC(CourseMap, "odd_row_offset", oddRowOffset,
                    "The offset for odd grid rows in the starting grid")
            .KINOKO_STATIC(CourseMap, "cannon_point_count", getCannonPointCount,
                    "The number of cannon points")
            .KINOKO_STATIC(CourseMap, "check_path_count", getCheckPathCount,
                    "The number of checkpaths")
            .KINOKO_STATIC(CourseMap, "check_point_count", getCheckPointCount,
                    "The number of checkpoints")
            .KINOKO_STATIC(CourseMap, "geo_obj_count", getGeoObjCount, "The number of objects")
            .KINOKO_STATIC(CourseMap, "area_count", getAreaCount, "The number of areas")
            .KINOKO_STATIC(CourseMap, "point_info_count", getPointInfoCount, "The number of routes")
            .KINOKO_STATIC(CourseMap, "jugem_point_count", getJugemPointCount,
                    "The number of respawn points")
            .KINOKO_STATIC(CourseMap, "stage_info_count", getStageInfoCount,
                    "The number of stage info entries")
            .KINOKO_STATIC(CourseMap, "start_point_count", getStartPointCount,
                    "The number of start points")
            .def_static("cannon_point", CannonPoint, nb::arg("idx"), nb::rv_policy::reference,
                    "The cannon point at the provided `idx`")
            .def_static("check_path", CheckPath, nb::arg("idx"), nb::rv_policy::reference,
                    "The checkpath at the provided `idx`")
            .def_static("check_point", CheckPoint, nb::arg("idx"), nb::rv_policy::reference,
                    "The checkpoint at the provided `idx`")
            .def_static("geo_obj", GeoObj, nb::arg("idx"), nb::rv_policy::reference,
                    "The object at the provided `idx`")
            .def_static("area", Area, nb::arg("idx"), nb::rv_policy::reference,
                    "The area at the provided `idx`")
            .def_static("area_sorted", AreaSorted, nb::arg("idx"), nb::rv_policy::reference,
                    "The area at index `idx` in the array of areas sorted by priority")
            .def_static("point_info", PointInfo, nb::arg("idx"), nb::rv_policy::reference,
                    "The route at the provided `idx`")
            .def_static("jugem_point", JugemPoint, nb::arg("idx"), nb::rv_policy::reference,
                    "The respawn point at the provided `idx`")
            .def_static("start_point", StartPoint, nb::arg("idx"), nb::rv_policy::reference,
                    "The start point at the provided `idx`")
            .KINOKO_STATIC_REF(CourseMap, "stage_info", getStageInfo,
                    "Information about the current course")
            .def_static("find_checkpath_for_checkpoint", FindCheckpathForCheckpoint,
                    nb::arg("checkpoint_id"), nb::rv_policy::reference,
                    "Gets a pointer to the checkpath corresponding to the provided `checkpoint_id`")
            .KINOKO_STATIC_REF(CourseMap, "check_path_accessor", checkPathAccessor,
                    "The checkpath accessor")
            .KINOKO_STATIC_REF(CourseMap, "check_point_accessor", checkPointAccessor,
                    "The checkpoint accessor");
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
