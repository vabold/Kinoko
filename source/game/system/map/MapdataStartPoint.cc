#include "MapdataStartPoint.hh"

#include "game/system/CourseMap.hh"
#include "game/system/map/MapdataStageInfo.hh"

#include <egg/math/Quat.hh>

namespace Kinoko::System {

/// @brief Lateral grid slot of each placement, indexed by `[playerCount - 1][placement]`
static constexpr s8 X_TRANSLATION_TABLE[12][12] = {
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {-5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {-10, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {-10, 5, -5, 10, 0, 0, 0, 0, 0, 0, 0, 0},
        {-10, 0, 10, -5, 5, 0, 0, 0, 0, 0, 0, 0},
        {-10, -2, 6, -6, 2, 10, 0, 0, 0, 0, 0, 0},
        {-5, 5, -10, 0, 10, -5, 5, 0, 0, 0, 0, 0},
        {-10, 0, 10, -5, 5, -10, 0, 10, 0, 0, 0, 0},
        {-10, -2, 6, -6, 2, 10, -10, -2, 6, 0, 0, 0},
        {-10, 0, 10, -5, 5, -10, 0, 10, -5, 5, 0, 0},
        {-10, -2, 6, -6, 2, 10, -10, -2, 6, -6, 2, 0},
        {-10, -2, 6, -6, 2, 10, -10, -2, 6, -6, 2, 10},
};

/// @brief Grid row of each placement, indexed by `[playerCount - 1][placement]`
static constexpr s8 Z_TRANSLATION_TABLE[12][12] = {
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0},
        {0, 0, 1, 1, 1, 2, 2, 0, 0, 0, 0, 0},
        {0, 0, 0, 1, 1, 2, 2, 2, 0, 0, 0, 0},
        {0, 0, 0, 1, 1, 1, 2, 2, 2, 0, 0, 0},
        {0, 0, 0, 1, 1, 2, 2, 2, 3, 3, 0, 0},
        {0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 0},
        {0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3},
};

/// @brief Constructor
/// @param data Pointer to the raw starting point data
/// @details Creates a @ref EGG::RamStream from the raw starting point data and reads the data
/// into the member variables.
MapdataStartPoint::MapdataStartPoint(const SData *data) : m_rawData(data) {
    EGG::RamStream stream = EGG::RamStream(data, sizeof(SData));
    read(stream);
}

/// @brief Default destructor
MapdataStartPoint::~MapdataStartPoint() = default;

/// @brief Reads the starting point data from the given stream
/// @param stream The stream to read from
/// @details The player index is only present in KMP files with a version greater than 1830.
void MapdataStartPoint::read(EGG::RamStream &stream) {
    m_position.read(stream);
    m_rotation.read(stream);
    if (CourseMap::Instance()->version() > 1830) {
        m_playerIndex = stream.read_s16();
    } else {
        m_playerIndex = 0;
    }
}

/// @addr{0x80514368}
/// @brief Calculates the starting position and rotation of a kart based on its placement and the
/// player count
/// @param pos Output parameter for the calculated starting position
/// @param rot Output parameter for the calculated starting rotation
/// @param placement The zero-indexed starting placement of the kart
/// @param playerCount The total number of players in the race
/// @details The kart's grid slot is looked up from @ref X_TRANSLATION_TABLE and @ref
/// Z_TRANSLATION_TABLE, mirrored according to @ref MapdataStageInfo::polePosition(). The spacing
/// between slots is determined by the course's start settings in @ref CourseMap.
void MapdataStartPoint::findKartStartPoint(EGG::Vector3f &pos, EGG::Vector3f &rot, u8 placement,
        u8 playerCount) const {
    EGG::Quatf rotation = EGG::Quatf::FromRPY(m_rotation * DEG2RAD);
    EGG::Vector3f back = rotation.rotateVector(-EGG::Vector3f::ez);
    EGG::Vector3f right = rotation.rotateVector(-EGG::Vector3f::ex);

    CourseMap *courseMap = CourseMap::Instance();
    const MapdataStageInfo *stageInfo = courseMap->getStageInfo();
    ASSERT(stageInfo);
    int translationDirection = stageInfo->polePosition() == 1 ? -1 : 1;

    f32 cos = EGG::Mathf::CosFIdx(courseMap->startTmpAngle() * DEG2FIDX);
    f32 sin = EGG::Mathf::SinFIdx(courseMap->startTmpAngle() * DEG2FIDX) * translationDirection;

    int xTranslation = translationDirection * X_TRANSLATION_TABLE[playerCount - 1][0];
    f32 xScalar =
            sin * (courseMap->startTmp0() * (static_cast<f32>(xTranslation) + 10.0f) / 10.0f) / cos;
    EGG::Vector3f xTmp = -back * xScalar;

    int zTranslation = Z_TRANSLATION_TABLE[playerCount - 1][placement];
    f32 zScalar = courseMap->startTmp2() * static_cast<f32>(zTranslation / 2) +
            courseMap->startTmp1() * static_cast<f32>(zTranslation) +
            courseMap->startTmp3() * static_cast<f32>((zTranslation + 1) / 2);
    EGG::Vector3f zTmp = back * zScalar;

    EGG::Vector3f tmp0 = xTmp + zTmp;
    EGG::Vector3f tmp1 = right * courseMap->startTmp0();
    EGG::Vector3f tmp2 = tmp0 - tmp1;
    EGG::Vector3f tmpPos = tmp2 + m_position;

    EGG::Vector3f vCos = right * cos;
    EGG::Vector3f vSin = back * sin;
    EGG::Vector3f vRes = vCos + vSin;

    int tmpTranslation = translationDirection * X_TRANSLATION_TABLE[playerCount - 1][placement];
    f32 tmpScalar =
            courseMap->startTmp0() * (static_cast<f32>(tmpTranslation) + 10.0f) / (cos * 10.0f);
    EGG::Vector3f tmpRes = vRes * tmpScalar;

    pos = tmpPos + tmpRes;
    rot = m_rotation;
}

/// @addr{0x80514258}
/// @brief Constructor
/// @param header Pointer to the header of the KTPT section
/// @details KMP files with a version of 1830 or earlier have no entry count in the section header,
/// so the single entry is read from where the count would be.
MapdataStartPointAccessor::MapdataStartPointAccessor(const MapSectionHeader *header)
    : MapdataAccessorBase<MapdataStartPoint, MapdataStartPoint::SData>(header) {
    if (CourseMap::Instance()->version() > 1830) {
        init(sectionData(), sectionCount());
    } else {
        // In version 1830 and earlier, the section has no entry count in the header. The single
        // entry starts at offset 4.
        init(reinterpret_cast<const MapdataStartPoint::SData *>(&header->count), 1);
    }
}

/// @brief Default virtual destructor
MapdataStartPointAccessor::~MapdataStartPointAccessor() = default;

} // namespace Kinoko::System
