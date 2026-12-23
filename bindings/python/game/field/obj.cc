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
    KINOKO_ENUM(field, ObjectId, "Unique identifiers for each object")
            .value("NoObject", ObjectId::None, "No object")
            .KINOKO_VALUE(ObjectId, Psea, "GCN Peach Beach rising water")
            .KINOKO_VALUE(ObjectId, Itembox, "An item box")
            .KINOKO_VALUE(ObjectId, DummyPole, "Used for some finish line poles, like on MC")
            .KINOKO_VALUE(ObjectId, Woodbox, "DS Delfino Square breakable wooden boxes")
            .KINOKO_VALUE(ObjectId, SunDS, "rDH sun that shoots `ObjectFireSnake` projectiles")
            .KINOKO_VALUE(ObjectId, WLWallGC, "rWS giant piranhas (not including the pipe)")
            .KINOKO_VALUE(ObjectId, CarA1, "Last car before the last turn of Coconut Mall")
            .KINOKO_VALUE(ObjectId, Basabasa, "WGM and DDR bat spawners")
            .KINOKO_VALUE(ObjectId, HeyhoShipGBA, "rSGB ship, throws `ObjectHeyhoBall`")
            .KINOKO_VALUE(ObjectId, KoopaBall, "Bowser's Castle rolling/exploding fireball")
            .KINOKO_VALUE(ObjectId, KartTruck, "Moonview Highway trucks")
            .KINOKO_VALUE(ObjectId, CarBody, "Moonview Highway cars")
            .KINOKO_VALUE(ObjectId, W_Woodbox, "TF box spawners outside the factory")
            .KINOKO_VALUE(ObjectId, ItemboxLine, "The line of item boxes and blocks in TF")
            .KINOKO_VALUE(ObjectId, VolcanoBall, "GV fireballs that erupt from the volcano")
            .KINOKO_VALUE(ObjectId, PenguinS, "rSL penguins that slide on their belly")
            .KINOKO_VALUE(ObjectId, PenguinM, "rSL penguins that walk in the cave")
            .KINOKO_VALUE(ObjectId, Dossunc, "A Thwomp or group of Thwomps, like on rBC")
            .KINOKO_VALUE(ObjectId, DossuncSoko, "A Thwomp that is actively crushing")
            .KINOKO_VALUE(ObjectId, Boble, "GBA Bowser Castle 3 rising/falling fireballs")
            .KINOKO_VALUE(ObjectId, Hanachan, "Maple Treeway Wiggler")
            .KINOKO_VALUE(ObjectId, Seagull, "Flying group of seagulls, like on Toad's Factory")
            .KINOKO_VALUE(ObjectId, Crab, "GBA Shy Guy Beach crabs")
            .KINOKO_VALUE(ObjectId, BasabasaDummy, "Bat spawned from an `ObjectBasabasa`")
            .KINOKO_VALUE(ObjectId, CarA2, "Middle car before the last turn of Coconut Mall")
            .KINOKO_VALUE(ObjectId, CarA3, "First car before the last turn of Coconut Mall")
            .KINOKO_VALUE(ObjectId, Hwanwan, "DS Peach Gardens walking Chain Chomps")
            .KINOKO_VALUE(ObjectId, HeyhoBallGBA, "rSGB cannonball from `ObjectHeyhoShip`")
            .KINOKO_VALUE(ObjectId, DokanSFC, "SNES Mario Circuit 3 pipes")
            .KINOKO_VALUE(ObjectId, CastleTree1c, "Mario Circuit trees")
            .KINOKO_VALUE(ObjectId, MarioTreeGCc, "GCN Mario Circuit trees")
            .KINOKO_VALUE(ObjectId, PeachTreeGCc, "GCN Peach Beach trees")
            .KINOKO_VALUE(ObjectId, ObakeBlockSFCc, "Subset of the wall blocks on rGV2")
            .KINOKO_VALUE(ObjectId, WLDokanGC, "rWS giant pipes (not including the piranhas)")
            .KINOKO_VALUE(ObjectId, MarioGo64c, "N64 Mario Raceway rotating signs")
            .KINOKO_VALUE(ObjectId, KinokoT1, "Super tall mushrooms on Mushroom Gorge")
            .KINOKO_VALUE(ObjectId, Pylon, "Daisy Circuit traffic cones")
            .KINOKO_VALUE(ObjectId, PalmTree, "Coconut Mall palm trees")
            .KINOKO_VALUE(ObjectId, Parasol, "Coconut Mall umbrellas")
            .KINOKO_VALUE(ObjectId, HeyhoTreeGBAc, "GBA Shy Guy Beach trees")
            .KINOKO_VALUE(ObjectId, GardenTreeDSc, "DS Peach Gardens trees")
            .KINOKO_VALUE(ObjectId, DKtreeA64c, "A subset of rDKJP trees")
            .KINOKO_VALUE(ObjectId, DKTreeB64c, "A subset of rDKJP trees")
            .KINOKO_VALUE(ObjectId, TownTreeDsc, "DS Delfino Square trees")
            .KINOKO_VALUE(ObjectId, OilSFC, "SNES Mario Circuit 3 oil slick")
            .KINOKO_VALUE(ObjectId, ParasolR, "GBA Shy Guy Beach umbrellas")
            .KINOKO_VALUE(ObjectId, ObakeBlock2SFCc, "Subset of wall blocks on rGV2")
            .KINOKO_VALUE(ObjectId, ObakeBlock3SFCc, "Subset of wall blocks on rGV2")
            .KINOKO_VALUE(ObjectId, KoopaFigure64, "N64 Bowser's Castle Bowser statues")
            .KINOKO_VALUE(ObjectId, Kuribo, "Goombas, like on Mario Circuit")
            .KINOKO_VALUE(ObjectId, Choropu, "Moo Moo Meadows moles that move along a `Rail`")
            .KINOKO_VALUE(ObjectId, Cow, "Moo Moo Meadows cows")
            .KINOKO_VALUE(ObjectId, PakkunF, "rMC piranhas (not including the pipe)")
            .KINOKO_VALUE(ObjectId, WLFirebarGC, "GCN Waluigi Stadium rotating firebars")
            .KINOKO_VALUE(ObjectId, Wanwan, "Mario Circuit and GCN Mario Circuit Chain Chomps")
            .KINOKO_VALUE(ObjectId, Poihana, "GCN Peach Beach cataquacks")
            .KINOKO_VALUE(ObjectId, DKRockGC, "rDKM rocks that roll down the mountain")
            .KINOKO_VALUE(ObjectId, Sanbo, "Dry Dry Ruins and DS Desert Hills Pokies")
            .KINOKO_VALUE(ObjectId, Choropu2, "DS Peach Gardens moles which do not move")
            .KINOKO_VALUE(ObjectId, TruckWagon, "Wario's Gold Mine minecart spawners")
            .KINOKO_VALUE(ObjectId, Heyho, "DK Summit snowboarding Shy Guys")
            .KINOKO_VALUE(ObjectId, Press, "Toad's Factory stompers")
            .KINOKO_VALUE(ObjectId, PressSoko, "ID for a stomper which is actively crushing")
            .KINOKO_VALUE(ObjectId, WLFireRingGC, "rWS rotating fireball rings")
            .KINOKO_VALUE(ObjectId, PakkunDokan, "rMC pipes holding piranha plants")
            .KINOKO_VALUE(ObjectId, FireSnake, "DS Desert Hills bouncing firesnakes")
            .KINOKO_VALUE(ObjectId, KoopaFirebar, "BC rotating firebar before last turn")
            .KINOKO_VALUE(ObjectId, Propeller, "Koopa Cape rotating shell lasers")
            .KINOKO_VALUE(ObjectId, DCPillarC, "The part of the DDR pillars that falls")
            .KINOKO_VALUE(ObjectId, FireSnakeV, "Grumble Volcano bouncing firesnakes")
            .KINOKO_VALUE(ObjectId, PuchiPakkun, "N64 Mario Raceway piranhas")
            .KINOKO_VALUE(ObjectId, KinokoUd, "Oscillating mushrooms on MG")
            .KINOKO_VALUE(ObjectId, KinokoBend, "Bending mushrooms on MG")
            .KINOKO_VALUE(ObjectId, VolcanoRock, "Grumble Volcano oscillating platforms")
            .KINOKO_VALUE(ObjectId, BulldozerL, "Left bulldozer on Toad's Factory")
            .KINOKO_VALUE(ObjectId, BulldozerR, "Right bulldozer on Toad's Factory")
            .KINOKO_VALUE(ObjectId, KinokoNm, "Green non-trickable mushrooms on MG")
            .KINOKO_VALUE(ObjectId, Crane, "Toad's Factory moving platforms outside the factory")
            .KINOKO_VALUE(ObjectId, VolcanoPiece, "Shaking/falling floor sections on GV")
            .KINOKO_VALUE(ObjectId, FlamePole, "BC fire pillars erupting from geysers")
            .KINOKO_VALUE(ObjectId, TwistedWay, "BC twisting road at the start")
            .KINOKO_VALUE(ObjectId, TownBridge, "DS Delfino Square drawbridge")
            .KINOKO_VALUE(ObjectId, DKShip64, "N64 DK's Jungle Parkway paddle steamer")
            .KINOKO_VALUE(ObjectId, Turibashi, "GCN DK Mountain swaying wooden bridge")
            .KINOKO_VALUE(ObjectId, FlamePoleEff, "Fire effect of an `ObjectFlamePole`")
            .KINOKO_VALUE(ObjectId, Aurora, "The Rainbow Road wavy trick road")
            .KINOKO_VALUE(ObjectId, DCPillar, "Base + pillar of the DDR falling pillars")
            .KINOKO_VALUE(ObjectId, Sandcone, "Dry Dry Ruins rising sand cones")
            .KINOKO_VALUE(ObjectId, Ami, "Maple Treeway net")
            .KINOKO_VALUE(ObjectId, FlamePoleV, "A vertical fire pillar, like on GV")
            .KINOKO_VALUE(ObjectId, FlamePoleVBig, "Large fire pillars at the end of rBC")
            .KINOKO_VALUE(ObjectId, Mdush, "The Mario Circuit trick ramp near the Chain Chomp")
            .KINOKO_VALUE(ObjectId, BeltEasy, "TF conveyor belts outside the factory")
            .KINOKO_VALUE(ObjectId, BeltCrossing, "TF conveyors after the first turn")
            .KINOKO_VALUE(ObjectId, BeltCurveA, "Toad's Factory curved conveyor belts")
            .KINOKO_VALUE(ObjectId, Escalator, "Coconut Mall single escalators")
            .KINOKO_VALUE(ObjectId, EscalatorGroup, "Coconut Mall double-escalators");
}

void BindObjectBase(nb::module_ &field) {
    using eLoadFlags = ObjectBase::eLoadFlags;
    using FallState = ObjectObakeBlock::FallState;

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

    auto base = KINOKO_CLASS(field, ObjectBase, "The base class for all objects");

    KINOKO_ENUM(base, eLoadFlags, "Describes whether the object is updated every frame")
            .KINOKO_VALUE(eLoadFlags, Calc, "The object's state is recalculated every frame")
            .KINOKO_VALUE(eLoadFlags, Draw, "The object is re-drawn every frame")
            .KINOKO_VALUE(eLoadFlags, AlwaysRecalc,
                    "The object's GJK collision unit is updated every frame");

    base.def_prop_ro("id", Id, "The object's `ObjectId`, or an int if Kinoko doesn't name it")
            .def_prop_ro("name", Name, "The name of the object if it exists in `ObjFlow.bin`")
            .def_prop_ro("resources", Resources,
                    "The name of the object's `.brres` resource file, if any")
            .def_prop_ro("kcl_name", KclName,
                    "The name of the object's `.kcl` collision file, if any")
            .KINOKO_FLAGS_PROP(ObjectBase, "load_flags", loadFlags, eLoadFlags,
                    "The update flags for the object")
            .KINOKO_PROP(ObjectBase, "position", getPosition,
                    "Current world position of the object. Identical to `pos` except for "
                    "`ObjectKCL` objects")
            .def_prop_ro("collision_radius", CollisionRadius,
                    "Collision radius that is used for GJK checks")
            .KINOKO_PTR_PROP(ObjectBase, "rail_interpolator", railInterpolator,
                    "The rail interpolator that the object uses to move along its rail path")
            .KINOKO_PTR_PROP(ObjectBase, "map_obj", mapObj,
                    "The underlying `MapdataGeoObj` for this object")
            .KINOKO_PROP(ObjectBase, "pos", pos, "Current world position of the object")
            .KINOKO_PROP(ObjectBase, "scale", scale, "Current scale of the object")
            .KINOKO_PROP(ObjectBase, "rot", rot, "Current rotation of the object");

    KINOKO_SUBCLASS(field, ObjectCollidable, ObjectBase,
            "Base class for all objects that can collide with karts")
            .KINOKO_PTR_PROP(ObjectCollidable, "collision", collision,
                    "The collision shape object for this object");

    KINOKO_SUBCLASS(field, ObjectDrivable, ObjectBase,
            "An object that karts can drive on, such as `ObjectAurora`");

    KINOKO_SUBCLASS(field, ObjectKCL, ObjectDrivable,
            "Base class for drivable objects with KCL collision data")
            .KINOKO_PTR_PROP(ObjectKCL, "kcl_data", kclData,
                    "The KCL data backing this object's collision, in local space")
            .KINOKO_PROP(ObjectKCL, "col_radius_additional_length", colRadiusAdditionalLength,
                    "Optional additional length added to the object's collision radius");

    auto obakeBlock = KINOKO_SUBCLASS(field, ObjectObakeBlock, ObjectBase,
            "A falling block on SNES Ghost Valley 2");

    KINOKO_ENUM(obakeBlock, FallState, "The current state of a block in its falling lifecycle")
            .KINOKO_VALUE(FallState, Rest,
                    "The block is stationary and has not yet started falling")
            .KINOKO_VALUE(FallState, Falling, "The block is currently falling")
            .KINOKO_VALUE(FallState, FinishedFalling,
                    "The block has finished falling and is now stationary");

    obakeBlock
            .KINOKO_PROP(ObjectObakeBlock, "fall_state", fallState,
                    "The block's current fall state")
            .KINOKO_PROP(ObjectObakeBlock, "fall_frame", fallFrame,
                    "The frame the block starts falling, or zero if the block never falls");

    KINOKO_SUBCLASS(field, ObjectNoImpl, ObjectBase,
            "An object that is explicitly not implemented in Kinoko");
}

void BindObjectsCollidable(nb::module_ &field) {
    using Base = ObjectCollidable;

    KINOKO_SUBCLASS(field, ObjectBasabasa, Base, "WGM and DDR bat spawners");
    KINOKO_SUBCLASS(field, ObjectBasabasaDummy, Base,
            "A single Swooper (bat). It's owned and managed by `ObjectBasabasa`.")
            .KINOKO_PROP(ObjectBasabasaDummy, "active", active,
                    "Whether the bat is currently spawned");
    KINOKO_SUBCLASS(field, ObjectBird, Base, "Flock of seagulls, like on TF")
            .KINOKO_PTR_PROP(ObjectBird, "leader", leader, "The leader of the flock of birds")
            .KINOKO_PROP(ObjectBird, "followers", followers,
                    "The `list` of birds that follow the `ObjectBirdLeader`");
    KINOKO_SUBCLASS(field, ObjectBirdLeader, Base,
            "The main bird within an `ObjectBird` flock. Other birds follow this leader.");
    KINOKO_SUBCLASS(field, ObjectBoble, Base, "rBC3 rising/falling fireballs");
    KINOKO_SUBCLASS(field, ObjectBreakable, Base,
            "Objects that can be broken by kart collision, such as the rDS / TF wooden "
            "boxes");
    KINOKO_SUBCLASS(field, ObjectCarA, Base, "Oscillating cars on CM");
    KINOKO_SUBCLASS(field, ObjectCarTGE, Base,
            "A vehicle (car, truck, or bomb car) on Moonview Highway")
            .KINOKO_PROP(ObjectCarTGE, "squashed", squashed,
                    "Whether this vehicle has squashed the player this frame");
    KINOKO_SUBCLASS(field, ObjectChoropu, Base, "MMM and rPG monty moles");
    KINOKO_SUBCLASS(field, ObjectChoropuGround, Base,
            "A dirt trail segment left behind by `ObjectChoropu` moles on MMM")
            .KINOKO_PROP(ObjectChoropuGround, "height", height,
                    "The current height of the dirt trail segment");
    KINOKO_SUBCLASS(field, ObjectChoropuHoll, Base,
            "The hole that an `ObjectChoropu` pops out from");
    KINOKO_SUBCLASS(field, ObjectCow, Base, "An individual cow within a herd");
    KINOKO_SUBCLASS(field, ObjectCowHerd, Base, "Moo Moo Meadows cows");
    KINOKO_SUBCLASS(field, ObjectCrab, Base, "GBA Shy Guy Beach crabs");
    KINOKO_SUBCLASS(field, ObjectDokan, Base, "SNES Mario Circuit 3 pipes");
    KINOKO_SUBCLASS(field, ObjectDossun, Base, "Base class for the different Thwomp types");
    KINOKO_SUBCLASS(field, ObjectDossunTsuibiHolder, Base,
            "The manager class for the pair of Thwomps in the long hallway on rBC");
    KINOKO_SUBCLASS(field, ObjectDossunc, Base, "A Thwomp or group of Thwomps, like on rBC");
    KINOKO_SUBCLASS(field, ObjectEscalatorGroup, Base, "CM double-escalators");
    KINOKO_SUBCLASS(field, ObjectFireRing, Base, "rWS rotating fireball rings");
    KINOKO_SUBCLASS(field, ObjectFireSnakeKid, Base,
            "The smaller fireballs that trail behind an `ObjectFireSnake`");
    KINOKO_SUBCLASS(field, ObjectFireball, Base,
            "An individual fireball within an `ObjectFirebar` or `ObjectFireRing`")
            .KINOKO_PROP(ObjectFireball, "distance", distance,
                    "The fireball's distance from the center of the parent")
            .KINOKO_PROP(ObjectFireball, "angle", angle,
                    "The fireball's angle around the parent's axis of rotation");
    KINOKO_SUBCLASS(field, ObjectFirebar, Base, "A rotating group of fireballs split into spokes");
    KINOKO_SUBCLASS(field, ObjectFlamePole, Base,
            "A flamepole that erupts from a geyser (`ObjectFlamePoleFoot`) on Bowser's Castle");
    KINOKO_SUBCLASS(field, ObjectFlamePoleV, Base,
            "Lava eruptions without any hump (`ObjectFlamePoleFoot`) like on rBC");
    KINOKO_SUBCLASS(field, ObjectHanachan, Base, "Maple Treeway Wiggler");
    KINOKO_SUBCLASS(field, ObjectHanachanPart, Base, "Base class for the Wiggler's body segments");
    KINOKO_SUBCLASS(field, ObjectHeyho, Base, "DK Summit snowboarding Shy Guys");
    KINOKO_SUBCLASS(field, ObjectHighwayManager, Base,
            "Watcher class that checks if any car has squashed the player")
            .KINOKO_PROP(ObjectHighwayManager, "squash_timer", squashTimer,
                    "Frames since the last squash occurred from any managed car/truck object, "
                    "capped at `600`");
    KINOKO_SUBCLASS(field, ObjectHwanwan, Base, "The walking Chain Chomps on rPG");
    KINOKO_SUBCLASS(field, ObjectHwanwanManager, Base, "Wrapper class for rPG Chain Chomps");
    KINOKO_SUBCLASS(field, ObjectItemboxBlock, Base,
            "An itembox or block that spawns from an `ObjectItemboxLine`");
    KINOKO_SUBCLASS(field, ObjectItemboxLine, Base, "The line of item boxes and blocks in TF");
    KINOKO_SUBCLASS(field, ObjectKoopaBall, Base, "BC rolling/exploding fireball");
    KINOKO_SUBCLASS(field, ObjectKoopaFigure64, Base, "rBC Bowser statues");
    KINOKO_SUBCLASS(field, ObjectKuribo, Base, "Goombas, like on Mario Circuit");
    KINOKO_SUBCLASS(field, ObjectOilSFC, Base, "rMC3 oil slick");
    KINOKO_SUBCLASS(field, ObjectPakkunF, Base, "rMC piranhas (not including the pipe)");
    KINOKO_SUBCLASS(field, ObjectParasolR, Base, "rSGB umbrellas");
    KINOKO_SUBCLASS(field, ObjectPenguin, Base, "rSL penguins that walk in the cave");
    KINOKO_SUBCLASS(field, ObjectPillarC, Base, "The part of DDR pillars that falls");
    KINOKO_SUBCLASS(field, ObjectPoihanaBase, Base, "Base class for the Cataquacks on rPB");
    KINOKO_SUBCLASS(field, ObjectPress, Base, "Toad's Factory stompers");
    KINOKO_SUBCLASS(field, ObjectProjectile, Base,
            "Abstract class for objects thrown by an `ObjectProjectileLauncher`")
            .KINOKO_PROP(ObjectProjectile, "idx", idx,
                    "The index of the launcher's rail point this projectile is launched from");
    KINOKO_SUBCLASS(field, ObjectProjectileLauncher, Base,
            "Abstract class that moves along its own rail and throws projectiles")
            .KINOKO_PROP(ObjectProjectileLauncher, "launch_point_idx", launchPointIdx,
                    "Used by `ObjectSniper` to check which rail index an object should be thrown "
                    "from, or `-1` if nothing should be launched this frame");
    KINOKO_SUBCLASS(field, ObjectPropeller, Base, "KC rotating shell lasers");
    KINOKO_SUBCLASS(field, ObjectPsea, Base, "GCN Peach Beach rising water");
    KINOKO_SUBCLASS(field, ObjectPylon, Base, "Daisy Circuit traffic cones");
    KINOKO_SUBCLASS(field, ObjectRock, Base, "rDKM rocks that roll down the mountain");
    KINOKO_SUBCLASS(field, ObjectSanbo, Base, "DDR and rDH Pokies");
    KINOKO_SUBCLASS(field, ObjectShip64, Base, "rDKJP paddle steamer");
    KINOKO_SUBCLASS(field, ObjectSniper, Base,
            "The base class for a manager object which is responsible for synchronizing a set of "
            "projectiles and a projectile launcher");
    KINOKO_SUBCLASS(field, ObjectTruckWagon, Base, "WGM minecart spawners");
    KINOKO_SUBCLASS(field, ObjectTruckWagonCart, Base,
            "The individual minecarts that spawn from the `ObjectTruckWagon` spawner")
            .KINOKO_PROP(ObjectTruckWagonCart, "is_active", isActive,
                    "Whether the minecart is currently tangible");
    KINOKO_SUBCLASS(field, ObjectVolcanoBall, Base,
            "A fireball that is launched from `ObjectVolcanoBallLauncher` objects on GV");
    KINOKO_SUBCLASS(field, ObjectVolcanoBallLauncher, Base, "Launches `ObjectVolcanoBall` objects");
    KINOKO_SUBCLASS(field, ObjectWanwan, Base, "MC and rMC Chain Chomps");
    KINOKO_SUBCLASS(field, ObjectWanwanPile, Base, "The wooden Chain Chomp stake on MC and rMC");
    KINOKO_SUBCLASS(field, ObjectWoodboxW, Base, "TF box spawners outside the factory");
}

void BindObjectsDrivable(nb::module_ &field) {
    using Base = ObjectDrivable;

    KINOKO_SUBCLASS(field, ObjectObakeManager, Base, "The manager class for rGV2 blocks");
    KINOKO_SUBCLASS(field, ObjectTuribashi, Base, "rDKM swaying wooden bridge");
    KINOKO_SUBCLASS(field, ObjectTwistedWay, Base, "BC twisting road at the start");
    KINOKO_SUBCLASS(field, ObjectAmi, Base, "Maple Treeway net");
    KINOKO_SUBCLASS(field, ObjectAurora, Base, "RR wavy trick road");
    KINOKO_SUBCLASS(field, ObjectBelt, Base, "The base class for a conveyor belt");
}

void BindObjectsKCL(nb::module_ &field) {
    using Base = ObjectKCL;

    KINOKO_SUBCLASS(field, ObjectKinoko, Base, "Base class for bouncy mushroom objects");
    KINOKO_SUBCLASS(field, ObjectKinokoNm, Base, "Green non-trickable mushrooms on MG");
    KINOKO_SUBCLASS(field, ObjectPillar, Base, "Base + pillar of the DDR falling pillars");
    KINOKO_SUBCLASS(field, ObjectPillarBase, Base, "The stationary base of the DDR pillars");
    KINOKO_SUBCLASS(field, ObjectSandcone, Base, "DDR rising sand cones");
    KINOKO_SUBCLASS(field, ObjectVolcanoPiece, Base, "Shaking/falling floor sections on GV");
    KINOKO_SUBCLASS(field, ObjectVolcanoRock, Base, "GV oscillating platforms");
    KINOKO_SUBCLASS(field, ObjectWLWallGC, Base, "rWS giant piranhas (not including the pipe)");
    KINOKO_SUBCLASS(field, ObjectBulldozer, Base, "The bulldozers on TF");
    KINOKO_SUBCLASS(field, ObjectCrane, Base, "TF moving platforms outside the factory");
    KINOKO_SUBCLASS(field, ObjectEscalator, Base, "CM single escalators");
    KINOKO_SUBCLASS(field, ObjectFlamePoleFoot, Base, "BC fire pillars erupting from geysers");
    KINOKO_SUBCLASS(field, ObjectTownBridge, Base, "rDS drawbridge");
}

void BindObjectSubclasses(nb::module_ &field) {
    KINOKO_SUBCLASS(field, ObjectCowFollower, ObjectCow,
            "A cow that follows the leader of the `ObjectCowHerd`");
    KINOKO_SUBCLASS(field, ObjectCowLeader, ObjectCow,
            "Leader of an `ObjectCowHerd` of cows which follows its own rail and whose position is "
            "not influenced by others");
    KINOKO_SUBCLASS(field, ObjectDossunNormal, ObjectDossun,
            "A Thwomp that remains in one position and stomps downward, like on rBC3");
    KINOKO_SUBCLASS(field, ObjectDossunSyuukai, ObjectDossun,
            "Individual Thwomps that move along a rail and stomp");
    KINOKO_SUBCLASS(field, ObjectDossunTsuibi, ObjectDossun,
            "One of the two thwomps that oscillate and stomp in the long rBC hallway");
    KINOKO_SUBCLASS(field, ObjectDossunYokoMove, ObjectDossun,
            "Thwomps that move sideways on the ground on rBC");
    KINOKO_SUBCLASS(field, ObjectKinokoBend, ObjectKinoko, "Bending mushrooms on MG");
    KINOKO_SUBCLASS(field, ObjectKinokoUd, ObjectKinoko, "Oscillating mushrooms on MG");
    KINOKO_SUBCLASS(field, ObjectPenguinS, ObjectPenguin, "rSL penguins that slide on their belly");
    KINOKO_SUBCLASS(field, ObjectPressSenko, ObjectPress,
            "The stompers on the left and right side of the first TF factory room");
    KINOKO_SUBCLASS(field, ObjectSunDS, ObjectProjectileLauncher,
            "rDH sun that shoots `ObjectFireSnake` projectiles");
    KINOKO_SUBCLASS(field, ObjectSunManager, ObjectSniper,
            "Handles the synchronization between an `ObjectSunDS` and its `ObjectFireSnake` "
            "projectiles");
    KINOKO_SUBCLASS(field, ObjectBeltCrossing, ObjectBelt, "TF conveyors after the first turn");
    KINOKO_SUBCLASS(field, ObjectBeltCurveA, ObjectBelt, "TF curved conveyor belts");
    KINOKO_SUBCLASS(field, ObjectBeltEasy, ObjectBelt, "TF conveyor belts outside the factory");
    KINOKO_SUBCLASS(field, ObjectFireSnake, ObjectProjectile, "rDH firesnakes");
    KINOKO_SUBCLASS(field, ObjectFireSnakeV, ObjectFireSnake, "GV firesnakes");
    KINOKO_SUBCLASS(field, ObjectHanachanBody, ObjectHanachanPart,
            "One of the body segments of a Wiggler that trails behind the head segment");
    KINOKO_SUBCLASS(field, ObjectHanachanHead, ObjectHanachanPart,
            "The head of a Wiggler, which is the leading segment of the body chain");
    KINOKO_SUBCLASS(field, ObjectHeyhoBall, ObjectProjectile,
            "rSGB cannonball from `ObjectHeyhoShip`");
    KINOKO_SUBCLASS(field, ObjectHeyhoShip, ObjectProjectileLauncher,
            "rSGB ship, throws `ObjectHeyhoBall`");
    KINOKO_SUBCLASS(field, ObjectHeyhoShipManager, ObjectSniper,
            "Manages the synchronization between the `ObjectHeyhoBall` and the `ObjectHeyhoShip`");
    KINOKO_SUBCLASS(field, ObjectPoihana, ObjectPoihanaBase, "rPB cataquacks");
    KINOKO_SUBCLASS(field, ObjectWoodbox, ObjectBreakable, "rDS wooden boxes");
    KINOKO_SUBCLASS(field, ObjectWoodboxWSub, ObjectWoodbox,
            "A single wooden box spawned by an `ObjectWoodboxW`");
    KINOKO_SUBCLASS(field, ObjectBirdFollower, ObjectBirdLeader,
            "Birds in an `ObjectBird` flock that follow the `ObjectBirdLeader`");
}

} // namespace

void BindFieldObj(nb::module_ &field) {
    BindObjectId(field);
    BindObjectBase(field);
    BindObjectsCollidable(field);
    BindObjectsDrivable(field);
    BindObjectsKCL(field);
    BindObjectSubclasses(field);
}

} // namespace Kinoko::Bindings
