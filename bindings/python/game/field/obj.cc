// source/game/field/obj -> kinoko.field (Kinoko::Field)

#include "Bindings.hh"

#include <game/field/obj/ObjectDossunNormal.hh>
#include <game/field/obj/ObjectDossunSyuukai.hh>
#include <game/field/obj/ObjectDossunTsuibi.hh>
#include <game/field/obj/ObjectDossunYokoMove.hh>
#include <game/field/obj/ObjectFlamePole.hh>
#include <game/field/obj/ObjectRegistry.hh>
#include <game/field/obj/ObjectVolcanoBall.hh>
#include <game/field/obj/ObjectWoodboxWSub.hh>

#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/variant.h>

#include <algorithm>

namespace Kinoko::Bindings {

namespace {

using namespace Field;

void BindObjectId(nb::module_ &field) {
    nb::enum_<ObjectId>(field, "ObjectId")
            .value("NoObject", ObjectId::None)
            .value("Psea", ObjectId::Psea)
            .value("Itembox", ObjectId::Itembox)
            .value("DummyPole", ObjectId::DummyPole)
            .value("Woodbox", ObjectId::Woodbox)
            .value("SunDS", ObjectId::SunDS)
            .value("WLWallGC", ObjectId::WLWallGC)
            .value("CarA1", ObjectId::CarA1)
            .value("Basabasa", ObjectId::Basabasa)
            .value("HeyhoShipGBA", ObjectId::HeyhoShipGBA)
            .value("KoopaBall", ObjectId::KoopaBall)
            .value("KartTruck", ObjectId::KartTruck)
            .value("CarBody", ObjectId::CarBody)
            .value("W_Woodbox", ObjectId::W_Woodbox)
            .value("ItemboxLine", ObjectId::ItemboxLine)
            .value("VolcanoBall", ObjectId::VolcanoBall)
            .value("PenguinS", ObjectId::PenguinS)
            .value("PenguinM", ObjectId::PenguinM)
            .value("Dossunc", ObjectId::Dossunc)
            .value("DossuncSoko", ObjectId::DossuncSoko)
            .value("Boble", ObjectId::Boble)
            .value("Hanachan", ObjectId::Hanachan)
            .value("Seagull", ObjectId::Seagull)
            .value("Crab", ObjectId::Crab)
            .value("BasabasaDummy", ObjectId::BasabasaDummy)
            .value("CarA2", ObjectId::CarA2)
            .value("CarA3", ObjectId::CarA3)
            .value("Hwanwan", ObjectId::Hwanwan)
            .value("HeyhoBallGBA", ObjectId::HeyhoBallGBA)
            .value("DokanSFC", ObjectId::DokanSFC)
            .value("CastleTree1c", ObjectId::CastleTree1c)
            .value("MarioTreeGCc", ObjectId::MarioTreeGCc)
            .value("PeachTreeGCc", ObjectId::PeachTreeGCc)
            .value("ObakeBlockSFCc", ObjectId::ObakeBlockSFCc)
            .value("WLDokanGC", ObjectId::WLDokanGC)
            .value("MarioGo64c", ObjectId::MarioGo64c)
            .value("KinokoT1", ObjectId::KinokoT1)
            .value("Pylon", ObjectId::Pylon)
            .value("PalmTree", ObjectId::PalmTree)
            .value("Parasol", ObjectId::Parasol)
            .value("HeyhoTreeGBAc", ObjectId::HeyhoTreeGBAc)
            .value("GardenTreeDSc", ObjectId::GardenTreeDSc)
            .value("DKtreeA64c", ObjectId::DKtreeA64c)
            .value("DKTreeB64c", ObjectId::DKTreeB64c)
            .value("TownTreeDsc", ObjectId::TownTreeDsc)
            .value("OilSFC", ObjectId::OilSFC)
            .value("ParasolR", ObjectId::ParasolR)
            .value("ObakeBlock2SFCc", ObjectId::ObakeBlock2SFCc)
            .value("ObakeBlock3SFCc", ObjectId::ObakeBlock3SFCc)
            .value("KoopaFigure64", ObjectId::KoopaFigure64)
            .value("Kuribo", ObjectId::Kuribo)
            .value("Choropu", ObjectId::Choropu)
            .value("Cow", ObjectId::Cow)
            .value("PakkunF", ObjectId::PakkunF)
            .value("WLFirebarGC", ObjectId::WLFirebarGC)
            .value("Wanwan", ObjectId::Wanwan)
            .value("Poihana", ObjectId::Poihana)
            .value("DKRockGC", ObjectId::DKRockGC)
            .value("Sanbo", ObjectId::Sanbo)
            .value("Choropu2", ObjectId::Choropu2)
            .value("TruckWagon", ObjectId::TruckWagon)
            .value("Heyho", ObjectId::Heyho)
            .value("Press", ObjectId::Press)
            .value("PressSoko", ObjectId::PressSoko)
            .value("WLFireRingGC", ObjectId::WLFireRingGC)
            .value("PakkunDokan", ObjectId::PakkunDokan)
            .value("FireSnake", ObjectId::FireSnake)
            .value("KoopaFirebar", ObjectId::KoopaFirebar)
            .value("Propeller", ObjectId::Propeller)
            .value("DCPillarC", ObjectId::DCPillarC)
            .value("FireSnakeV", ObjectId::FireSnakeV)
            .value("PuchiPakkun", ObjectId::PuchiPakkun)
            .value("KinokoUd", ObjectId::KinokoUd)
            .value("KinokoBend", ObjectId::KinokoBend)
            .value("VolcanoRock", ObjectId::VolcanoRock)
            .value("BulldozerL", ObjectId::BulldozerL)
            .value("BulldozerR", ObjectId::BulldozerR)
            .value("KinokoNm", ObjectId::KinokoNm)
            .value("Crane", ObjectId::Crane)
            .value("VolcanoPiece", ObjectId::VolcanoPiece)
            .value("FlamePole", ObjectId::FlamePole)
            .value("TwistedWay", ObjectId::TwistedWay)
            .value("TownBridge", ObjectId::TownBridge)
            .value("DKShip64", ObjectId::DKShip64)
            .value("Turibashi", ObjectId::Turibashi)
            .value("FlamePoleEff", ObjectId::FlamePoleEff)
            .value("Aurora", ObjectId::Aurora)
            .value("DCPillar", ObjectId::DCPillar)
            .value("Sandcone", ObjectId::Sandcone)
            .value("Ami", ObjectId::Ami)
            .value("FlamePoleV", ObjectId::FlamePoleV)
            .value("FlamePoleVBig", ObjectId::FlamePoleVBig)
            .value("Mdush", ObjectId::Mdush)
            .value("BeltEasy", ObjectId::BeltEasy)
            .value("BeltCrossing", ObjectId::BeltCrossing)
            .value("BeltCurveA", ObjectId::BeltCurveA)
            .value("Escalator", ObjectId::Escalator)
            .value("EscalatorGroup", ObjectId::EscalatorGroup);
}

void BindObjectBase(nb::module_ &field) {
    // Gets an object's ObjectId, or the raw u16 identifier if unnamed in Kinoko
    auto Id = [](const ObjectBase &self) -> std::variant<ObjectId, u16> {
        ObjectId id = self.id();
        const auto &ids = EnumMembers<ObjectId>();
        if (std::ranges::find(ids, id) != ids.end()) {
            return id;
        }

        return static_cast<u16>(id);
    };

    static constexpr auto HasFlowEntry = [](const ObjectBase &self) {
        const auto &flowTable = Singleton<ObjectDirector>().flowTable();
        return flowTable.set(flowTable.slot(self.id())) != nullptr;
    };

    auto Name = [](const ObjectBase &self) -> std::optional<std::string> {
        if (!HasFlowEntry(self)) {
            return std::nullopt;
        }

        return self.getName();
    };

    auto Resources = [](const ObjectBase &self) -> std::optional<std::string> {
        if (!HasFlowEntry(self)) {
            return std::nullopt;
        }

        return self.getResources();
    };

    auto KclName = [](const ObjectBase &self) -> std::optional<std::string> {
        if (!HasFlowEntry(self)) {
            return std::nullopt;
        }

        return self.getKclName();
    };

    auto CollisionRadius = [](const ObjectBase &self) -> std::optional<f32> {
        if (!HasFlowEntry(self)) {
            return std::nullopt;
        }

        return self.getCollisionRadius();
    };

    nb::class_<ObjectBase> base(field, "ObjectBase");

    nb::enum_<ObjectBase::eLoadFlags>(base, "eLoadFlags")
            .value("Calc", ObjectBase::eLoadFlags::Calc)
            .value("Draw", ObjectBase::eLoadFlags::Draw)
            .value("AlwaysRecalc", ObjectBase::eLoadFlags::AlwaysRecalc);

    base.def_prop_ro("id", Id, "The object's ObjectId, or an int if Kinoko doesn't name it")
            .def_prop_ro("name", Name)
            .def_prop_ro("resources", Resources)
            .def_prop_ro("kcl_name", KclName)
            .KINOKO_FLAGS_PROP(ObjectBase, "load_flags", loadFlags, ObjectBase::eLoadFlags)
            .KINOKO_PROP(ObjectBase, "position", getPosition)
            .def_prop_ro("collision_radius", CollisionRadius)
            .KINOKO_PTR_PROP(ObjectBase, "rail_interpolator", railInterpolator)
            .KINOKO_PTR_PROP(ObjectBase, "map_obj", mapObj)
            .KINOKO_PROP(ObjectBase, "pos", pos)
            .KINOKO_PROP(ObjectBase, "scale", scale)
            .KINOKO_PROP(ObjectBase, "rot", rot);

    nb::class_<ObjectCollidable, ObjectBase>(field, "ObjectCollidable")
            .KINOKO_PTR_PROP(ObjectCollidable, "collision", collision);
}

void BindObjects(nb::module_ &field) {
    auto BirdFollowers = [](const ObjectBird &self) { return self.followers().view(); };

    nb::class_<ObjectCow, ObjectCollidable>(field, "ObjectCow");
    nb::class_<ObjectCowFollower, ObjectCow>(field, "ObjectCowFollower");
    nb::class_<ObjectCowHerd, ObjectCollidable>(field, "ObjectCowHerd");
    nb::class_<ObjectCowLeader, ObjectCow>(field, "ObjectCowLeader");
    nb::class_<ObjectCrab, ObjectCollidable>(field, "ObjectCrab");
    nb::class_<ObjectDokan, ObjectCollidable>(field, "ObjectDokan");
    nb::class_<ObjectDossun, ObjectCollidable>(field, "ObjectDossun");
    nb::class_<ObjectDossunNormal, ObjectDossun>(field, "ObjectDossunNormal");
    nb::class_<ObjectDossunSyuukai, ObjectDossun>(field, "ObjectDossunSyuukai");
    nb::class_<ObjectDossunTsuibi, ObjectDossun>(field, "ObjectDossunTsuibi");
    nb::class_<ObjectDossunTsuibiHolder, ObjectCollidable>(field, "ObjectDossunTsuibiHolder");
    nb::class_<ObjectDossunYokoMove, ObjectDossun>(field, "ObjectDossunYokoMove");
    nb::class_<ObjectDossunc, ObjectCollidable>(field, "ObjectDossunc");
    nb::class_<ObjectDrivable, ObjectBase>(field, "ObjectDrivable");
    nb::class_<ObjectEscalatorGroup, ObjectCollidable>(field, "ObjectEscalatorGroup");
    nb::class_<ObjectFireRing, ObjectCollidable>(field, "ObjectFireRing");
    nb::class_<ObjectFireSnakeKid, ObjectCollidable>(field, "ObjectFireSnakeKid");
    nb::class_<ObjectFireball, ObjectCollidable>(field, "ObjectFireball")
            .KINOKO_PROP(ObjectFireball, "distance", distance)
            .KINOKO_PROP(ObjectFireball, "angle", angle);
    nb::class_<ObjectFirebar, ObjectCollidable>(field, "ObjectFirebar");
    nb::class_<ObjectFlamePole, ObjectCollidable>(field, "ObjectFlamePole");
    nb::class_<ObjectFlamePoleV, ObjectCollidable>(field, "ObjectFlamePoleV");
    nb::class_<ObjectHanachan, ObjectCollidable>(field, "ObjectHanachan");
    nb::class_<ObjectHanachanPart, ObjectCollidable>(field, "ObjectHanachanPart");
    nb::class_<ObjectHeyho, ObjectCollidable>(field, "ObjectHeyho");
    nb::class_<ObjectHighwayManager, ObjectCollidable>(field, "ObjectHighwayManager")
            .KINOKO_PROP(ObjectHighwayManager, "squash_timer", squashTimer);
    nb::class_<ObjectHwanwan, ObjectCollidable>(field, "ObjectHwanwan");
    nb::class_<ObjectHwanwanManager, ObjectCollidable>(field, "ObjectHwanwanManager");
    nb::class_<ObjectItemboxBlock, ObjectCollidable>(field, "ObjectItemboxBlock");
    nb::class_<ObjectItemboxLine, ObjectCollidable>(field, "ObjectItemboxLine");
    nb::class_<ObjectKCL, ObjectDrivable>(field, "ObjectKCL")
            .KINOKO_PTR_PROP(ObjectKCL, "kcl_data", kclData)
            .KINOKO_PROP(ObjectKCL, "col_radius_additional_length", colRadiusAdditionalLength)
            .def("scale_y", &ObjectKCL::getScaleY, nb::arg("time_offset"));
    nb::class_<ObjectKinoko, ObjectKCL>(field, "ObjectKinoko");
    nb::class_<ObjectKinokoBend, ObjectKinoko>(field, "ObjectKinokoBend");
    nb::class_<ObjectKinokoNm, ObjectKCL>(field, "ObjectKinokoNm");
    nb::class_<ObjectKinokoUd, ObjectKinoko>(field, "ObjectKinokoUd");
    nb::class_<ObjectKoopaBall, ObjectCollidable>(field, "ObjectKoopaBall");
    nb::class_<ObjectKoopaFigure64, ObjectCollidable>(field, "ObjectKoopaFigure64");
    nb::class_<ObjectKuribo, ObjectCollidable>(field, "ObjectKuribo");
    nb::class_<ObjectNoImpl, ObjectBase>(field, "ObjectNoImpl");

    nb::class_<ObjectObakeBlock, ObjectBase> obakeBlock(field, "ObjectObakeBlock");

    nb::enum_<ObjectObakeBlock::FallState>(obakeBlock, "FallState")
            .value("Rest", ObjectObakeBlock::FallState::Rest)
            .value("Falling", ObjectObakeBlock::FallState::Falling)
            .value("FinishedFalling", ObjectObakeBlock::FallState::FinishedFalling);

    obakeBlock.KINOKO_PROP(ObjectObakeBlock, "fall_state", fallState)
            .KINOKO_PROP(ObjectObakeBlock, "fall_frame", fallFrame);
    nb::class_<ObjectObakeManager, ObjectDrivable>(field, "ObjectObakeManager");
    nb::class_<ObjectOilSFC, ObjectCollidable>(field, "ObjectOilSFC");
    nb::class_<ObjectPakkunF, ObjectCollidable>(field, "ObjectPakkunF");
    nb::class_<ObjectParasolR, ObjectCollidable>(field, "ObjectParasolR");
    nb::class_<ObjectPenguin, ObjectCollidable>(field, "ObjectPenguin");
    nb::class_<ObjectPenguinS, ObjectPenguin>(field, "ObjectPenguinS");
    nb::class_<ObjectPillar, ObjectKCL>(field, "ObjectPillar");
    nb::class_<ObjectPillarBase, ObjectKCL>(field, "ObjectPillarBase");
    nb::class_<ObjectPillarC, ObjectCollidable>(field, "ObjectPillarC");
    nb::class_<ObjectPoihanaBase, ObjectCollidable>(field, "ObjectPoihanaBase");
    nb::class_<ObjectPress, ObjectCollidable>(field, "ObjectPress");
    nb::class_<ObjectPressSenko, ObjectPress>(field, "ObjectPressSenko");
    nb::class_<ObjectProjectile, ObjectCollidable>(field, "ObjectProjectile")
            .KINOKO_PROP(ObjectProjectile, "idx", idx);
    nb::class_<ObjectProjectileLauncher, ObjectCollidable>(field, "ObjectProjectileLauncher")
            .KINOKO_PROP(ObjectProjectileLauncher, "launch_point_idx", launchPointIdx);
    nb::class_<ObjectPropeller, ObjectCollidable>(field, "ObjectPropeller");
    nb::class_<ObjectPsea, ObjectCollidable>(field, "ObjectPsea");
    nb::class_<ObjectPylon, ObjectCollidable>(field, "ObjectPylon");
    nb::class_<ObjectRock, ObjectCollidable>(field, "ObjectRock");
    nb::class_<ObjectSanbo, ObjectCollidable>(field, "ObjectSanbo");
    nb::class_<ObjectSandcone, ObjectKCL>(field, "ObjectSandcone");
    nb::class_<ObjectShip64, ObjectCollidable>(field, "ObjectShip64");
    nb::class_<ObjectSniper, ObjectCollidable>(field, "ObjectSniper");
    nb::class_<ObjectSunDS, ObjectProjectileLauncher>(field, "ObjectSunDS");
    nb::class_<ObjectSunManager, ObjectSniper>(field, "ObjectSunManager");
    nb::class_<ObjectTownBridge, ObjectKCL>(field, "ObjectTownBridge");
    nb::class_<ObjectTruckWagon, ObjectCollidable>(field, "ObjectTruckWagon");
    nb::class_<ObjectTruckWagonCart, ObjectCollidable>(field, "ObjectTruckWagonCart")
            .KINOKO_PROP(ObjectTruckWagonCart, "is_active", isActive);
    nb::class_<ObjectTuribashi, ObjectDrivable>(field, "ObjectTuribashi");
    nb::class_<ObjectTwistedWay, ObjectDrivable>(field, "ObjectTwistedWay");
    nb::class_<ObjectVolcanoBall, ObjectCollidable>(field, "ObjectVolcanoBall");
    nb::class_<ObjectVolcanoBallLauncher, ObjectCollidable>(field, "ObjectVolcanoBallLauncher");
    nb::class_<ObjectVolcanoPiece, ObjectKCL>(field, "ObjectVolcanoPiece");
    nb::class_<ObjectVolcanoRock, ObjectKCL>(field, "ObjectVolcanoRock");
    nb::class_<ObjectWLWallGC, ObjectKCL>(field, "ObjectWLWallGC");
    nb::class_<ObjectWanwan, ObjectCollidable>(field, "ObjectWanwan");
    nb::class_<ObjectWanwanPile, ObjectCollidable>(field, "ObjectWanwanPile");
    nb::class_<ObjectWoodboxW, ObjectCollidable>(field, "ObjectWoodboxW");
    nb::class_<ObjectAmi, ObjectDrivable>(field, "ObjectAmi");
    nb::class_<ObjectAurora, ObjectDrivable>(field, "ObjectAurora");
    nb::class_<ObjectBasabasa, ObjectCollidable>(field, "ObjectBasabasa");
    nb::class_<ObjectBasabasaDummy, ObjectCollidable>(field, "ObjectBasabasaDummy")
            .KINOKO_PROP(ObjectBasabasaDummy, "active", active);
    nb::class_<ObjectBelt, ObjectDrivable>(field, "ObjectBelt");
    nb::class_<ObjectBeltCrossing, ObjectBelt>(field, "ObjectBeltCrossing");
    nb::class_<ObjectBeltCurveA, ObjectBelt>(field, "ObjectBeltCurveA");
    nb::class_<ObjectBeltEasy, ObjectBelt>(field, "ObjectBeltEasy");
    nb::class_<ObjectBird, ObjectCollidable>(field, "ObjectBird")
            .KINOKO_PTR_PROP(ObjectBird, "leader", leader)
            .def_prop_ro("followers", BirdFollowers, nb::rv_policy::reference);
    nb::class_<ObjectBirdLeader, ObjectCollidable>(field, "ObjectBirdLeader");
    nb::class_<ObjectBoble, ObjectCollidable>(field, "ObjectBoble");
    nb::class_<ObjectBreakable, ObjectCollidable>(field, "ObjectBreakable");
    nb::class_<ObjectBulldozer, ObjectKCL>(field, "ObjectBulldozer");
    nb::class_<ObjectCarA, ObjectCollidable>(field, "ObjectCarA");
    nb::class_<ObjectCarTGE, ObjectCollidable>(field, "ObjectCarTGE")
            .KINOKO_PROP(ObjectCarTGE, "squashed", squashed);
    nb::class_<ObjectChoropu, ObjectCollidable>(field, "ObjectChoropu");
    nb::class_<ObjectChoropuGround, ObjectCollidable>(field, "ObjectChoropuGround")
            .KINOKO_PROP(ObjectChoropuGround, "height", height);
    nb::class_<ObjectChoropuHoll, ObjectCollidable>(field, "ObjectChoropuHoll");
    nb::class_<ObjectCrane, ObjectKCL>(field, "ObjectCrane");
    nb::class_<ObjectEscalator, ObjectKCL>(field, "ObjectEscalator");
    nb::class_<ObjectFireSnake, ObjectProjectile>(field, "ObjectFireSnake");
    nb::class_<ObjectFireSnakeV, ObjectFireSnake>(field, "ObjectFireSnakeV");
    nb::class_<ObjectFlamePoleFoot, ObjectKCL>(field, "ObjectFlamePoleFoot");
    nb::class_<ObjectHanachanBody, ObjectHanachanPart>(field, "ObjectHanachanBody");
    nb::class_<ObjectHanachanHead, ObjectHanachanPart>(field, "ObjectHanachanHead");
    nb::class_<ObjectHeyhoBall, ObjectProjectile>(field, "ObjectHeyhoBall");
    nb::class_<ObjectHeyhoShip, ObjectProjectileLauncher>(field, "ObjectHeyhoShip");
    nb::class_<ObjectHeyhoShipManager, ObjectSniper>(field, "ObjectHeyhoShipManager");
    nb::class_<ObjectPoihana, ObjectPoihanaBase>(field, "ObjectPoihana");
    nb::class_<ObjectWoodbox, ObjectBreakable>(field, "ObjectWoodbox");
    nb::class_<ObjectWoodboxWSub, ObjectWoodbox>(field, "ObjectWoodboxWSub");
    nb::class_<ObjectBirdFollower, ObjectBirdLeader>(field, "ObjectBirdFollower");
}

} // namespace

void BindFieldObj(nb::module_ &field) {
    BindObjectId(field);
    BindObjectBase(field);
    BindObjects(field);
}

} // namespace Kinoko::Bindings
