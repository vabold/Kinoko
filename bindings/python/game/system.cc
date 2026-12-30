// source/game/system -> kinoko.system

#include "Bindings.hh"

#include <game/system/KPadDirector.hh>
#include <game/system/KPadGhostButtonsStream.hh>
#include <game/system/RaceConfig.hh>
#include <game/system/RaceManager.hh>

#include <nanobind/stl/array.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>

#include <egg/core/Decomp.hh>

namespace Kinoko::Bindings {

void CheckPlayerIdx(size_t idx) {
    const auto &raceConfig = Singleton<System::RaceConfig>();
    if (idx >= raceConfig.raceScenario().playerCount) {
        throw std::out_of_range("There is no player with that index");
    }
}

namespace {

using namespace System;

enum class ButtonMask : u16 {
    Accelerate = 1 << static_cast<int>(eButton::Accelerate),
    Brake = 1 << static_cast<int>(eButton::Brake),
    Item = 1 << static_cast<int>(eButton::Item),
    Drift = 1 << static_cast<int>(eButton::Drift),
};

// One frame of controller inputs, in the form KHostSystem.set_inputs_raw_stick() takes
struct ControllerInput {
    u8 buttons;
    u8 stickXRaw;
    u8 stickYRaw;
    Trick trick;

    std::string ButtonsRepr() const {
        u8 remaining = buttons;
        std::string result;
        for (ButtonMask mask : EnumMembers<ButtonMask>()) {
            auto bit = static_cast<u8>(mask);
            if (remaining & bit) {
                nb::str name(nb::cast(mask).attr("name"));
                result += std::format("{}eButton.{}", result.empty() ? "" : "|", name.c_str());
                remaining = static_cast<u8>(remaining & ~bit);
            }
        }

        // Bits that aren't a known button, so they aren't hidden
        if (remaining != 0 || result.empty()) {
            result += std::format("{}{}", result.empty() ? "" : "|", remaining);
        }

        return result;
    }

    std::string repr() const {
        nb::str trickRepr = nb::repr(nb::cast(trick));
        return std::format("ControllerInput(buttons={}, stick_x_raw={}, stick_y_raw={}, trick={})",
                ButtonsRepr(), stickXRaw, stickYRaw, trickRepr.c_str());
    }
};

std::vector<ControllerInput> DecodeGhostInputs(const u8 *inputs) {
    constexpr u32 SEQUENCE_SIZE = 0x2;

    auto RawToTrick = [](u8 trickRaw) {
        switch (trickRaw >> 4) {
        case 1:
            return Trick::Up;
        case 2:
            return Trick::Down;
        case 3:
            return Trick::Left;
        case 4:
            return Trick::Right;
        default:
            return Trick::None;
        };
    };

    EGG::RamStream stream(inputs, RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE);
    u16 faceCount = stream.read_u16();
    u16 directionCount = stream.read_u16();
    u16 trickCount = stream.read_u16();
    stream.skip(2);

    KPadGhostFaceButtonsStream face;
    KPadGhostDirectionButtonsStream direction;
    KPadGhostTrickButtonsStream trick;
    std::array<std::pair<KPadGhostButtonsStream *, u16>, 3> streams = {{
            {&face, faceCount},
            {&direction, directionCount},
            {&trick, trickCount},
    }};

    // The same initial state as KPadGhostController::reset()
    for (auto [buttonsStream, count] : streams) {
        buttonsStream->buffer = stream.split(count * SEQUENCE_SIZE);
        buttonsStream->currentSequence = 0;
        buttonsStream->readSequenceFrames = 0;
        buttonsStream->state = 1;
    }

    std::vector<ControllerInput> frames;
    while (face.state == 1 || direction.state == 1 || trick.state == 1) {
        u8 buttons = face.readFrame();
        u8 sticks = direction.readFrame();
        u8 trickRaw = trick.readFrame();
        frames.push_back({buttons, static_cast<u8>(sticks >> 4 & 0xF),
                static_cast<u8>(sticks & 0xF), RawToTrick(trickRaw)});
    }

    return frames;
}

// Inherits from RawGhostFile and GhostFile to avoid needing to define lambdas to access getters
struct LoadedGhost : private RawGhostFile, public GhostFile {
    LoadedGhost(std::span<const u8> rkg)
        : RawGhostFile(rkg),
          GhostFile(static_cast<const RawGhostFile &>(*this)),
          inputs(DecodeGhostInputs(GhostFile::inputs())) {}

    const std::vector<ControllerInput> inputs;
};

// Reads the next byte of Yaz-compressed data, or throws if the data ends early
u8 NextYazByte(const u8 *src, size_t size, size_t &idx) {
    if (idx >= size) {
        throw std::invalid_argument("The ghost's compressed input data is truncated");
    }
    return src[idx++];
}

// Walks Yaz-compressed data without writing it, so that malformed data raises instead of reaching
// the PANIC in EGG::Decomp::DecodeSZS()
void CheckYaz(const u8 *src, size_t size, s32 expandSize) {
    size_t srcIdx = 0x10;
    u8 code = 0;
    u8 byte = 0;

    for (s32 destIdx = 0; destIdx < expandSize; code >>= 1) {
        if (!code) {
            code = 0x80;
            byte = NextYazByte(src, size, srcIdx);
        }

        if (byte & code) {
            NextYazByte(src, size, srcIdx);
            ++destIdx;
            continue;
        }

        s32 dist = NextYazByte(src, size, srcIdx) << 8;
        dist |= NextYazByte(src, size, srcIdx);
        s32 runSrcIdx = destIdx - (dist & 0xfff);
        s32 runLen = (dist >> 12) == 0 ? NextYazByte(src, size, srcIdx) + 0x12 : (dist >> 12) + 2;
        if (runSrcIdx < 1 || destIdx + runLen > expandSize) {
            throw std::invalid_argument("The ghost's compressed input data is malformed");
        }
        destIdx += runLen;
    }
}

void CheckRkg(nb::bytes data) {
    const u8 *src = static_cast<const u8 *>(data.data());
    size_t size = data.size();

    if (size < RKG_HEADER_SIZE) {
        throw std::invalid_argument("The data is too short to be an RKG file");
    }

    if (size > RKG_MAX_FILE_SIZE) {
        throw std::invalid_argument("The data is too long to be an RKG file");
    }

    if (!RawGhostFile::IsValid({src, size})) {
        throw std::invalid_argument("Invalid RKG header");
    }

    std::array<u8, RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE> decoded{};
    std::span<const u8> inputs;

    if (RawGhostFile::IsCompressed({src, size})) {
        // The header is followed by the compressed size (4 bytes), then the Yaz data
        constexpr size_t YAZ_OFFSET = RKG_HEADER_SIZE + 0x4;
        if (size < YAZ_OFFSET + 0x10) {
            throw std::invalid_argument("The ghost's compressed input data is truncated");
        }

        // RawGhostFile::decompress() panics if the compressed size runs past the end of the file
        u32 compressedSize = form<u32>(src + RKG_HEADER_SIZE);
        if (compressedSize > size - YAZ_OFFSET) {
            throw std::invalid_argument("The ghost's compressed size is larger than the file");
        }

        const u8 *yaz = src + YAZ_OFFSET;
        s32 expandSize = EGG::Decomp::GetExpandSize({yaz, size - YAZ_OFFSET});
        if (expandSize <= 0 ||
                static_cast<u32>(expandSize) > RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE) {
            throw std::invalid_argument("The ghost's compressed input data has an invalid size");
        }

        // RawGhostFile::decompress() only lets DecodeSZS() read compressedSize bytes
        CheckYaz(yaz, compressedSize, expandSize);

        // CheckYaz() guarantees that this doesn't panic
        EGG::Decomp::DecodeSZS({yaz, compressedSize}, decoded);
        inputs = {decoded.data(), static_cast<size_t>(expandSize)};
    } else {
        // A full-size file ends with a CRC-32, which isn't part of the input data
        inputs = {src + RKG_HEADER_SIZE,
                std::min(size - RKG_HEADER_SIZE, RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE)};
    }

    // RawGhostFile::init() panics if a stream is empty or the sequences don't fit in the input data
    if (!RawGhostFile::IsInputDataValid(inputs)) {
        throw std::invalid_argument(
                "The ghost has an empty input stream or more sequences than input data");
    }
}

void BindRaceConfig(nb::module_ &system) {
    using Player = RaceConfig::Player;
    using Type = Player::Type;
    using Scenario = RaceConfig::Scenario;

    auto RaceScenario = []() { return &Singleton<RaceConfig>().raceScenario(); };

    auto raceConfig = KINOKO_CLASS(system, RaceConfig,
            "Houses the configuration for the current race and all players");
    auto player = KINOKO_CLASS(raceConfig, Player, "Represents a player participating in the race");

    KINOKO_ENUM(player, Type, "Describes the type of a player")
            .KINOKO_VALUE(Type, Local)
            .KINOKO_VALUE(Type, Ghost)
            .value("NoPlayer", Type::None);

    player.def_ro("character", &Player::character, "The character used by the player")
            .def_ro("vehicle", &Player::vehicle, "The vehicle used by the player")
            .def_ro("type", &Player::type, "The type of this player")
            .def_ro("drift_is_auto", &Player::driftIsAuto,
                    "`True` if the player is using Auto transmission, `False` if Manual");

    KINOKO_CLASS(raceConfig, Scenario, "Information about the race configuration")
            .def_ro("players", &Scenario::players, "List of players in the current race")
            .def_ro("player_count", &Scenario::playerCount, "The number of players")
            .def_ro("course", &Scenario::course, "The course that the race is occurring on");

    raceConfig.def_static("race_scenario", RaceScenario, nb::rv_policy::reference,
            "The current race's configuration info");
}

void BindInputs(nb::module_ &system) {
    auto PlayerInput = []() -> const KPad * { return &Singleton<KPadDirector>().playerInput(); };
    auto ButtonBits = [](const RaceInputState &self) { return self.buttons.getDirect(); };

    auto HostController = []() -> const KPadController * {
        return Singleton<KPadDirector>().hostController();
    };

    KINOKO_ENUM(system, Trick, "The type of trick input")
            .value("NoTrick", Trick::None)
            .KINOKO_VALUE(Trick, Up)
            .KINOKO_VALUE(Trick, Down)
            .KINOKO_VALUE(Trick, Left)
            .KINOKO_VALUE(Trick, Right);

    nb::enum_<ButtonMask>(system, "eButton", nb::is_arithmetic(),
            "Bitmasks of the controller face buttons. The values are bit indices which can be "
            "ANDed with `RaceInputState.buttons` or ORed together for `KHostSystem.set_inputs()`.")
            .KINOKO_VALUE(ButtonMask, Accelerate)
            .KINOKO_VALUE(ButtonMask, Brake)
            .KINOKO_VALUE(ButtonMask, Item)
            .KINOKO_VALUE(ButtonMask, Drift,
                    "A fake button that is set from the start of a drift hop until `Accelerate` or "
                    "`Brake` is released. Setting it manually can cause the ghost to perform a "
                    "standstill hop, which isn't possible in a live race. To prevent this from "
                    "occurring, the Drift input is ignored when setting inputs with "
                    "`KHostSystem`.");

    KINOKO_ENUM(system, ControlSource, "The type of controller")
            .KINOKO_VALUE(ControlSource, Unknown)
            .KINOKO_VALUE(ControlSource, Core, "WiiMote")
            .KINOKO_VALUE(ControlSource, Freestyle, "WiiMote + Nunchuk")
            .KINOKO_VALUE(ControlSource, Classic)
            .KINOKO_VALUE(ControlSource, Gamecube)
            .KINOKO_VALUE(ControlSource, Ghost, "The inputs are driven by the ghost data")
            .KINOKO_VALUE(ControlSource, AI, "CPU player controller")
            .KINOKO_VALUE(ControlSource, Host, "Controls are set via `KHostSystem`");

    KINOKO_CLASS(system, RaceInputState, "Represents the current state of controller inputs")
            .def_prop_ro("buttons", ButtonBits,
                    "The face buttons being pressed, as a bitfield of `eButton` masks")
            .def_ro("stick", &RaceInputState::stick,
                    "The X and Y stick positions, which are floats in the range `[-1.0, 1.0]`")
            .def_ro("trick", &RaceInputState::trick, "The current trick input")
            .KINOKO_PROP(RaceInputState, "is_valid", isValid,
                    "Whether the current controller state is valid")
            .KINOKO_PROP(RaceInputState, "is_buttons_valid", isButtonsValid,
                    "`True` unless any undefined bits were set in the buttons bitfield")
            .KINOKO_PROP(RaceInputState, "is_trick_valid", isTrickValid,
                    "`True` unless an invalid value was set for the trick input");

    KINOKO_CLASS(system, KPadController,
            "An abstraction for a controller state, which wraps around `RaceInputState` which "
            "stores the current inputs")
            .KINOKO_PROP(KPadController, "control_source", controlSource,
                    "The source of controller input")
            .KINOKO_REF_PROP(KPadController, "race_input_state", raceInputState,
                    "The current inputs in the race")
            .KINOKO_PROP(KPadController, "drift_is_auto", driftIsAuto,
                    "`True` if the player is using Auto transmission, `False` for Manual");

    KINOKO_CLASS(system, KPad,
            "A wrapper class which owns a `KPadController` and the current and previous frames' "
            "`RaceInputState`")
            .KINOKO_REF_PROP(KPad, "current_state", currentState, "The current frame's input state")
            .KINOKO_REF_PROP(KPad, "last_state", lastState, "The last frame's input state")
            .KINOKO_PROP(KPad, "drift_is_auto", driftIsAuto,
                    "`True` if the player is using Auto transmission, `False` for Manual");

    KINOKO_CLASS(system, KPadDirector,
            "Singleton instance which manages controllers and race inputs every frame")
            .def_static("player_input", PlayerInput, nb::rv_policy::reference,
                    "Gets the `KPad` instance for the player")
            .def_static("host_controller", HostController, nb::rv_policy::reference,
                    "Gets the `KPadController` that the `KHostSystem` interfaces with");
}

void BindGhost(nb::module_ &system) {
    auto InitGhost = [](LoadedGhost *self, nb::bytes data) {
        CheckRkg(data);
        new (self) LoadedGhost({static_cast<const u8 *>(data.data()), data.size()});
    };

    KINOKO_CLASS(system, ControllerInput,
            "One frame of controller inputs. The fields are the arguments of "
            "`KHostSystem.set_inputs_raw_stick()`")
            .def_ro("buttons", &ControllerInput::buttons,
                    "A bitfield of the face buttons defined in `eButton`")
            .def_ro("stick_x_raw", &ControllerInput::stickXRaw,
                    "The X-axis stick position, an integer in the range `[0, 14]`")
            .def_ro("stick_y_raw", &ControllerInput::stickYRaw,
                    "The Y-axis stick position, an integer in the range `[0, 14]`")
            .def_ro("trick", &ControllerInput::trick, "The trick input")
            .def("__repr__", &ControllerInput::repr);

    nb::class_<LoadedGhost>(system, "GhostFile", "A ghost (.rkg) file")
            .def("__init__", InitGhost, nb::arg("data"),
                    "Parses the contents of a .rkg file, compressed or not. Raises "
                    "`ValueError` if the file is invalid")
            .KINOKO_PROP(LoadedGhost, "race_timer", raceTimer, "The final time of the ghost")
            .KINOKO_PROP(LoadedGhost, "lap_timers", lapTimers, "List of lap splits")
            .KINOKO_PROP(LoadedGhost, "character", character, "The character used by the ghost")
            .KINOKO_PROP(LoadedGhost, "vehicle", vehicle, "The vehicle used by the ghost")
            .KINOKO_PROP(LoadedGhost, "course", course, "The course the ghost was set on")
            .KINOKO_PROP(LoadedGhost, "drift_is_auto", driftIsAuto,
                    "`True` if the ghost is using Auto transmission, `False` for Manual")
            .def_ro("inputs", &LoadedGhost::inputs,
                    "Gets a list of the ghost's inputs for every frame");
}

void BindTimer(nb::module_ &system) {
    auto TimerEq = [](const Timer &self, nb::handle other) {
        if (!nb::isinstance<Timer>(other)) {
            throw nb::type_error(
                    std::format("Cannot compare Timer with {}", nb::type_name(other.type()).c_str())
                            .c_str());
        }
        return self == nb::cast<const Timer &>(other);
    };

    auto TimerFmt = [](const Timer &t) {
        return std::format("{}:{:02}.{:03}", t.min, t.sec, t.mil);
    };

    KINOKO_CLASS(system, Timer, "Timer object that stores minutes, seconds, and milliseconds")
            .def_ro("min", &Timer::min)
            .def_ro("sec", &Timer::sec)
            .def_ro("mil", &Timer::mil)
            .def_ro("valid", &Timer::valid, "Whether the timer has been initialized")
            .def("__eq__", TimerEq, nb::arg("other").none())
            .def("__repr__", TimerFmt, "Writes out the timer in the format `M:SS.mmm`");

    KINOKO_CLASS(system, TimerManager, "Manages the race timer")
            .KINOKO_PROP(TimerManager, "current_timer", currentTimer,
                    "The current race time elapsed")
            .KINOKO_PROP(TimerManager, "frame_counter", frameCounter,
                    "The number of frames elapsed in the race")
            .KINOKO_PROP(TimerManager, "started", started,
                    "Whether the countdown has ended and the race has started");
}

void BindRandom(nb::module_ &system) {
    KINOKO_CLASS(system, Random, "The game's Random Number Generator state manager")
            .KINOKO_PROP(Random, "val", val, "The current value of the RNG state")
            .KINOKO_PROP(Random, "seed", seed, "The starting seed for the RNG state machine");
}

void BindRaceManager(nb::module_ &system) {
    using Player = RaceManager::Player;
    using Stage = RaceManager::Stage;

    auto PlayerLapSplit = [](const Player &self, size_t lap) {
        if (lap < 1 || lap > 3) {
            throw std::out_of_range("lap must be 1, 2 or 3");
        }

        return self.getLapSplit(lap);
    };

    auto raceManager = KINOKO_CLASS(system, RaceManager,
            "Singleton that manages the race and lap times, player information including lap "
            "progress, and the RNG state machine");

    KINOKO_ENUM(raceManager, Stage, "Describes the different phases of the race")
            .KINOKO_VALUE(Stage, Intro, "Fade-in and camera pan")
            .KINOKO_VALUE(Stage, Countdown, "The countdown before the race starts")
            .KINOKO_VALUE(Stage, Race, "The race is active, after the countdown")
            .KINOKO_VALUE(Stage, FinishLocal, "The local player has finished")
            .KINOKO_VALUE(Stage, FinishGlobal, "All players have finished");

    KINOKO_CLASS(raceManager, Player, "Represents a player participating in the race")
            .KINOKO_PROP(Player, "checkpoint_id", checkpointId,
                    "The current checkpoint ID that the player is in")
            .KINOKO_PROP(Player, "race_completion", raceCompletion,
                    "The player's overall progression through the race, with the integer component "
                    "representing the number of laps and the decimal representing progress through "
                    "the current lap")
            .KINOKO_PROP(Player, "jugem_id", jugemId, "The current respawn point ID")
            .KINOKO_PROP(Player, "driving_wrong_way", drivingWrongWay,
                    "`True` if the player is considered to be driving the wrong way")
            .KINOKO_PROP(Player, "current_lap", currentLap, "The lap the player is currently on")
            .KINOKO_PROP(Player, "lap_completion", lapCompletion,
                    "The fraction of the current lap completed")
            .KINOKO_PROP(Player, "max_lap", maxLap,
                    "The highest lap the player has reached thus far")
            .KINOKO_PROP(Player, "max_kcp", maxKcp,
                    "The highest key checkpoint ID reached this lap")
            .KINOKO_PROP(Player, "checkpoint_factor", checkpointFactor,
                    "The proportion of the lap represented by the current checkpoint")
            .KINOKO_PROP(Player, "checkpoint_start_lap_completion", checkpointStartLapCompletion,
                    "The lap completion at the current checkpoint's start")
            .KINOKO_PROP(Player, "lap_timers", lapTimers,
                    "Gets a list of the total race time at the moment each lap was completed. "
                    "List elements are invalid timers if that index's lap has not been completed.")
            .KINOKO_PROP(Player, "race_timer", raceTimer,
                    "Gets the player's final race time. This timer is invalid until the race "
                    "actually finishes.")
            .KINOKO_PTR_PROP(Player, "inputs", inputs, "Gets the player's `KPad` instance")
            .def("lap_split", PlayerLapSplit, nb::arg("lap"),
                    "Gets the lap split time for the provided 1-indexed `lap`");

    raceManager.KINOKO_STATIC(RaceManager, "stage", stage, "The current stage of the race")
            .KINOKO_STATIC(RaceManager, "is_stage_reached", isStageReached, nb::arg("stage"),
                    "Helper function that checks whether the provided `stage` has been reached")
            .KINOKO_STATIC(RaceManager, "countdown_timer", getCountdownTimer,
                    "The number of frames remaining in the countdown stage")
            .KINOKO_STATIC(RaceManager, "timer", timer,
                    "The number of frames elapsed since the countdown, including the race")
            .KINOKO_STATIC(RaceManager, "intro_timer", introTimer,
                    "The number of frames elapsed before the countdown, maxed at `172`")
            .KINOKO_STATIC_REF(RaceManager, "player", player, "Gets the player instance")
            .KINOKO_STATIC_REF(RaceManager, "timer_manager", timerManager,
                    "Gets the timer manager associated with the race")
            .KINOKO_STATIC_REF(RaceManager, "jugem_point", jugemPoint,
                    "Gets the `MapdataJugemPoint` object associated with the player's current "
                    "`jugem_id`")
            .def_static(
                    "random", []() { return &Singleton<RaceManager>().random(); },
                    nb::rv_policy::reference,
                    "Gets the instance of the RNG state machine associated with this race");
}

} // namespace

void BindSystem(nb::module_ &system) {
    BindRaceConfig(system);
    BindInputs(system);
    BindGhost(system);
    BindTimer(system);
    BindRandom(system);
    BindRaceManager(system);
}

} // namespace Kinoko::Bindings
