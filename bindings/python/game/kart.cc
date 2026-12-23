// source/game/kart -> kinoko.kart

#include "Bindings.hh"

#include <game/kart/CollisionGroup.hh>
#include <game/kart/KartAction.hh>
#include <game/kart/KartBody.hh>
#include <game/kart/KartCollide.hh>
#include <game/kart/KartDynamics.hh>
#include <game/kart/KartHalfPipe.hh>
#include <game/kart/KartJump.hh>
#include <game/kart/KartMove.hh>
#include <game/kart/KartObject.hh>
#include <game/kart/KartObjectManager.hh>
#include <game/kart/KartPhysics.hh>
#include <game/kart/KartScale.hh>
#include <game/kart/KartState.hh>
#include <game/kart/KartSub.hh>
#include <game/kart/KartSuspensionPhysics.hh>

#include <game/system/KPadController.hh>

#include <nanobind/stl/array.h>

namespace Kinoko::Bindings {

namespace {

using namespace Kart;

void BindStatus(nb::module_ &kart) {
    KINOKO_ENUM(kart, eStatus, "Status flags that track the current state of the kart")
            .KINOKO_VALUE(eStatus, Accelerate,
                    "The kart is accelerating (either by controller input or boost KCL)")
            .KINOKO_VALUE(eStatus, Brake, "The brake controller button is being pressed")
            .KINOKO_VALUE(eStatus, DriftInput,
                    "A \"fake\" drift button, normally set when pressing the drift input while "
                    "above the speed requirement\n"
                    "\n"
                    "WARNING: When playing back a ghost, the game "
                    "will register a hop regardless of whether or not the acceleration button is "
                    "pressed. This means that ghosts can do a stationary hop which cannot normally "
                    "be done in a live race. This can lead to \"successful\" synchronization of "
                    "ghosts which could not have been created legitimately in the first place.")
            .KINOKO_VALUE(eStatus, DriftManual, "Currently in a drift with manual transmission")
            .KINOKO_VALUE(eStatus, BeforeRespawn,
                    "Set on respawn collision, cleared on position snap")
            .KINOKO_VALUE(eStatus, Wall3Collision,
                    "Set when colliding with wall KCL `KColType.Wall2`")
            .KINOKO_VALUE(eStatus, WallCollision,
                    "Colliding with KCL `KColType.Wall` or `KColType.Wall2`")
            .KINOKO_VALUE(eStatus, HopStart, "Starting a drift hop this frame")
            .KINOKO_VALUE(eStatus, AccelerateStart, "Starting accelerating this frame")
            .KINOKO_VALUE(eStatus, GroundStart, "First frame landing from airtime")
            .KINOKO_VALUE(eStatus, VehicleBodyFloorCollision,
                    "The vehicle body is colliding with the floor")
            .KINOKO_VALUE(eStatus, AnyWheelCollision, "Any wheel is touching floor collision")
            .KINOKO_VALUE(eStatus, AllWheelsCollision, "All wheels are touching floor collision")
            .KINOKO_VALUE(eStatus, StickLeft,
                    "Left controller input. Mutually exclusive to `eStatus.StickRight`")
            .KINOKO_VALUE(eStatus, WallCollisionStart, "Starting colliding with a wall this frame")
            .KINOKO_VALUE(eStatus, AirtimeOver20,
                    "The kart has 20 frames of airtime, resets on landing")
            .KINOKO_VALUE(eStatus, StickyRoad, "Colliding with KCL `KColType.StickyRoad`")
            .KINOKO_VALUE(eStatus, TouchingGround,
                    "Any part of the vehicle is colliding with floor KCL")
            .KINOKO_VALUE(eStatus, Hop, "In a drift hop, resets on landing")
            .KINOKO_VALUE(eStatus, Boost,
                    "Currently in a boost (MTs, mushrooms, boost panels, etc.)")
            .KINOKO_VALUE(eStatus, DisableAcceleration,
                    "The kart cannot accelerate (water on last turn of Koopa Cape)")
            .KINOKO_VALUE(eStatus, AirStart, "The kart left the ground this frame")
            .KINOKO_VALUE(eStatus, StickRight,
                    "Right controller input. Mutually exclusive to `eStatus.StickLeft`")
            .KINOKO_VALUE(eStatus, LargeFlipHit, "The kart is in a large flip action")
            .KINOKO_VALUE(eStatus, MushroomBoost, "The kart is actively in a boost from a Mushroom")
            .KINOKO_VALUE(eStatus, SlipdriftBuffered,
                    "Drift input is being held mid-air and drift will begin on landing")
            .KINOKO_VALUE(eStatus, DriftAuto, "Currently in a drift with automatic transmission")
            .KINOKO_VALUE(eStatus, Wheelie, "Currently in a wheelie (even during the countdown)")
            .KINOKO_VALUE(eStatus, JumpPad, "Colliding with a jump pad this frame")
            .KINOKO_VALUE(eStatus, RampBoost, "Currently in a boost from a ramp")
            .KINOKO_VALUE(eStatus, InAction, "Currently in an `Action`")
            .KINOKO_VALUE(eStatus, TriggerRespawn,
                    "The kart's position needs to be snapped to the respawn point")
            .KINOKO_VALUE(eStatus, CannonStart, "Entering a cannon")
            .KINOKO_VALUE(eStatus, InCannon,
                    "Currently in a cannon, cleared once dropping from the cannon")
            .KINOKO_VALUE(eStatus, TrickStart, "Starting a trick this frame")
            .KINOKO_VALUE(eStatus, InATrick, "Currently performing a trick mid-air")
            .KINOKO_VALUE(eStatus, BoostOffroadInvincibility,
                    "Offroad should not slow down the kart during a boost")
            .KINOKO_VALUE(eStatus, HalfPipeRamp, "Colliding with KCL `KColType.HalfpipeRamp`")
            .KINOKO_VALUE(eStatus, OverZipper, "Currently mid-air from a zipper")
            .KINOKO_VALUE(eStatus, JumpPadMushroom,
                    "Mid-air due to a mushroom bounce pad or landing")
            .KINOKO_VALUE(eStatus, ZipperInvisibleWall,
                    "Colliding with an invisible wall above a zipper")
            .KINOKO_VALUE(eStatus, ZipperBoost, "Boosting after landing from a zipper")
            .KINOKO_VALUE(eStatus, ZipperStick,
                    "Mid-air from a zipper and still influenced by the zipper")
            .KINOKO_VALUE(eStatus, ZipperTrick, "Tricking mid-air from a zipper")
            .KINOKO_VALUE(eStatus, DisableBackwardsAccel,
                    "Enforces a 20f delay when reversing after charging SSMT")
            .KINOKO_VALUE(eStatus, RespawnKillY, "While respawning, caps external velocity at 0")
            .KINOKO_VALUE(eStatus, Burnout, "The kart is in a burnout during race start")
            .KINOKO_VALUE(eStatus, TrickRot, "Currently performing a trick rotation")
            .KINOKO_VALUE(eStatus, JumpPadMushroomVelYInc,
                    "Gives the kart upwards velocity from a mushroom bounce pad")
            .KINOKO_VALUE(eStatus, ChargingSSMT,
                    "Tracks whether we are charging a stand-still mini-turbo")
            .KINOKO_VALUE(eStatus, RejectRoad,
                    "Colliding with surfaces having the \"reject road\" effect")
            .KINOKO_VALUE(eStatus, RejectRoadTrigger, "The kart is being rejected by the road")
            .KINOKO_VALUE(eStatus, Trickable, "Colliding with trickable KCL")
            .KINOKO_VALUE(eStatus, WheelieRot, "The kart is pitched up due to a wheelie")
            .KINOKO_VALUE(eStatus, SkipWheelCalc, "Skips wheel collision checks for this frame")
            .KINOKO_VALUE(eStatus, JumpPadMushroomTrigger,
                    "Mid-air due to a mushroom bounce and not yet landed")
            .KINOKO_VALUE(eStatus, Shocked, "The kart is currently shrunk in size")
            .KINOKO_VALUE(eStatus, MovingWaterStickyRoad,
                    "The kart is affected by moving water that pulls the kart down")
            .KINOKO_VALUE(eStatus, NoSparkInvisibleWall, "Colliding with any invisible wall")
            .KINOKO_VALUE(eStatus, CollidingOffroad,
                    "Colliding with an object whose KCL induces an offroad effect")
            .KINOKO_VALUE(eStatus, InRespawn,
                    "The kart has been placed by the respawn point and is held by Lakitu")
            .KINOKO_VALUE(eStatus, AfterRespawn,
                    "The kart has been let go of Lakitu due to a respawn and is mid-air")
            .KINOKO_VALUE(eStatus, Crushed, "The kart is currently crushed by an object")
            .KINOKO_VALUE(eStatus, JumpPadFixedSpeed,
                    "The kart's speed is fixed due to a jump pad effect")
            .KINOKO_VALUE(eStatus, MovingWaterDecaySpeed,
                    "Colliding with moving water causing the kart's speed to decay")
            .KINOKO_VALUE(eStatus, JumpPadDisableYsusForce,
                    "Skips applying linear force to wheels' vertical suspension")
            .KINOKO_VALUE(eStatus, ZipperBypassInvisWall,
                    "Bypassing KCL `KColType.HalfpipeInvisibleWall`")
            .KINOKO_VALUE(eStatus, SoftWallSuspension,
                    "Sets wheel hitbox to the kart's position after touching soft wall")
            .KINOKO_VALUE(eStatus, SoftWallPush,
                    "Gates whether the kart is pushed away from soft walls")
            .KINOKO_VALUE(eStatus, SoftWallUnlockRotation,
                    "The kart is in the \"Barrel Roll\" state")
            .KINOKO_VALUE(eStatus, HWG, "The \"Horizontal Wall Glitch\" is active")
            .KINOKO_VALUE(eStatus, AfterCannon, "The kart is being dropped off after a cannon")
            .KINOKO_VALUE(eStatus, ActionMidZipper,
                    "The kart is in an action after being mid-air from a zipper")
            .KINOKO_VALUE(eStatus, ChargeStartBoost,
                    "The kart is charging the start boost during race countdown")
            .KINOKO_VALUE(eStatus, MovingWaterVertical,
                    "Vertical water on the last turn of Koopa Cape")
            .KINOKO_VALUE(eStatus, EndHalfPipe,
                    "An effect trigger ended the half-pipe state this frame")
            .KINOKO_VALUE(eStatus, AutoDrift,
                    "Set if using auto transmission, unset if manual transmission");
}

void BindTrick(nb::module_ &kart) {
    KINOKO_ENUM(kart, TrickType,
            "The type of trick that is performed based on kart and player input. Some of these "
            "types are only available for bikes.")
            .KINOKO_VALUE(TrickType, StuntTrickBasic, "A small up/down trick")
            .KINOKO_VALUE(TrickType, BikeFlipTrickNose, "An up trick with bike")
            .KINOKO_VALUE(TrickType, BikeFlipTrickTail, "A down trick with bike")
            .KINOKO_VALUE(TrickType, FlipTrickYLeft, "A left trick with kart/bike")
            .KINOKO_VALUE(TrickType, FlipTrickYRight, "A right trick with kart/bike")
            .KINOKO_VALUE(TrickType, KartFlipTrickZ, "An up/down trick with a kart")
            .KINOKO_VALUE(TrickType, BikeSideStuntTrick, "A small side trick with a bike");

    KINOKO_ENUM(kart, TrickVariant,
            "Represents the variation of the trick that is performed based on the KCL type")
            .KINOKO_VALUE(TrickVariant, StuntTrick,
                    "The kart performs a small stunt (e.g. Luigi Circuit ramp)")
            .KINOKO_VALUE(TrickVariant, SingleFlipTrick,
                    "The kart performs one backflip (e.g. Bowser's Castle starting ramp)")
            .KINOKO_VALUE(TrickVariant, DoubleFlipTrick,
                    "The kart performs two backflips (e.g. Rainbow Road wavy road ramp)");
}

void BindKartJump(nb::module_ &kart) {
    using TrickProperties = KartJump::TrickProperties;

    KINOKO_CLASS(kart, KartJump, "Manages trick inputs and state")
            .KINOKO_PROP(KartJump, "is_boost_ramp_enabled", isBoostRampEnabled,
                    "Whether the kart is currently in a trick resulting from a boost ramp")
            .KINOKO_PROP(KartJump, "type", type, "The type of trick currently being performed")
            .KINOKO_PROP(KartJump, "variant", variant,
                    "The variant of the trick currently being performed")
            .KINOKO_PROP(KartJump, "trick_delay", trickDelay,
                    "The number of frames remaining until a boost can start after a trick")
            .KINOKO_PROP(KartJump, "next_trick", nextTrick, "The trick controller input")
            .KINOKO_PROP(KartJump, "angle", angle,
                    "The accumulated angle of rotation during the trick, in degrees")
            .KINOKO_PROP(KartJump, "target_angle", targetAngle,
                    "The target total rotation for the trick, in degrees")
            .KINOKO_PROP(KartJump, "rot_speed", rotSpeed,
                    "The current change in angle per frame, in degrees")
            .KINOKO_PROP(KartJump, "rot_sign", rotSign,
                    "The direction of rotation: `1` for counter-clockwise, `-1` for clockwise")
            .KINOKO_PROP(KartJump, "decay_rate", decayRate,
                    "The decay factor for the kart's rotation speed during the trick")
            .KINOKO_PROP(KartJump, "decay_rate_delta", decayRateDelta,
                    "The amount subtracted from the decay rate every frame")
            .KINOKO_PROP(KartJump, "rot", rot, "The current rotation of the kart due to the trick")
            .KINOKO_PROP(KartJump, "leniency_timer", leniencyTimer,
                    "The number of frames remaining before the buffered trick input is dropped")
            .KINOKO_REF_PROP(KartJump, "properties", properties,
                    "The properties of the trick being performed");

    KINOKO_CLASS(kart, TrickProperties,
            "Describes the properties of a type of trick being performed")
            .def_ro("init_rot_speed", &TrickProperties::initRotSpeed,
                    "The initial change in angle each frame")
            .def_ro("min_rot_speed", &TrickProperties::minRotSpeed,
                    "The minimum change in angle each frame")
            .def_ro("min_decay_rate", &TrickProperties::minDecayRate, "The minimum decay rate")
            .def_ro("init_decay_rate_delta", &TrickProperties::initDecayRateDelta,
                    "Initial amount subtracted from the decay rate every frame");
}

void BindKartHalfPipe(nb::module_ &kart) {
    using StuntType = KartHalfPipe::StuntType;

    auto halfPipe = KINOKO_CLASS(kart, KartHalfPipe,
            "Handles the physics and boosts associated with zippers");

    KINOKO_ENUM(halfPipe, StuntType, "The type of trick being performed")
            .value("NoStunt", StuntType::None, "No trick is being performed")
            .KINOKO_VALUE(StuntType, Backflip, "The kart is performing a backflip")
            .KINOKO_VALUE(StuntType, Frontflip, "The kart is performing a frontflip")
            .KINOKO_VALUE(StuntType, Side360, "The kart is performing a 360-degree side trick")
            .KINOKO_VALUE(StuntType, Backside,
                    "The kart rotates along the backside of the halfpipe")
            .KINOKO_VALUE(StuntType, Frontside,
                    "The kart rotates along the frontside of the halfpipe")
            .KINOKO_VALUE(StuntType, Side720, "The kart is performing a 720-degree side trick");

    halfPipe.KINOKO_PROP(KartHalfPipe, "touching_zipper", touchingZipper,
                    "Whether the kart is currently touching a half-pipe zipper")
            .KINOKO_PROP(KartHalfPipe, "stunt", stunt,
                    "The type of trick being performed, or `StuntType.NoStunt` if no trick")
            .KINOKO_PROP(KartHalfPipe, "trick", trick, "The trick input type")
            .KINOKO_PROP(KartHalfPipe, "stunt_rot", stuntRot,
                    "The rotation quaternion for the current state of a trick")
            .KINOKO_PROP(KartHalfPipe, "launch_rot", launchRot,
                    "The rotation of the kart on the zipper before gaining airtime")
            .KINOKO_PROP(KartHalfPipe, "rot_sign", rotSign,
                    "The direction of rotation: `1` for counter-clockwise, `-1` for clockwise")
            .KINOKO_PROP(KartHalfPipe, "next_sign", nextSign,
                    "The rotation direction sign to use for an upcoming trick")
            .KINOKO_PROP(KartHalfPipe, "leniency_timer", leniencyTimer,
                    "The number of frames remaining before the buffered trick input is dropped")
            .KINOKO_PROP(KartHalfPipe, "attempted_trick_timer", attemptedTrickTimer,
                    "How long the animation of an attempted trick would be")
            .KINOKO_PROP(KartHalfPipe, "landing_boost_delay_timer", landingBoostDelayTimer,
                    "The delay timer for applying a boost after landing from a zipper")
            .KINOKO_PROP(KartHalfPipe, "last_pos", lastPos,
                    "The position of the kart on the previous frame");
}

void BindKartScale(nb::module_ &kart) {
    using CrushState = KartScale::CrushState;
    using ThunderScaleType = KartScale::ThunderScaleType;

    auto scale = KINOKO_CLASS(kart, KartScale,
            "State management for the kart's scale and associated calculations. Mainly responsible "
            "for calculating scaling for the squish/unsquish and shrink/unshrink animations.");

    KINOKO_ENUM(scale, CrushState,
            "Distinguishes whether the kart is currently being crushed or uncrushed")
            .value("NoCrush", CrushState::None, "The kart is currently in a normal state")
            .KINOKO_VALUE(CrushState, Crush, "The kart is currently crushed or is being crushed")
            .KINOKO_VALUE(CrushState, Uncrush, "The kart is growing back to full scale");

    KINOKO_ENUM(scale, ThunderScaleType,
            "Distinguishes between different thunder scale types. Types 2 and 3 are only used for "
            "Mega Mushrooms, whose animations Kinoko does not implement.")
            .value("NoScale", ThunderScaleType::None, "No thunder scale")
            .KINOKO_VALUE(ThunderScaleType, ScaleUp, "Thunder scale up")
            .KINOKO_VALUE(ThunderScaleType, ScaleDown, "Thunder scale down")
            .KINOKO_VALUE(ThunderScaleType, ScaleMegaUp, "Mega mushroom scale up")
            .KINOKO_VALUE(ThunderScaleType, ScaleMegaDown, "Mega mushroom scale down");

    scale.KINOKO_PROP(KartScale, "shrink_scale", shrinkScale,
                 "The current scale of the kart due to shrinking animations")
            .KINOKO_PROP(KartScale, "press_scale", pressScale,
                    "The current scale of the kart due to crush animations")
            .KINOKO_PROP(KartScale, "shrink_type", shrinkType,
                    "Which of the four shrink scale animations is active")
            .KINOKO_PROP(KartScale, "is_calc_shrink", isCalcShrink,
                    "Whether a shrink animation is currently active")
            .KINOKO_PROP(KartScale, "shrink_anm_frame", shrinkAnmFrame,
                    "The current frame of the shrink/unshrink animation")
            .KINOKO_PROP(KartScale, "crush_state", crushState, "The current crush/uncrush state")
            .KINOKO_PROP(KartScale, "is_calc_crush", isCalcCrush, "Whether crush scaling is active")
            .KINOKO_PROP(KartScale, "uncrush_anm_frame", uncrushAnmFrame,
                    "The current frame of the unsquish animation");
}

void BindKartSuspensionPhysics(nb::module_ &kart) {
    using TireType = KartSuspensionPhysics::TireType;

    auto IsOvertravel = [](const WheelPhysics &self) { return self.isOvertravel() != 0.0f; };

    KINOKO_CLASS(kart, WheelPhysics,
            "Manages wheel physics and collision checks. Each wheel corresponds to a "
            "`CollisionGroup` with a single hitbox for the tire.")
            .KINOKO_PROP(WheelPhysics, "pos", pos, "The current world position of the tire")
            .KINOKO_PROP(WheelPhysics, "last_top_diff", lastTopDiff,
                    "The distance between the tire and the topmost point of the suspension")
            .KINOKO_PROP(WheelPhysics, "susp_travel", suspTravel,
                    "The current suspension travel distance")
            .KINOKO_PROP(WheelPhysics, "topmost_pos", topmostPos,
                    "The topmost point of the suspension")
            .KINOKO_PROP(WheelPhysics, "rel_vel", relVel,
                    "The wheel's velocity relative to the vehicle body")
            .KINOKO_PROP(WheelPhysics, "wheel_edge_pos", wheelEdgePos,
                    "The position at the bottom outer edge of the wheel")
            .KINOKO_PTR_PROP(WheelPhysics, "hitbox_group", hitboxGroup,
                    "The collision group associated with this wheel")
            .KINOKO_PROP(WheelPhysics, "effective_radius", effectiveRadius,
                    "The current smoothed wheel radius")
            .def_prop_ro("is_overtravel", IsOvertravel, "Whether the suspension has overtravel")
            .KINOKO_PROP(WheelPhysics, "last_pos", lastPos,
                    "The previous frame's world position of the tire")
            .KINOKO_PROP(WheelPhysics, "col_vel", colVel,
                    "The wheel's velocity for the purpose of collision checks")
            .KINOKO_PROP(WheelPhysics, "target_effective_radius", targetEffectiveRadius,
                    "The target wheel radius");

    auto suspPhysics = KINOKO_CLASS(kart, KartSuspensionPhysics,
            "Physics for a single wheel's suspension and the underlying `WheelPhysics` subsystem.");

    KINOKO_ENUM(suspPhysics, TireType,
            "Describes the type of tire for the purpose of computing relative position. Every "
            "other kart tire is a mirror of the first. Bikes do not leverage this.")
            .KINOKO_VALUE(TireType, Kart, "Standard kart tire")
            .KINOKO_VALUE(TireType, KartReflected, "Mirrored kart tire")
            .KINOKO_VALUE(TireType, Bike, "Standard bike tire");

    suspPhysics
            .KINOKO_PROP(KartSuspensionPhysics, "tire_type", tireType,
                    "The type of tire corresponding to this suspension")
            .KINOKO_PROP(KartSuspensionPhysics, "max_travel_scaled", maxTravelScaled,
                    "`BSP.Wheel.max_travel` scaled by `KartSub.susp_scale`")
            .KINOKO_PROP(KartSuspensionPhysics, "bottom_dir", bottomDir,
                    "The \"down\" direction along the suspension axis");
}

void BindKartBurnout(nb::module_ &kart) {
    KINOKO_CLASS(kart, KartBurnout, "Calculates the duration and rotation for a burnout")
            .KINOKO_PROP(KartBurnout, "yaw", yaw, "The current yaw rotation due to burnout")
            .KINOKO_PROP(KartBurnout, "is_active", isActive, "Whether the burnout is active")
            .KINOKO_PROP(KartBurnout, "timer", timer, "Frames since the burnout started")
            .KINOKO_PROP(KartBurnout, "phase", phase,
                    "The phase of the burnout rotation, used to calculate the yaw")
            .KINOKO_PROP(KartBurnout, "amplitude", amplitude,
                    "The amplitude of the burnout rotation, used to calculate the yaw");
}

void BindBSP(nb::module_ &kart) {
    using Hitbox = BSP::Hitbox;
    using Wheel = BSP::Wheel;

    auto bsp = KINOKO_CLASS(kart, BSP,
            "Houses hitbox and wheel positions, radii, and suspension info.");

    KINOKO_CLASS(bsp, Hitbox, "Represents one of the many hitboxes that make up a vehicle")
            .def_ro("enable", &Hitbox::enable,
                    "Specifies if this is an active hitbox (`1`) or inactive (`0`)")
            .def_ro("position", &Hitbox::position, "The relative position of the hitbox's center")
            .def_ro("radius", &Hitbox::radius, "The hitbox's radius")
            .def_ro("walls_only", &Hitbox::wallsOnly,
                    "Specifies if the hitbox only collides with walls and not floors");

    KINOKO_CLASS(bsp, Wheel, "Represents a wheel of the vehicle and its suspension properties")
            .def_ro("enable", &Wheel::enable,
                    "Specifies if this is an active wheel (`1`) or inactive (`0`)")
            .def_ro("spring_stiffness", &Wheel::springStiffness, "Suspension spring stiffness")
            .def_ro("damping_factor", &Wheel::dampingFactor, "Suspension damping factor")
            .def_ro("max_travel", &Wheel::maxTravel,
                    "Max distance between the topmost and bottommost positions")
            .def_ro("spring_top", &Wheel::springTop,
                    "Highest point the wheel can reach when bouncing")
            .def_ro("wheel_radius", &Wheel::wheelRadius, "The radius of the wheel")
            .def_ro("sphere_radius", &Wheel::sphereRadius,
                    "The radius of the wheel's sphere used for collision detection");

    bsp.def_ro("offset_y", &BSP::offsetY, "The body's position above the floor")
            .def_ro("hitboxes", &BSP::hitboxes,
                    "Array of vehicle hitboxes, not all of which are active")
            .def_ro("cuboids", &BSP::cuboids,
                    "Cuboid dimensions for computing moment of inertia. The first cuboid has a "
                    "mass of `1` and the second a mass of `12`.")
            .def_ro("ang_vel0_factor", &BSP::angVel0Factor,
                    "Multiplier applied to angular velocity on the vehicle")
            .def_ro("wheels", &BSP::wheels,
                    "Array of vehicle wheels, not all of which are active\n"
                    "\n"
                    "For bikes, `wheels[0]` is the front wheel and `wheels[1]` is the back wheel. "
                    "For karts, they are the front right and back right wheels. `wheels[2]` and "
                    "`wheels[3]` are unused, since Quacker and karts just mirror the other wheel.");
}

void BindKartCameraParam(nb::module_ &kart) {
    KINOKO_CLASS(kart, KartCameraParam, "Camera parameters for a given weight class")
            .def_ro("fov", &KartCameraParam::fov, "Camera lens / field of view")
            .def_ro("dist", &KartCameraParam::dist, "Camera distance from the vehicle's origin")
            .def_ro("pos_y", &KartCameraParam::posY, "Camera Y position offset")
            .def_ro("target_pos_y", &KartCameraParam::targetPosY, "Unused");
}

void BindKartParam(nb::module_ &kart) {
    using BikeDisp = KartParam::BikeDisp;
    using KartDisp = KartParam::KartDisp;
    using Stats = KartParam::Stats;
    using DriftType = Stats::DriftType;
    using Body = Stats::Body;

    auto param = KINOKO_CLASS(kart, KartParam, "Houses stats for a given character/vehicle combo");

    KINOKO_CLASS(param, BikeDisp, "Display parameters for each bike")
            .def_ro("camera_dist_y", &BikeDisp::m_cameraDistY, "Camera target vertical distance")
            .def_ro("handle_pos", &BikeDisp::m_handlePos,
                    "Handlebar position relative to the bike's origin")
            .def_ro("handle_rot", &BikeDisp::m_handleRot, "Handlebar rotation");

    KINOKO_CLASS(param, KartDisp, "Display parameters for each kart")
            .def_ro("camera_dist_y", &KartDisp::m_cameraDistY, "Camera target vertical distance");

    auto stats = KINOKO_CLASS(param, Stats, "Vehicle statistics like handling and speed");

    KINOKO_ENUM(stats, Body, "The body style of the vehicle. Basically the number of wheels.")
            .KINOKO_VALUE(Body, Four_Wheel_Kart, "Used by most karts")
            .KINOKO_VALUE(Body, Handle_Relative_Bike, "Used by most bikes")
            .KINOKO_VALUE(Body, Vehicle_Relative_Bike, "Used by Quacker")
            .KINOKO_VALUE(Body, Three_Wheel_Kart, "Used by Blue Falcon");

    KINOKO_ENUM(stats, DriftType, "The type of drift (inside/outside)")
            .KINOKO_VALUE(DriftType, Outside_Drift_Kart, "Outward drifting kart")
            .KINOKO_VALUE(DriftType, Outside_Drift_Bike, "Outward drifting bike")
            .KINOKO_VALUE(DriftType, Inside_Drift_Bike, "Inward drifting bike");

    stats.def_ro("body", &Stats::body, "The body style of the vehicle")
            .def_ro("drift_type", &Stats::driftType, "The type of drift")
            .def_ro("weight_class", &Stats::weightClass, "The weight class of the vehicle")
            .def_ro("weight", &Stats::weight, "Unused in Kinoko")
            .def_ro("bump_deviation_level", &Stats::bumpDeviationLevel,
                    "Scale applied to forces resulting from wall collision")
            .def_ro("speed", &Stats::speed, "Base full speed of the character/vehicle combo")
            .def_ro("turning_speed", &Stats::turningSpeed,
                    "Speed decrement percentage of the vehicle when handling")
            .def_ro("tilt", &Stats::tilt, "Percentage of how much the kart can roll")
            .def_ro("acceleration_standard_a", &Stats::accelerationStandardA,
                    "Boost acceleration values at each speed threshold")
            .def_ro("acceleration_standard_t", &Stats::accelerationStandardT,
                    "Speed ratio thresholds for acceleration values")
            .def_ro("acceleration_drift_a", &Stats::accelerationDriftA,
                    "Mini-turbo acceleration at each speed threshold")
            .def_ro("acceleration_drift_t", &Stats::accelerationDriftT,
                    "Speed ratio thresholds for mini-turbo acceleration values")
            .def_ro("handling_manual_tightness", &Stats::handlingManualTightness,
                    "Affects turn radius when manual and not drifting")
            .def_ro("handling_automatic_tightness", &Stats::handlingAutomaticTightness,
                    "Affects turn radius when automatic and not drifting")
            .def_ro("handling_reactivity", &Stats::handlingReactivity,
                    "A weight applied to turn radius when not drifting")
            .def_ro("drift_manual_tightness", &Stats::driftManualTightness,
                    "Affects turn radius when manual drifting")
            .def_ro("drift_automatic_tightness", &Stats::driftAutomaticTightness,
                    "Affects turn radius when automatic drifting")
            .def_ro("drift_reactivity", &Stats::driftReactivity,
                    "A weight applied to turn radius when drifting")
            .def_ro("drift_outside_target_angle", &Stats::driftOutsideTargetAngle,
                    "Target angle for outside drifting karts/bikes, always `45`")
            .def_ro("drift_outside_decrement", &Stats::driftOutsideDecrement,
                    "Rate of angle change after a drift, always `0.8`")
            .def_ro("mini_turbo_duration", &Stats::miniTurboDuration,
                    "The framecount duration of a charged mini-turbo")
            .def_ro("kcl_speed", &Stats::kclSpeed, "Speed multipliers for each KCL type")
            .def_ro("kcl_rot", &Stats::kclRot, "Rotation scalars for each KCL type")
            .def_ro("max_normal_force", &Stats::maxNormalForce,
                    "Maximum upwards force that can be applied to suspension")
            .def_ro("shrink_scale", &Stats::shrinkScale, "Vehicle scale when shocked");

    param.KINOKO_REF_PROP(KartParam, "bsp", bsp, "The `BSP` data associated with the vehicle")
            .KINOKO_REF_PROP(KartParam, "stats", stats,
                    "The `Stats` data associated with the vehicle")
            .KINOKO_REF_PROP(KartParam, "bike_disp", bikeDisp,
                    "The `BikeDisp` data associated with the vehicle. Not initialized for karts")
            .KINOKO_REF_PROP(KartParam, "kart_disp", kartDisp,
                    "The `KartDisp` data associated with the vehicle. Not initialized for bikes")
            .KINOKO_REF_PROP(KartParam, "camera", camera,
                    "The `KartCameraParam` data associated with the vehicle")
            .KINOKO_PROP(KartParam, "player_idx", playerIdx,
                    "The index of the player associated with this vehicle (always `0` in Kinoko)")
            .KINOKO_PROP(KartParam, "is_bike", isBike, "Whether the vehicle is a bike")
            .KINOKO_PROP(KartParam, "is_vehicle_relative_bike", isVehicleRelativeBike,
                    "Effectively whether this vehicle is the Quacker")
            .KINOKO_PROP(KartParam, "susp_count", suspCount,
                    "The number of active suspensions on the vehicle")
            .KINOKO_PROP(KartParam, "tire_count", tireCount,
                    "The number of active tires on the vehicle");
}

void BindCollisionData(nb::module_ &kart) {
    // A data member, not a getter, so KINOKO_FLAGS_PROP can't be used
    auto ClosestFloorFlags = [](const CollisionData &self) {
        return FlagSet<Field::KColType>(self.closestFloorFlags);
    };

    KINOKO_CLASS(kart, CollisionData, "Information about the current collision and its properties")
            .def_ro("tangent_off", &CollisionData::tangentOff,
                    "The offset to move the kart by to resolve the collision")
            .def_ro("floor_nrm", &CollisionData::floorNrm, "The normal of the colliding floor KCL")
            .def_ro("wall_nrm", &CollisionData::wallNrm, "The normal of the colliding wall KCL")
            .def_ro("no_bounce_wall_nrm", &CollisionData::noBounceWallNrm,
                    "The normal of the colliding soft wall KCL")
            .def_ro("vel", &CollisionData::vel, "Velocity at the time of collision")
            .def_ro("rel_pos", &CollisionData::relPos,
                    "Position of the colliding hitbox relative to the kart's position")
            .def_ro("movement", &CollisionData::movement,
                    "Displacement from a wall collision applied to the kart's body")
            .def_ro("road_velocity", &CollisionData::roadVelocity,
                    "Velocity of moving road KCL (e.g. from `ObjectBelt`)")
            .def_ro("speed_factor", &CollisionData::speedFactor,
                    "Speed multiplier based on the floor KCL type (e.g. offroad)")
            .def_ro("rot_factor", &CollisionData::rotFactor,
                    "Rotation multiplier based on the floor KCL type (e.g. offroad)")
            .def_prop_ro("closest_floor_flags", ClosestFloorFlags,
                    "Type mask of the floor's `KColType`")
            .def_ro("closest_floor_settings", &CollisionData::closestFloorSettings,
                    "The colliding floor KCL flag's \"variant\"")
            .def_ro("closest_wall_flags", &CollisionData::closestWallFlags,
                    "The colliding wall KCL flag's `KColType`")
            .def_ro("closest_wall_settings", &CollisionData::closestWallSettings,
                    "The colliding wall KCL flag's \"variant\"")
            .def_ro("intensity", &CollisionData::intensity, "The KCL flag's \"wheel depth\"")
            .def_ro("col_perpendicularity", &CollisionData::colPerpendicularity,
                    "Dot product to measure how much two colliding wall normals diverge")
            .def_ro("is_floor", &CollisionData::bFloor, "`True` if colliding with floor KCL")
            .def_ro("is_wall", &CollisionData::bWall, "`True` if colliding with wall KCL")
            .def_ro("is_invisible_wall", &CollisionData::bInvisibleWall,
                    "`True` if colliding with any invisible wall KCL")
            .def_ro("is_trickable", &CollisionData::bTrickable,
                    "`True` if the colliding KCL is trickable")
            .def_ro("is_moving_water_momentum", &CollisionData::bMovingWaterMomentum,
                    "`True` if player will maintain speed for a bit after leaving KCL")
            .def_ro("is_wall3", &CollisionData::bWall3, "`True` if colliding with `KColType.Wall2`")
            .def_ro("is_invisible_wall_only", &CollisionData::bInvisibleWallOnly,
                    "`True` if only colliding with `KColType.InvisibleWall`")
            .def_ro("is_moving_water_decay_speed", &CollisionData::bMovingWaterDecaySpeed,
                    "`True` if player speed will drop if not in mushroom")
            .def_ro("is_soft_wall", &CollisionData::bSoftWall,
                    "`True` if the colliding KCL is a soft wall")
            .def_ro("is_moving_water_sticky_road", &CollisionData::bMovingWaterStickyRoad,
                    "`True` when on the KC pipe vertical water section")
            .def_ro("is_moving_water_disable_accel", &CollisionData::bMovingWaterDisableAccel,
                    "`True` if water should prevent mini-turbo acceleration")
            .def_ro("has_road_vel", &CollisionData::bHasRoadVel,
                    "`True` if colliding with moving road KCL (e.g. from `ObjectBelt`)")
            .def_ro("is_wall_at_left_closer", &CollisionData::bWallAtLeftCloser,
                    "`True` if the wall collision on the left side of the kart is closer")
            .def_ro("is_wall_at_right_closer", &CollisionData::bWallAtRightCloser,
                    "`True` if the wall collision on the right side of the kart is closer")
            .def_ro("is_moving_water_vertical", &CollisionData::bMovingWaterVertical,
                    "`True` when on the KC last turn vertical water");
}

void BindHitbox(nb::module_ &kart) {
    KINOKO_CLASS(kart, Hitbox,
            "Represents a hitbox for the kart body or a wheel. Every frame, updates the state of "
            "the hitbox's position relative to the kart's position and orientation and computes "
            "the effective world position.")
            .KINOKO_PTR_PROP(Hitbox, "bsp_hitbox", bspHitbox,
                    "The `BSP.Hitbox` associated with this hitbox")
            .KINOKO_PROP(Hitbox, "world_pos", worldPos, "The world position of the hitbox")
            .KINOKO_PROP(Hitbox, "last_pos", lastPos, "The last world position of the hitbox")
            .KINOKO_PROP(Hitbox, "rel_pos", relPos,
                    "The position of the hitbox relative to the kart's position")
            .KINOKO_PROP(Hitbox, "radius", radius, "The radius of the hitbox's sphere");
}

void BindCollisionGroup(nb::module_ &kart) {
    auto GroupHitbox = [](const CollisionGroup &self, u16 idx) {
        CheckIdx(idx, self.hitboxCount());
        return &self.hitbox(idx);
    };

    KINOKO_CLASS(kart, CollisionGroup,
            "Houses hitbox and collision info for a portion of the kart (body or wheel). The game "
            "uses one group to represent the hitboxes of the kart's body, and each tire on the "
            "kart has its own group containing a single hitbox. Various kart classes modify "
            "`collision_data` to reflect collisions that occur based off the hitboxes in this "
            "group.")
            .KINOKO_PROP(CollisionGroup, "bounding_radius", boundingRadius,
                    "The bounding radius of the group")
            .KINOKO_PROP(CollisionGroup, "hitbox_count", hitboxCount,
                    "The number of hitboxes in the group")
            .def("hitbox", GroupHitbox, nb::arg("idx"), nb::rv_policy::reference,
                    "The hitbox at index `idx`")
            .KINOKO_REF_PROP(CollisionGroup, "collision_data", collisionData,
                    "The collision data for the group")
            .KINOKO_PROP(CollisionGroup, "hitbox_scale", hitboxScale,
                    "The scale factor applied to all hitboxes in this group");
}

void BindKartPullPath(nb::module_ &kart) {
    KINOKO_CLASS(kart, KartPullPath, "Manages areas pulling the kart along a given path")
            .KINOKO_PROP(KartPullPath, "incoming_idx", incomingIdx,
                    "Index of the closest candidate segment found this frame")
            .KINOKO_PROP(KartPullPath, "pull_direction", pullDirection,
                    "The current pull direction")
            .KINOKO_PROP(KartPullPath, "pull_speed", pullSpeed, "The current pull speed")
            .KINOKO_PROP(KartPullPath, "max_pull_speed", maxPullSpeed, "The maximum pull speed")
            .KINOKO_PROP(KartPullPath, "road_speed_decay", roadSpeedDecay,
                    "The road speed decay factor")
            .KINOKO_PROP(KartPullPath, "area_id", areaId,
                    "ID of the currently active `MapdataAreaBase`");
}

void BindKartCollide(nb::module_ &kart) {
    using eSurfaceFlags = KartCollide::eSurfaceFlags;

    auto collide = KINOKO_CLASS(kart, KartCollide,
            "Manages body and wheel collision and its influence on position/velocity/etc");

    KINOKO_ENUM(collide, eSurfaceFlags,
            "The different surface types that a kart is currently colliding with")
            .KINOKO_VALUE(eSurfaceFlags, Wall, "Colliding with wall KCL")
            .KINOKO_VALUE(eSurfaceFlags, SolidOOB, "Colliding with out-of-bounds KCL")
            .KINOKO_VALUE(eSurfaceFlags, ObjectWall, "Colliding with an object that acts as a wall")
            .KINOKO_VALUE(eSurfaceFlags, ObjectWall3, "Colliding with an object that acts as Wall3")
            .KINOKO_VALUE(eSurfaceFlags, BoostRamp, "Colliding with boost ramp KCL")
            .KINOKO_VALUE(eSurfaceFlags, Offroad, "Colliding with offroad KCL (unused)")
            .KINOKO_VALUE(eSurfaceFlags, Trickable, "Colliding with trickable KCL")
            .KINOKO_VALUE(eSurfaceFlags, NotTrickable, "Colliding with non-trickable KCL")
            .KINOKO_VALUE(eSurfaceFlags, EndHalfPipe, "Colliding with the end of half-pipe KCL");

    collide.KINOKO_REF_PROP(KartCollide, "pull_path", pullPath,
                   "The `KartPullPath` instance associated with this kart")
            .KINOKO_PROP(KartCollide, "bounding_radius", boundingRadius,
                    "The bounding radius of the kart")
            .KINOKO_PROP(KartCollide, "floor_moment_rate", floorMomentRate,
                    "The floor moment rate of the kart")
            .KINOKO_FLAGS_PROP(KartCollide, "surface_flags", surfaceFlags, eSurfaceFlags,
                    "The surface flags of the kart")
            .KINOKO_PROP(KartCollide, "tangent_off", tangentOff,
                    "The accumulated collision hit depths vector")
            .KINOKO_PROP(KartCollide, "movement", movement, "The movement vector of the kart")
            .KINOKO_PROP(KartCollide, "sum_hitbox_bottom_height_soft_wall",
                    sumHitboxBottomHeightSoftWall,
                    "The sum of the hitbox bottom heights for soft wall collisions")
            .KINOKO_PROP(KartCollide, "num_soft_wall_collisions", numSoftWallCollisions,
                    "The number of soft wall collisions the kart has experienced")
            .KINOKO_PROP(KartCollide, "sum_hitbox_bottom_height_floor_only",
                    sumHitboxBottomHeightFloorOnly,
                    "The sum of the hitbox bottom heights for floor-only collisions")
            .KINOKO_PROP(KartCollide, "num_floor_only_collisions", numFloorOnlyCollisions,
                    "The number of floor-only collisions the kart has experienced")
            .KINOKO_PROP(KartCollide, "col_perpendicularity", colPerpendicularity,
                    "The perpendicularity of the collision")
            .KINOKO_PROP(KartCollide, "respawn_timer", respawnTimer,
                    "The number of frames until the kart is respawned after triggering OOB")
            .KINOKO_PROP(KartCollide, "solid_oob_timer", solidOobTimer,
                    "The number of frames the kart has been colliding with solid OOB collision")
            .KINOKO_PROP(KartCollide, "shrink_timer", shrinkTimer,
                    "The cooldown timer that prevents repeated shrink ejections")
            .KINOKO_PROP(KartCollide, "pole_ang_vel_timer", poleAngVelTimer,
                    "The cooldown frames after hitting `ObjectId.DummyPole`")
            .KINOKO_PROP(KartCollide, "pole_yaw", poleYaw,
                    "The yaw induced by hitting `ObjectId.DummyPole`")
            .KINOKO_PROP(KartCollide, "total_reaction_wall_nrm", totalReactionWallNrm,
                    "The accumulated hit direction of all colliding walls")
            .KINOKO_PROP(KartCollide, "smoothed_back", smoothedBack,
                    "The smoothed back direction of the kart");
}

void BindKartAction(nb::module_ &kart) {
    using eFlags = KartAction::eFlags;

    KINOKO_ENUM(kart, Action,
            "Represents an action applied to the kart due to a collision with an object")
            .value("NoAction", Action::None, "No action is being applied to the kart")
            .KINOKO_VALUE(Action, SpinOnce, "The kart spins out, rotating once")
            .KINOKO_VALUE(Action, SpinTwice, "The kart spins out, rotating twice")
            .KINOKO_VALUE(Action, ForwardLaunch,
                    "The kart launches forward into the air and flips once")
            .KINOKO_VALUE(Action, AwayFlipOnce,
                    "The kart launches away from the collision, flips once, and loses items")
            .KINOKO_VALUE(Action, AwayFlipTwice,
                    "The kart launches away from the collision, flips twice, and loses items")
            .KINOKO_VALUE(Action, Sideways,
                    "The kart launches sideways into the air and flips once")
            .KINOKO_VALUE(Action, LaunchSpinLoseItem,
                    "The kart launches into the air, flips once, and loses its items")
            .KINOKO_VALUE(Action, ExplosionLoseItem,
                    "The kart launches high into the air, and loses its items")
            .KINOKO_VALUE(Action, HighLaunchLoseItem,
                    "The kart launches high away from the collision, and loses its items")
            .KINOKO_VALUE(Action, FireSpin, "The kart spins out due to a fireball collision")
            .KINOKO_VALUE(Action, LongCrushLoseItem,
                    "The kart is crushed for 8 seconds and loses its items")
            .KINOKO_VALUE(Action, ShortCrushLoseItem,
                    "The kart is crushed for 4 seconds and loses its items")
            .KINOKO_VALUE(Action, SpinShrink, "The kart spins out and shrinks in size temporarily")
            .KINOKO_VALUE(Action, CrushRespawn, "The kart is crushed and respawns");

    auto action = KINOKO_CLASS(kart, KartAction, "Manages spinouts, launches and crushes");

    KINOKO_ENUM(action, eFlags, "Flags that represent the current state of the active action")
            .KINOKO_VALUE(eFlags, Landing,
                    "The kart has reached the target rotation and is touching the ground")
            .KINOKO_VALUE(eFlags, FlipBounce,
                    "Set once the kart bounces off the floor in between flips")
            .KINOKO_VALUE(eFlags, Rotating,
                    "Set while the kart is rotating due to the current action")
            .KINOKO_VALUE(eFlags, LandingFromFlip, "Touching the ground after a large flip action");

    action.KINOKO_FLAGS_PROP(KartAction, "flags", flags, eFlags,
                  "The flags for the current state of the active action")
            .KINOKO_PROP(KartAction, "current_action", currentAction,
                    "The current action being applied to the kart")
            .KINOKO_PROP(KartAction, "frame", frame,
                    "The number of frames elapsed since the current action started")
            .KINOKO_PROP(KartAction, "priority", priority, "The current action's priority")
            .KINOKO_PROP(KartAction, "crush_action_duration", crushActionDuration,
                    "The total frame duration of the current crush action")
            .KINOKO_PROP(KartAction, "rot_angle", rotAngle,
                    "The accumulated rotation angle of the current spinout or launch")
            .KINOKO_PROP(KartAction, "rot_ang_vel", rotAngVel,
                    "The current per-frame increment to `rot_angle`")
            .KINOKO_PROP(KartAction, "final_rot_angle", finalRotAngle,
                    "The angle at which `rot_angle` stops increasing")
            .KINOKO_PROP(KartAction, "rotation", rotation,
                    "The incremental rotation quaternion applied to the kart")
            .KINOKO_PROP(KartAction, "rot_axis", rotAxis,
                    "The axis that the kart rotates around during launch actions")
            .KINOKO_PROP(KartAction, "rotation_side", rotationSide,
                    "The rotation direction (`1.0` if counter-clockwise, `-1.0` if clockwise)")
            .KINOKO_PROP(KartAction, "decay_rate", decayRate,
                    "The rate that decays `rot_ang_vel` each frame past the slowdown threshold")
            .KINOKO_PROP(KartAction, "decay_rate_delta", decayRateDelta,
                    "The amount subtracted from `decay_rate` past the slowdown threshold")
            .KINOKO_PROP(KartAction, "pitch", pitch,
                    "The current pitch of the kart during a large flip action")
            .KINOKO_PROP(KartAction, "pitch_rot_vel", pitchRotVel,
                    "The current per-frame rate at which the kart's pitch changes")
            .KINOKO_PROP(KartAction, "pitch_traveled", pitchTraveled,
                    "The cumulative pitch traveled so far")
            .KINOKO_PROP(KartAction, "wobble_phase", wobblePhase,
                    "The wobble cycle phase that affects side-to-side rotation mid-flip")
            .KINOKO_PROP(KartAction, "flip_bounce_frames", flipBounceFrames,
                    "The number of frames elapsed in the post-bounce phase of a large flip action")
            .KINOKO_PROP(KartAction, "landing_rot_angle", landingRotAngle,
                    "The rotation angle that must be reached before the kart is allowed to land")
            .KINOKO_PROP(KartAction, "ground_start_launch_timer", groundStartLaunchTimer,
                    "The number of frames elapsed since the start of a ground-start double flip")
            .KINOKO_PROP(KartAction, "launch_dir", launchDir,
                    "The direction that the kart is launched towards")
            .KINOKO_PROP(KartAction, "hit_depth", hitDepth,
                    "The depth of the collision that caused a launch action to start")
            .KINOKO_PROP(KartAction, "collider_velocity", colliderVelocity,
                    "The velocity of the colliding object")
            .KINOKO_PROP(KartAction, "up", up, "The smoothed up vector of the kart");
}

void BindKartPhysics(nb::module_ &kart) {
    KINOKO_CLASS(kart, KartPhysics,
            "The physics \"controller\" layer that sits between higher-level kart logic and the "
            "lower-level `KartDynamics` subsystem. Owns the `KartDynamics` subsystem and the "
            "kart's `CollisionGroup`. Builds and exposes the kart's pose matrix components. "
            "Handles rotation resulting from tricks and landings. Also tracks moving object and "
            "moving road velocity.")
            .KINOKO_PTR_PROP(KartPhysics, "dynamics", dynamics,
                    "The underlying `KartDynamics` subsystem")
            .KINOKO_PROP(KartPhysics, "pose", pose, "The pose matrix of the kart")
            .KINOKO_PTR_PROP(KartPhysics, "hitbox_group", hitboxGroup,
                    "The collision group of the kart")
            .KINOKO_PROP(KartPhysics, "x_axis", xAxis, "The x-axis pose of the kart")
            .KINOKO_PROP(KartPhysics, "y_axis", yAxis, "The y-axis pose of the kart")
            .KINOKO_PROP(KartPhysics, "z_axis", zAxis, "The z-axis pose of the kart")
            .KINOKO_PROP(KartPhysics, "pos", pos, "The last frame's finalized position of the kart")
            .KINOKO_PROP(KartPhysics, "half_length", halfLength,
                    "Half of the kart's largest Z-axis hitbox extent")
            .KINOKO_PROP(KartPhysics, "velocity", velocity,
                    "The last frame's finalized velocity of the kart")
            .KINOKO_PROP(KartPhysics, "moving_obj_vel", movingObjVel,
                    "The velocity of moving objects that the kart is driving on")
            .KINOKO_PROP(KartPhysics, "moving_road_vel", movingRoadVel,
                    "The velocity of moving roads that the kart is driving on")
            .KINOKO_PROP(KartPhysics, "decaying_stunt_rot", decayingStuntRot,
                    "The trick rotation that decays 10% per frame")
            .KINOKO_PROP(KartPhysics, "instantaneous_stunt_rot", instantaneousStuntRot,
                    "The trick rotation applied only for the current frame")
            .KINOKO_PROP(KartPhysics, "stunt_rot", stuntRot, "The combined stunt rotations")
            .KINOKO_PROP(KartPhysics, "decaying_extra_rot", decayingExtraRot,
                    "The corrective rotation that decays 10% per frame")
            .KINOKO_PROP(KartPhysics, "instantaneous_extra_rot", instantaneousExtraRot,
                    "The corrective rotation applied only for the current frame")
            .KINOKO_PROP(KartPhysics, "extra_rot", extraRot, "The combined corrective rotations");
}

void BindKartBody(nb::module_ &kart) {
    KINOKO_CLASS(kart, KartBody,
            "Represents the body of a vehicle. This class owns the `KartPhysics` object for a "
            "kart. It also tracks the current and target sink depth of the kart.")
            .KINOKO_PTR_PROP(KartBody, "physics", physics, "The underlying `KartPhysics` instance")
            .KINOKO_PROP(KartBody, "sink_depth", sinkDepth, "The current sink depth of the kart")
            .KINOKO_PROP(KartBody, "lean_angle", leanAngle,
                    "The lean angle of the kart incurred from drifting, SSMT, or burnout")
            .KINOKO_PROP(KartBody, "target_sink_depth", targetSinkDepth,
                    "The maximum vehicle offset applied downward into collision");
}

void BindKartSub(nb::module_ &kart) {
    KINOKO_CLASS(kart, KartSub,
            "Manages the lifecycle of a few kart subsystems and is responsible for the high-level "
            "two-pass physics calculations")
            .KINOKO_PROP(KartSub, "susp_scale", suspScale, "The suspension scale for the kart")
            .KINOKO_PROP(KartSub, "max_susp_overtravel", maxSuspOvertravel,
                    "The max suspension overtravel across all wheels")
            .KINOKO_PROP(KartSub, "min_susp_overtravel", minSuspOvertravel,
                    "The min suspension overtravel across all wheels")
            .KINOKO_PROP(KartSub, "floor_collision_count", floorCollisionCount,
                    "The number of floors collided this frame by the body or wheels")
            .KINOKO_PROP(KartSub, "moving_obj_collision_count", movingObjCollisionCount,
                    "The number of moving objects collided this frame")
            .KINOKO_PROP(KartSub, "moving_water_collision_count", movingWaterCollisionCount,
                    "The number of moving water collisions this frame")
            .KINOKO_PROP(KartSub, "obj_vel", objVel,
                    "The accumulated road velocity from moving object floor collisions")
            .KINOKO_PROP(KartSub, "side_collision_timer", sideCollisionTimer,
                    "The number of frames to apply movement from wall collision")
            .KINOKO_PROP(KartSub, "col_perpendicularity", colPerpendicularity,
                    "The dot product between floor and colliding wall normals");
}

void BindKartBoost(nb::module_ &kart) {
    using Type = KartBoost::Type;

    auto boost = KINOKO_CLASS(kart, KartBoost,
            "State management for boosts (start boost, mushrooms, mini-turbos)");

    KINOKO_ENUM(boost, Type, "The different types of boosts that can be applied to the kart")
            .KINOKO_VALUE(Type, MiniTurbo, "Boost applied after a drift, race start, or respawn")
            .KINOKO_VALUE(Type, MushroomAndBoostPanel,
                    "Using a mushroom or driving over a boost panel")
            .KINOKO_VALUE(Type, TrickAndZipper,
                    "Boost applied after landing from a trick or a zipper");

    boost.KINOKO_PROP(KartBoost, "multiplier", multiplier, "The current boost multiplier")
            .KINOKO_PROP(KartBoost, "acceleration", acceleration, "The current boost acceleration")
            .KINOKO_PROP(KartBoost, "speed_limit", speedLimit, "The current boost speed limit")
            .def("timer", &KartBoost::timer, nb::arg("type"),
                    "The remaining frames of the boost `type`")
            .def("is_active", &KartBoost::isActive, nb::arg("type"),
                    "Whether the boost `type` is active");
}

void BindKartMove(nb::module_ &kart) {
    using ePadType = KartMove::ePadType;
    using eFlags = KartMove::eFlags;
    using DrivingDirection = KartMove::DrivingDirection;
    using DriftState = KartMove::DriftState;

    auto move = KINOKO_CLASS(kart, KartMove,
            "Responsible for reacting to player inputs and moving the kart. The base class is "
            "constructed for karts, whereas `KartMoveBike` handles bike-specific functionality.");

    KINOKO_ENUM(move, ePadType,
            "Describes the type of boost pad or ramp the kart is interacting with")
            .KINOKO_VALUE(ePadType, BoostPanel, "A boost panel")
            .KINOKO_VALUE(ePadType, BoostRamp, "A boost panel that is trickable")
            .KINOKO_VALUE(ePadType, JumpPad,
                    "A jump pad that bounces the player and drops the kart's speed");

    KINOKO_ENUM(move, eFlags, "Flags used to track various states and conditions of the kart")
            .KINOKO_VALUE(eFlags, Respawned,
                    "Set when Lakitu lets go of the player, cleared when landing")
            .KINOKO_VALUE(eFlags, DriftReset, "Set when a manual drift has been cancelled")
            .KINOKO_VALUE(eFlags, SsmtCharged,
                    "Set after holding a stand-still mini-turbo for 75 frames")
            .KINOKO_VALUE(eFlags, LaunchBoost, "Set if the kart is in a zipper or ramp boost")
            .KINOKO_VALUE(eFlags, SsmtLeeway, "If set, activates SSMT when not pressing A or B")
            .KINOKO_VALUE(eFlags, TrickableSurface, "Set when driving on a trickable surface")
            .KINOKO_VALUE(eFlags, WallBounce,
                    "Set when speed loss from wall collision is > `30.0`");

    KINOKO_ENUM(move, DrivingDirection, "The direction the player is currently driving in")
            .KINOKO_VALUE(DrivingDirection, Forwards, "The kart is driving forwards")
            .KINOKO_VALUE(DrivingDirection, Braking, "The kart is currently braking")
            .KINOKO_VALUE(DrivingDirection, WaitingForBackwards,
                    "Holding reverse but waiting on a 15 frame delay")
            .KINOKO_VALUE(DrivingDirection, Backwards, "The kart is reversing");

    // ChargedMt and ChargingSmt share a value, so Python treats ChargingSmt as an alias
    KINOKO_ENUM(move, DriftState, "Describes the current drift state of the kart")
            .KINOKO_VALUE(DriftState, NotDrifting, "No active drift")
            .KINOKO_VALUE(DriftState, ChargingMt, "Drifting and charging a mini-turbo")
            .KINOKO_VALUE(DriftState, ChargedMt, "Drifting and a mini-turbo has been charged")
            .KINOKO_VALUE(DriftState, ChargingSmt,
                    "Drifting, MT has been charged, and now charging a super MT")
            .KINOKO_VALUE(DriftState, ChargedSmt,
                    "Drifting and a super mini-turbo has been charged");

    move.KINOKO_PTR_PROP(KartMove, "jump", jump, "The `KartJump` subsystem")
            .KINOKO_PTR_PROP(KartMove, "kart_scale", kartScale, "The `KartScale` subsystem")
            .KINOKO_PTR_PROP(KartMove, "half_pipe", halfPipe, "The `KartHalfPipe` subsystem")
            .KINOKO_REF_PROP(KartMove, "burnout", burnout, "The `KartBurnout` subsystem")
            .KINOKO_REF_PROP(KartMove, "boost", boost, "The `KartBoost` subsystem")
            .KINOKO_PROP(KartMove, "drift_state", driftState, "The current drift state of the kart")
            .KINOKO_PROP(KartMove, "mt_charge", mtCharge,
                    "The current mini-turbo charge of the kart")
            .KINOKO_PROP(KartMove, "kcl_speed_factor", kclSpeedFactor,
                    "The current KCL wheel speed factor of the kart")
            .KINOKO_PROP(KartMove, "kcl_rot_factor", kclRotFactor,
                    "The current KCL wheel rotation factor of the kart")
            .KINOKO_PROP(KartMove, "applied_hop_stick_x", getAppliedHopStickX,
                    "The hop direction if the vehicle is traveling fast enough. This is "
                    "`hop_stick_x` if traveling at least 55% of the vehicle's base speed, "
                    "otherwise `0`.")
            .KINOKO_PROP(KartMove, "soft_speed_limit", softSpeedLimit,
                    "The soft speed limit of the kart")
            .KINOKO_PROP(KartMove, "speed", speed, "The current speed of the kart")
            .KINOKO_PROP(KartMove, "acceleration", acceleration,
                    "The current acceleration of the kart")
            .KINOKO_PROP(KartMove, "scale", scale, "The scale of the kart")
            .KINOKO_PROP(KartMove, "hard_speed_limit", hardSpeedLimit,
                    "The hard speed limit of the kart")
            .KINOKO_PROP(KartMove, "smoothed_up", smoothedUp, "The smoothed up vector of the kart")
            .KINOKO_PROP(KartMove, "up", up, "The up vector of the kart")
            .KINOKO_PROP(KartMove, "total_scale", totalScale,
                    "The overall scale factor of the kart")
            .KINOKO_PROP(KartMove, "hitbox_scale", hitboxScale,
                    "The hitbox scale factor of the kart")
            .KINOKO_PROP(KartMove, "dir", dir, "The facing direction vector of the kart")
            .KINOKO_PROP(KartMove, "last_dir", lastDir,
                    "The last facing direction vector of the kart")
            .KINOKO_PROP(KartMove, "int_vel_dir", intVelDir,
                    "The direction of the kart's internal velocity")
            .KINOKO_PROP(KartMove, "smoothed_forward", smoothedForward,
                    "The smoothed forward direction vector of the kart")
            .KINOKO_PROP(KartMove, "speed_ratio_capped", speedRatioCapped,
                    "The capped speed ratio of the kart")
            .KINOKO_PROP(KartMove, "speed_ratio", speedRatio, "The speed ratio of the kart")
            .KINOKO_PROP(KartMove, "floor_collision_count", floorCollisionCount,
                    "The number of kart tires colliding with the floor")
            .KINOKO_PROP(KartMove, "hop_stick_x", hopStickX,
                    "The direction of the active drift hop")
            .KINOKO_PROP(KartMove, "hop_pos_y", hopPosY,
                    "The relative vertical position of the active drift hop")
            .KINOKO_PROP(KartMove, "respawn_boost_timer", respawnBoostTimer,
                    "The remaining duration of the respawn boost")
            .KINOKO_PROP(KartMove, "respawn_post_land_timer", respawnPostLandTimer,
                    "The remaining duration of the respawn boost leniency timer")
            .KINOKO_PROP(KartMove, "lean_rot", leanRot,
                    "The lean rotation of the vehicle (always `0.0` for karts)")
            .KINOKO_FLAGS_PROP(KartMove, "pad_types", padType, ePadType,
                    "The type of jump pad or ramp the kart is interacting with")
            .KINOKO_FLAGS_PROP(KartMove, "flags", flags, eFlags,
                    "The bitfield of movement-related kart flags")
            .KINOKO_PROP(KartMove, "base_speed", baseSpeed,
                    "The base speed for the current character/vehicle stats")
            .KINOKO_PROP(KartMove, "last_speed", lastSpeed, "The kart's speed on the last frame")
            .KINOKO_PROP(KartMove, "speed_drag_multiplier", speedDragMultiplier,
                    "The multiplier that decays speed after 5 frames of airtime")
            .KINOKO_PROP(KartMove, "landing_dir", landingDir,
                    "The facing direction that is snapped on landing")
            .KINOKO_PROP(KartMove, "dir_diff", dirDiff,
                    "The vector that eases `dir` toward the target forward direction")
            .KINOKO_PROP(KartMove, "has_landing_dir", hasLandingDir,
                    "Whether `landing_dir` was set this frame")
            .KINOKO_PROP(KartMove, "outside_drift_angle", outsideDriftAngle,
                    "The facing angle of an outward-drifting vehicle")
            .KINOKO_PROP(KartMove, "landing_angle", landingAngle,
                    "The angle correction that decays after landing")
            .KINOKO_PROP(KartMove, "outside_drift_last_dir", outsideDriftLastDir,
                    "The prior frame's outward-drifting facing direction")
            .KINOKO_PROP(KartMove, "kcl_wheel_speed_factor", kclWheelSpeedFactor,
                    "The minimum speed multiplier of all wheel floor collisions")
            .KINOKO_PROP(KartMove, "kcl_wheel_rot_factor", kclWheelRotFactor,
                    "The minimum rotation multiplier of all wheel floor collisions")
            .KINOKO_PROP(KartMove, "hop_frame", hopFrame,
                    "The timer that prevents subsequent hops until reset")
            .KINOKO_PROP(KartMove, "hop_up", hopUp, "The up vector when the drift hop began")
            .KINOKO_PROP(KartMove, "hop_dir", hopDir,
                    "The direction vector when the drift hop began")
            .KINOKO_PROP(KartMove, "diving_rot", divingRot,
                    "The pitch velocity based on up/down stick inputs")
            .KINOKO_PROP(KartMove, "stand_still_boost_rot", standStillBoostRot,
                    "The pitch velocity during stand-still boost charging")
            .KINOKO_PROP(KartMove, "smt_charge", smtCharge,
                    "The current super mini-turbo charge of the kart")
            .KINOKO_PROP(KartMove, "outside_drift_bonus", outsideDriftBonus,
                    "The bonus added to angular velocity when outside drifting")
            .KINOKO_PROP(KartMove, "zipper_boost_timer", zipperBoostTimer,
                    "The number of frames in the current zipper boost")
            .KINOKO_PROP(KartMove, "zipper_boost_duration", zipperBoostDuration,
                    "The total duration of the active zipper boost")
            .KINOKO_PROP(KartMove, "offroad_invincibility_timer", offroadInvincibilityTimer,
                    "The number of frames until the kart is affected by offroad again")
            .KINOKO_PROP(KartMove, "ssmt_charge", ssmtCharge,
                    "The number of frames spent charging a stand-still mini-turbo")
            .KINOKO_PROP(KartMove, "ssmt_leeway_timer", ssmtLeewayTimer,
                    "The timer that prevents a stand-still mini-turbo reset if the accelerate "
                    "input drops for 1 frame")
            .KINOKO_PROP(KartMove, "ssmt_disable_accel_timer", ssmtDisableAccelTimer,
                    "The counter that tracks the delay before starting to reverse")
            .KINOKO_PROP(KartMove, "real_turn", realTurn, "The \"true\" turn magnitude")
            .KINOKO_PROP(KartMove, "weighted_turn", weightedTurn,
                    "The magnitude and direction of the stick input, based on the kart's stats")
            .KINOKO_PROP(KartMove, "shock_speed_multiplier", shockSpeedMultiplier,
                    "The speed modifier while shocked")
            .KINOKO_PROP(KartMove, "mushroom_boost_timer", mushroomBoostTimer,
                    "The number of frames until the mushroom boost runs out")
            .KINOKO_PROP(KartMove, "shock_timer", shockTimer,
                    "The number of frames remaining in the shocked state")
            .KINOKO_PROP(KartMove, "crush_timer", crushTimer,
                    "The number of frames remaining in the crushed state")
            .KINOKO_PROP(KartMove, "non_zipper_airtime", nonZipperAirtime,
                    "The number of frames of airtime not pertaining to zippers")
            .KINOKO_PROP(KartMove, "jump_pad_min_speed", jumpPadMinSpeed,
                    "The minimum kart travel speed for the current jump pad")
            .KINOKO_PROP(KartMove, "jump_pad_max_speed", jumpPadMaxSpeed,
                    "The maximum kart travel speed for the current jump pad")
            .KINOKO_PROP(KartMove, "jump_pad_boost_multiplier", jumpPadBoostMultiplier,
                    "The speed multiplier when activating the current jump pad")
            .KINOKO_PROP(KartMove, "jump_pad_soft_speed_limit", jumpPadSoftSpeedLimit,
                    "The speed limit when activating the current jump pad")
            .KINOKO_PROP(KartMove, "ramp_boost_timer", rampBoostTimer,
                    "The number of frames remaining in the active ramp boost")
            .KINOKO_PROP(KartMove, "auto_drift_angle", autoDriftAngle,
                    "The lean angle during automatic transmission drifts")
            .KINOKO_PROP(KartMove, "auto_drift_start_frame_counter", autoDriftStartFrameCounter,
                    "The number of frames a drift-worthy stick input has been held")
            .KINOKO_PROP(KartMove, "cannon_length", cannonLength,
                    "The length from the kart's cannon entry to the cannon exit")
            .KINOKO_PROP(KartMove, "cannon_entry_pos", cannonEntryPos,
                    "The position of the kart upon entering a cannon")
            .KINOKO_PROP(KartMove, "cannon_dir", cannonDir,
                    "The direction of the kart while in the cannon")
            .KINOKO_PROP(KartMove, "cannon_orthog", cannonOrthog,
                    "The upward unit vector orthogonal to the cannon direction")
            .KINOKO_PROP(KartMove, "cannon_progress", cannonProgress,
                    "The distance traveled so far in the cannon")
            .KINOKO_PROP(KartMove, "hop_vel_y", hopVelY,
                    "The current relative velocity due to a hop")
            .KINOKO_PROP(KartMove, "time_in_respawn", timeInRespawn,
                    "The number of frames since a respawn snapped the kart's position")
            .KINOKO_PROP(KartMove, "respawn_pre_land_timer", respawnPreLandTimer,
                    "The remaining duration of the respawn boost leniency timer before landing")
            .KINOKO_PROP(KartMove, "bump_timer", bumpTimer,
                    "The cooldown after a small bump collision")
            .KINOKO_PROP(KartMove, "driving_direction", drivingDirection,
                    "The current state of the kart's driving direction")
            .KINOKO_PROP(KartMove, "backwards_allow_counter", backwardsAllowCounter,
                    "The counter that tracks the 15 frame delay before reversing")
            .KINOKO_PROP(KartMove, "raw_turn", rawTurn, "The raw stick magnitude and direction");

    KINOKO_SUBCLASS(kart, KartMoveBike, KartMove,
            "Responsible for reacting to player inputs and moving the kart. This derived class has "
            "specialized behavior for bikes, such as wheelies and leaning. There are also "
            "additional properties that track the bike's unique state.")
            .KINOKO_PROP(KartMoveBike, "lean_rot_cap", leanRotCap, "The maximum leaning rotation")
            .KINOKO_PROP(KartMoveBike, "lean_rot_inc", leanRotInc,
                    "The incrementor for leaning rotation")
            .KINOKO_PROP(KartMoveBike, "wheelie_rot", wheelieRot,
                    "The X-axis rotation from wheeling")
            .KINOKO_PROP(KartMoveBike, "max_wheelie_rot", maxWheelieRot,
                    "The maximum wheelie rotation")
            .KINOKO_PROP(KartMoveBike, "wheelie_frames", wheelieFrames,
                    "The duration of the current wheelie")
            .KINOKO_PROP(KartMoveBike, "wheelie_cooldown", wheelieCooldown,
                    "The number of frames before another wheelie can start")
            .KINOKO_PROP(KartMoveBike, "wheelie_rot_dec", wheelieRotDec,
                    "The wheelie rotation decrementor, used after a wheelie has ended")
            .KINOKO_PROP(KartMoveBike, "auto_hard_stick_x_frames", autoHardStickXFrames,
                    "The timer that cancels wheelies after 15 frames with automatic transmission")
            .KINOKO_PROP(KartMoveBike, "can_wheelie", canWheelie,
                    "Whether the bike is going fast enough to wheelie. The bike can wheelie if it "
                    "is traveling at 30% or more of its base speed stat.");
}

void BindKartState(nb::module_ &kart) {
    KINOKO_CLASS(kart, KartState,
            "Houses various flags and other variables to track the kart's current state. Most "
            "notably, this class is the direct observer of the input state, and sets the "
            "appropriate flags for `KartMove` to act upon the input state. This class also is "
            "responsible for managing calculations of the start boost duration.")
            .KINOKO_PROP(KartState, "is_drifting", isDrifting,
                    "Whether the kart is currently drifting, i.e. `eStatus.DriftManual` or "
                    "`eStatus.DriftAuto` is set")
            .KINOKO_PROP(KartState, "cannon_point_id", cannonPointId,
                    "The ID of the cannon the kart is in")
            .KINOKO_PROP(KartState, "boost_ramp_type", boostRampType,
                    "The type of boost ramp the kart is on, or `-1` if not on a boost ramp")
            .KINOKO_PROP(KartState, "jump_pad_variant", jumpPadVariant,
                    "The variant of the most recent jump pad, or `-1` if none since the last "
                    "respawn")
            .KINOKO_PROP(KartState, "stick_x", stickX,
                    "The X-axis stick input the player is inputting")
            .KINOKO_PROP(KartState, "stick_y", stickY,
                    "The Y-axis stick input the player is inputting")
            .KINOKO_PROP(KartState, "airtime", airtime,
                    "The number of frames the kart has been airborne")
            .KINOKO_PROP(KartState, "up", up,
                    "The up direction vector of the kart based on collision normals")
            .KINOKO_PROP(KartState, "soft_wall_nrm", softWallNrm,
                    "The direction of the soft wall collision")
            .KINOKO_PROP(KartState, "start_boost_charge", startBoostCharge,
                    "The current start boost charge")
            .KINOKO_PROP(KartState, "wall_bonk_timer", wallBonkTimer, "The wall bonk timer")
            .KINOKO_PROP(KartState, "trickable_timer", trickableTimer,
                    "The trickable grace period timer")
            .KINOKO_PROP(KartState, "hwg_timer", hwgTimer,
                    "The number of frames remaining for the \"Horizontal Wall Glitch\" state")
            .KINOKO_PROP(KartState, "half_pipe_invisibility_timer", halfPipeInvisibilityTimer,
                    "The number of frames remaining to ignore invisible wall collision")
            .KINOKO_PROP(KartState, "start_boost_idx", startBoostIdx,
                    "The index used to map `start_boost_charge` to a start boost duration. `5` "
                    "represents the max start boost. If a burnout occurs, this value is set to the "
                    "max 64-bit integer.")
            .KINOKO_FLAGS_PROP(KartState, "status", status, eStatus,
                    "The current status flags of the kart");
}

void BindKartDynamics(nb::module_ &kart) {
    KINOKO_CLASS(kart, KartDynamics, "State management for most components of a kart's physics")
            .KINOKO_PROP(KartDynamics, "inv_inertia_tensor", invInertiaTensor,
                    "The inverse inertia tensor of the kart")
            .KINOKO_PROP(KartDynamics, "ang_vel0_factor", angVel0Factor,
                    "The dampener applied to `ang_vel0`")
            .KINOKO_PROP(KartDynamics, "pos", pos, "The position of the kart")
            .KINOKO_PROP(KartDynamics, "velocity", velocity,
                    "The current velocity of the kart (the sum of internal and external "
                    "velocities)")
            .KINOKO_PROP(KartDynamics, "gravity", gravity, "Gravitational acceleration on the kart")
            .KINOKO_PROP(KartDynamics, "int_vel", intVel, "The internal velocity of the kart")
            .KINOKO_PROP(KartDynamics, "main_rot", mainRot, "Main rotation quaternion of the kart")
            .KINOKO_PROP(KartDynamics, "full_rot", fullRot, "The combined kart rotation quaternion")
            .KINOKO_PROP(KartDynamics, "total_force", totalForce, "Total force applied on the kart")
            .KINOKO_PROP(KartDynamics, "ext_vel", extVel, "The external velocity of the kart")
            .KINOKO_PROP(KartDynamics, "ang_vel0", angVel0,
                    "The angular velocity induced from `total_torque`")
            .KINOKO_PROP(KartDynamics, "moving_obj_vel", movingObjVel,
                    "The velocity induced from moving objects")
            .KINOKO_PROP(KartDynamics, "moving_road_vel", movingRoadVel,
                    "The velocity induced from moving water")
            .KINOKO_PROP(KartDynamics, "ang_vel2", angVel2,
                    "The main component of angular velocity")
            .KINOKO_PROP(KartDynamics, "heading_ext_vel", headingExtVel,
                    "The forward/backward component of `ext_vel`")
            .KINOKO_PROP(KartDynamics, "inertia_tensor", inertiaTensor,
                    "The resistance to rotational change, as a 3x3 matrix")
            .KINOKO_PROP(KartDynamics, "acceleration", acceleration,
                    "The acceleration, which is basically `total_force`")
            .KINOKO_PROP(KartDynamics, "speed_norm", speedNorm,
                    "The min of the max speed and the magnitude of `velocity`")
            .KINOKO_PROP(KartDynamics, "total_torque", totalTorque,
                    "The torque from linear motion and rotation")
            .KINOKO_PROP(KartDynamics, "stunt_rot", stuntRot, "The rotation from trick animations")
            .KINOKO_PROP(KartDynamics, "extra_rot", extraRot,
                    "The rotation from automatic drifts and actions")
            .KINOKO_PROP(KartDynamics, "up", up, "The unit vector pointing up from the vehicle")
            .KINOKO_PROP(KartDynamics, "stabilization_factor", stabilizationFactor,
                    "The scalar for damping the main rotation")
            .KINOKO_PROP(KartDynamics, "stabilize_up", stabilizeUp,
                    "The bike-only target up vector used for stabilization")
            .KINOKO_PROP(KartDynamics, "ang_vel0_y_factor", angVel0YFactor,
                    "The scalar for damping angular velocity")
            .KINOKO_PROP(KartDynamics, "scale", scale, "The kart's current per-axis scale")
            .KINOKO_PROP(KartDynamics, "is_force_upright", isForceUpright,
                    "Whether the vehicle is being returned to an upwards orientation")
            .KINOKO_PROP(KartDynamics, "no_gravity", noGravity,
                    "Whether gravity is disabled while respawning")
            .KINOKO_PROP(KartDynamics, "kill_ext_vel_y", killExtVelY,
                    "Whether external velocity is capped at zero");
}

void BindKartObjectProxy(nb::module_ &kart) {
    static constexpr auto CheckTireIdx = [](const KartObjectProxy &kart, u16 idx) {
        CheckIdx(idx, kart.tireCount());
    };

    auto WheelPos = [](const KartObjectProxy &self, u16 idx) {
        CheckTireIdx(self, idx);
        return self.wheelPos(idx);
    };

    auto WheelEdgePos = [](const KartObjectProxy &self, u16 idx) {
        CheckTireIdx(self, idx);
        return self.wheelEdgePos(idx);
    };

    auto TirePhysics = [](const KartObjectProxy &self, u16 idx) {
        CheckTireIdx(self, idx);
        return self.tirePhysics(idx);
    };

    auto SuspensionPhysics = [](const KartObjectProxy &self, u16 idx) {
        CheckTireIdx(self, idx);
        return self.suspensionPhysics(idx);
    };

    auto TireCollisionData = [](const KartObjectProxy &self, u16 idx) {
        CheckTireIdx(self, idx);
        return &self.collisionData(idx);
    };

    KINOKO_CLASS(kart, KartObjectProxy,
            "Base class for most kart-related objects. Acts as a shared access hub for all "
            "subsystems, so that each subsystem can easily access the other subsystems.")
            .KINOKO_PTR_PROP(KartObjectProxy, "move", move, "The kart's `KartMove` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "state", state, "The kart's `KartState` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "dynamics", dynamics, "The `KartDynamics` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "jump", jump, "The kart's `KartJump` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "half_pipe", halfPipe, "The `KartHalfPipe` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "action", action, "The kart's `KartAction` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "body", body, "The kart's `KartBody` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "collide", collide, "The `KartCollide` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "collision_group", collisionGroup,
                    "The kart's `CollisionGroup` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "param", param, "The kart's `KartParam` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "physics", physics, "The `KartPhysics` subsystem")
            .KINOKO_PTR_PROP(KartObjectProxy, "sub", sub, "The kart's `KartSub` subsystem")
            .KINOKO_REF_PROP(KartObjectProxy, "bsp", bsp, "The kart's `BSP` data")
            .KINOKO_PTR_PROP(KartObjectProxy, "inputs", inputs, "The kart's `KPad` subsystem")
            .KINOKO_PROP(KartObjectProxy, "pos", pos,
                    "The kart's position from the `KartDynamics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "prev_pos", prevPos,
                    "The kart's previous position from the `KartPhysics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "main_rot", mainRot,
                    "The kart's main rotation quaternion from the `KartDynamics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "full_rot", fullRot,
                    "The kart's full rotation quaternion from the `KartDynamics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "velocity", velocity,
                    "The kart's overall velocity vector from the `KartDynamics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "ext_vel", extVel,
                    "The kart's external velocity vector from the `KartDynamics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "int_vel", intVel,
                    "The kart's internal velocity vector from the `KartDynamics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "ang_vel2", angVel2,
                    "The main component of the kart's angular velocity from the `KartDynamics` "
                    "subsystem")
            .KINOKO_PROP(KartObjectProxy, "speed", speed,
                    "The kart's speed from the `KartMove` subsystem")
            .KINOKO_PROP(KartObjectProxy, "acceleration", acceleration,
                    "The kart's acceleration from the `KartMove` subsystem")
            .KINOKO_PROP(KartObjectProxy, "soft_speed_limit", softSpeedLimit,
                    "The kart's soft speed limit from the `KartMove` subsystem")
            .KINOKO_PROP(KartObjectProxy, "speed_ratio", speedRatio,
                    "The kart's speed ratio from the `KartMove` subsystem")
            .KINOKO_PROP(KartObjectProxy, "speed_ratio_capped", speedRatioCapped,
                    "The kart's capped speed ratio from the `KartMove` subsystem")
            .KINOKO_PROP(KartObjectProxy, "component_x_axis", componentXAxis,
                    "The local X-axis direction vector from the `KartPhysics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "component_y_axis", componentYAxis,
                    "The local Y-axis direction vector from the `KartPhysics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "component_z_axis", componentZAxis,
                    "The local Z-axis direction vector from the `KartPhysics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "body_right", bodyRight,
                    "The right direction vector of the kart's body, computed from the pose matrix")
            .KINOKO_PROP(KartObjectProxy, "body_up", bodyUp,
                    "The up direction vector of the kart's body, computed from the pose matrix")
            .KINOKO_PROP(KartObjectProxy, "body_forward", bodyForward,
                    "The forward direction of the kart's body, computed from the pose matrix")
            .KINOKO_PROP(KartObjectProxy, "scale", scale,
                    "The kart's scale vector from the `KartMove` subsystem")
            .KINOKO_PROP(KartObjectProxy, "pose", pose,
                    "The kart's pose matrix from the `KartPhysics` subsystem")
            .KINOKO_PROP(KartObjectProxy, "is_bike", isBike, "Whether the vehicle is a bike")
            .KINOKO_PROP(KartObjectProxy, "vehicle_type", vehicleType,
                    "The `KartParam.Stats.DriftType` of the kart from its parameters")
            .KINOKO_PROP(KartObjectProxy, "susp_count", suspCount,
                    "The number of suspensions in the kart from the `KartParam` subsystem")
            .KINOKO_PROP(KartObjectProxy, "tire_count", tireCount,
                    "The number of tires in the kart from the `KartParam` subsystem")
            .KINOKO_PROP(KartObjectProxy, "is_post_respawn", isPostRespawn,
                    "Whether the kart has landed from a respawn and is either in the boost grace "
                    "period or is currently in a respawn boost")
            .KINOKO_PROP(KartObjectProxy, "wall_kcl_type", wallKclType,
                    "The `KColType` of the closest colliding wall")
            .KINOKO_PROP(KartObjectProxy, "wall_kcl_variant", wallKclVariant,
                    "The KCL variant of the closest colliding wall")
            .KINOKO_PROP(KartObjectProxy, "hop_stick_x", hopStickX,
                    "The X-axis hop direction input from the `KartMove` subsystem")
            .KINOKO_FLAGS_PROP(KartObjectProxy, "status", status, eStatus,
                    "The kart's status bitfield")
            .def("wheel_pos", WheelPos, nb::arg("idx"),
                    "The position of the kart's wheel at index `idx`")
            .def("wheel_edge_pos", WheelEdgePos, nb::arg("idx"),
                    "The position of the edge of the kart's wheel at index `idx`")
            .def("tire_physics", TirePhysics, nb::arg("idx"), nb::rv_policy::reference,
                    "The `WheelPhysics` subsystem for the tire at index `idx`")
            .def("suspension_physics", SuspensionPhysics, nb::arg("idx"), nb::rv_policy::reference,
                    "The `KartSuspensionPhysics` subsystem at index `idx`")
            .KINOKO_REF_PROP(KartObjectProxy, "collision_data", collisionData,
                    "The `CollisionData` instance for the kart's body")
            .def("tire_collision_data", TireCollisionData, nb::arg("idx"), nb::rv_policy::reference,
                    "The `CollisionData` for the tire at index `idx`");
}

void BindKartObjectAndManager(nb::module_ &kart) {
    auto GetKartObject = [](size_t idx) {
        CheckPlayerIdx(idx);
        return Singleton<KartObjectManager>().object(idx);
    };

    KINOKO_SUBCLASS(kart, KartObject, KartObjectProxy, "The highest level abstraction for a kart");

    KINOKO_CLASS(kart, KartObjectManager,
            "Manages the lifecycle and per-frame calculation of `KartObject` objects")
            .def_static("object", GetKartObject, nb::arg("idx") = 0, nb::rv_policy::reference,
                    "The `KartObject` for the player at index `idx`");
}

} // namespace

void BindKart(nb::module_ &kart) {
    BindStatus(kart);
    BindTrick(kart);
    BindKartJump(kart);
    BindKartHalfPipe(kart);
    BindKartScale(kart);
    BindKartSuspensionPhysics(kart);
    BindKartBurnout(kart);
    BindBSP(kart);
    BindKartCameraParam(kart);
    BindKartParam(kart);
    BindCollisionData(kart);
    BindHitbox(kart);
    BindCollisionGroup(kart);
    BindKartPullPath(kart);
    BindKartCollide(kart);
    BindKartAction(kart);
    BindKartPhysics(kart);
    BindKartBody(kart);
    BindKartSub(kart);
    BindKartBoost(kart);
    BindKartMove(kart);
    BindKartState(kart);
    BindKartDynamics(kart);
    BindKartObjectProxy(kart);
    BindKartObjectAndManager(kart);
}

} // namespace Kinoko::Bindings
