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

namespace {

using namespace System;

// One frame of controller inputs, in the form KHostSystem.set_inputs_raw_stick() takes
struct ControllerInput {
    u8 buttons;
    u8 stickXRaw;
    u8 stickYRaw;
    Trick trick;

    std::string repr() const {
        nb::str trickRepr = nb::repr(nb::cast(trick));
        return std::format("ControllerInput(buttons={}, stick_x_raw={}, stick_y_raw={}, trick={})",
                buttons, stickXRaw, stickYRaw, trickRepr.c_str());
    }
};

std::vector<ControllerInput> DecodeGhostInputs(const u8 *inputs) {
    constexpr u32 SEQUENCE_SIZE = 0x2;
    constexpr u32 COUNTS_SIZE = 0x8;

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

    // RamStream::split() only ASSERTs that the stream is long enough, and ASSERT does nothing in
    // release builds
    if (COUNTS_SIZE + SEQUENCE_SIZE * (faceCount + directionCount + trickCount) >
            RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE) {
        throw std::invalid_argument("The ghost's input data is longer than the input data section");
    }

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
        buttonsStream->state = count > 0 ? 1 : 2;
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

struct LoadedGhost {
    LoadedGhost(const u8 *rkg) : raw(rkg), file(raw), inputs(DecodeGhostInputs(file.inputs())) {}

    const RawGhostFile raw;
    const GhostFile file;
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

    if (!RawGhostFile::IsValid(src)) {
        throw std::invalid_argument("Invalid RKG header");
    }

    u32 course = parse<u32>(*reinterpret_cast<const u32 *>(src + 0x4)) >> 0x2 & 0x3F;
    if (course > static_cast<u32>(Course::GBA_Shy_Guy_Beach)) {
        throw std::invalid_argument("The ghost's course is not a race course");
    }

    if (RawGhostFile::IsCompressed(src)) {
        // The header is followed by the compressed size (4 bytes), then the Yaz data
        constexpr size_t YAZ_OFFSET = RKG_HEADER_SIZE + 0x4;
        if (size < YAZ_OFFSET + 0x10) {
            throw std::invalid_argument("The ghost's compressed input data is truncated");
        }

        const u8 *yaz = src + YAZ_OFFSET;
        s32 expandSize = EGG::Decomp::GetExpandSize(yaz);
        if (expandSize <= 0 ||
                static_cast<u32>(expandSize) > RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE) {
            throw std::invalid_argument("The ghost's compressed input data has an invalid size");
        }
        CheckYaz(yaz, size - YAZ_OFFSET, expandSize);
    } else if (size != RKG_MAX_FILE_SIZE) {
        // RawGhostFile copies RKG_MAX_FILE_SIZE bytes from an uncompressed file
        throw std::invalid_argument("The ghost's uncompressed input data is truncated");
    }
}

nb::typed<nb::set, eButton> Buttons(const RaceInputState &self) {
    constexpr std::array<eButton, 4> BUTTONS = {
            {eButton::Accelerate, eButton::Brake, eButton::Item, eButton::Drift}};

    nb::typed<nb::set, eButton> buttons;
    for (eButton button : BUTTONS) {
        if (self.buttons.onBit(button)) {
            buttons.add(nb::cast(button));
        }
    }

    return buttons;
}

void BindRaceConfig(nb::module_ &system) {
    using Player = RaceConfig::Player;
    using Type = Player::Type;

    nb::class_<RaceConfig> raceConfig(system, "RaceConfig");
    nb::class_<Player> player(raceConfig, "Player");

    nb::enum_<Type>(player, "Type")
            .value("Local", Type::Local)
            .value("Ghost", Type::Ghost)
            .value("NoPlayer", Type::None);

    player.def_ro("character", &Player::character)
            .def_ro("vehicle", &Player::vehicle)
            .def_ro("type", &Player::type)
            .def_ro("drift_is_auto", &Player::driftIsAuto);

    nb::class_<RaceConfig::Scenario>(raceConfig, "Scenario")
            .def_ro("players", &RaceConfig::Scenario::players)
            .def_ro("player_count", &RaceConfig::Scenario::playerCount)
            .def_ro("course", &RaceConfig::Scenario::course);

    raceConfig.def_static(
            "race_scenario", []() { return &Singleton<RaceConfig>().raceScenario(); },
            nb::rv_policy::reference);
}

void BindInputs(nb::module_ &system) {
    auto IsPressed = [](const RaceInputState &self, eButton button) {
        return self.buttons.onBit(button);
    };
    auto PlayerInput = []() -> const KPad * { return &Singleton<KPadDirector>().playerInput(); };
    auto HostController = []() -> const KPadController * {
        return Singleton<KPadDirector>().hostController();
    };

    nb::enum_<Trick>(system, "Trick")
            .value("NoTrick", Trick::None)
            .value("Up", Trick::Up)
            .value("Down", Trick::Down)
            .value("Left", Trick::Left)
            .value("Right", Trick::Right);

    nb::enum_<eButton>(system, "eButton")
            .value("Accelerate", eButton::Accelerate)
            .value("Brake", eButton::Brake)
            .value("Item", eButton::Item)
            .value("Drift", eButton::Drift);

    nb::enum_<ControlSource>(system, "ControlSource")
            .value("Unknown", ControlSource::Unknown)
            .value("Core", ControlSource::Core)
            .value("Freestyle", ControlSource::Freestyle)
            .value("Classic", ControlSource::Classic)
            .value("Gamecube", ControlSource::Gamecube)
            .value("Ghost", ControlSource::Ghost)
            .value("AI", ControlSource::AI)
            .value("Host", ControlSource::Host);

    nb::class_<RaceInputState>(system, "RaceInputState")
            .def("is_pressed", IsPressed, nb::arg("button"))
            .def_prop_ro("buttons", &Buttons)
            .def_ro("stick", &RaceInputState::stick)
            .def_ro("trick", &RaceInputState::trick)
            .KINOKO_PROP(RaceInputState, "is_valid", isValid)
            .KINOKO_PROP(RaceInputState, "is_buttons_valid", isButtonsValid)
            .KINOKO_PROP(RaceInputState, "is_trick_valid", isTrickValid);

    nb::class_<KPadController>(system, "KPadController")
            .KINOKO_PROP(KPadController, "control_source", controlSource)
            .KINOKO_REF_PROP(KPadController, "race_input_state", raceInputState)
            .KINOKO_PROP(KPadController, "drift_is_auto", driftIsAuto);

    nb::class_<KPad>(system, "KPad")
            .KINOKO_REF_PROP(KPad, "current_state", currentState)
            .KINOKO_REF_PROP(KPad, "last_state", lastState)
            .KINOKO_PROP(KPad, "drift_is_auto", driftIsAuto);

    nb::class_<KPadDirector>(system, "KPadDirector")
            .def_static("player_input", PlayerInput, nb::rv_policy::reference)
            .def_static("host_controller", HostController, nb::rv_policy::reference);
}

void BindGhost(nb::module_ &system) {
    constexpr size_t GHOST_LAP_COUNT = 5;

    auto InitGhost = [](LoadedGhost *self, nb::bytes data) {
        CheckRkg(data);
        new (self) LoadedGhost(static_cast<const u8 *>(data.data()));
    };

    auto GhostLapTimer = [](const LoadedGhost &self, size_t idx) {
        if (idx >= GHOST_LAP_COUNT) {
            throw std::out_of_range("Lap timer index out of range (0 to 4)");
        }
        return self.file.lapTimer(idx);
    };

    auto GhostLapTimers = [](const LoadedGhost &self) {
        std::array<Timer, GHOST_LAP_COUNT> timers;
        for (size_t i = 0; i < GHOST_LAP_COUNT; ++i) {
            timers[i] = self.file.lapTimer(i);
        }
        return timers;
    };

    nb::class_<ControllerInput>(system, "ControllerInput",
            "One frame of controller inputs. The fields are the arguments of "
            "KHostSystem.set_inputs_raw_stick()")
            .def_ro("buttons", &ControllerInput::buttons)
            .def_ro("stick_x_raw", &ControllerInput::stickXRaw)
            .def_ro("stick_y_raw", &ControllerInput::stickYRaw)
            .def_ro("trick", &ControllerInput::trick)
            .def("__repr__", &ControllerInput::repr);

    nb::class_<LoadedGhost>(system, "GhostFile", "A ghost (.rkg) file")
            .def("__init__", InitGhost, nb::arg("data"),
                    "Parses the contents of a .rkg file, compressed or not. Raises "
                    "ValueError if the file is invalid")
            .def_prop_ro("race_timer",
                    [](const LoadedGhost &self) { return self.file.raceTimer(); })
            .def("lap_timer", GhostLapTimer, nb::arg("idx"))
            .def_prop_ro("lap_timers", GhostLapTimers)
            .def_prop_ro("character", [](const LoadedGhost &self) { return self.file.character(); })
            .def_prop_ro("vehicle", [](const LoadedGhost &self) { return self.file.vehicle(); })
            .def_prop_ro("course", [](const LoadedGhost &self) { return self.file.course(); })
            .def_prop_ro("drift_is_auto",
                    [](const LoadedGhost &self) { return self.file.driftIsAuto(); })
            .def_prop_ro("inputs", [](const LoadedGhost &self) { return self.inputs; });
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

    nb::class_<Timer>(system, "Timer")
            .def_ro("min", &Timer::min)
            .def_ro("sec", &Timer::sec)
            .def_ro("mil", &Timer::mil)
            .def_ro("valid", &Timer::valid)
            .def("__eq__", TimerEq, nb::arg("other").none())
            .def("__repr__", [](const Timer &t) {
                return std::format("{}:{:02}.{:03}", t.min, t.sec, t.mil);
            });

    nb::class_<TimerManager>(system, "TimerManager")
            .KINOKO_PROP(TimerManager, "current_timer", currentTimer)
            .KINOKO_PROP(TimerManager, "frame_counter", frameCounter)
            .KINOKO_PROP(TimerManager, "started", started);
}

void BindRandom(nb::module_ &system) {
    nb::class_<Random>(system, "Random")
            .KINOKO_PROP(Random, "val", val)
            .KINOKO_PROP(Random, "seed", seed);
}

void BindRaceManager(nb::module_ &system) {
    using Player = RaceManager::Player;
    using Stage = RaceManager::Stage;

    auto IsStageReached = [](Stage stage) {
        return Singleton<RaceManager>().isStageReached(stage);
    };

    auto PlayerLapTimer = [](const Player &self, size_t idx) {
        if (idx >= self.lapTimers().size()) {
            throw std::out_of_range("Lap timer index out of range (0 to 2)");
        }
        return self.lapTimer(idx);
    };

    static constexpr auto CheckLap = [](size_t lap) {
        if (lap < 1 || lap > 3) {
            throw std::out_of_range("lap must be 1, 2 or 3");
        }
    };

    auto PlayerLapSplit = [](const Player &self, size_t lap) {
        CheckLap(lap);
        return self.getLapSplit(lap);
    };

    auto LapSplit = [](size_t lap) {
        CheckLap(lap);
        return Singleton<RaceManager>().player().getLapSplit(lap);
    };

    nb::class_<RaceManager> raceManager(system, "RaceManager");

    nb::enum_<Stage>(raceManager, "Stage")
            .value("Intro", Stage::Intro)
            .value("Countdown", Stage::Countdown)
            .value("Race", Stage::Race)
            .value("FinishLocal", Stage::FinishLocal)
            .value("FinishGlobal", Stage::FinishGlobal);

    nb::class_<Player>(raceManager, "Player")
            .KINOKO_PROP(Player, "checkpoint_id", checkpointId)
            .KINOKO_PROP(Player, "race_completion", raceCompletion)
            .KINOKO_PROP(Player, "jugem_id", jugemId)
            .KINOKO_PROP(Player, "driving_wrong_way", drivingWrongWay)
            .KINOKO_PROP(Player, "current_lap", currentLap)
            .KINOKO_PROP(Player, "lap_completion", lapCompletion)
            .KINOKO_PROP(Player, "max_lap", maxLap)
            .KINOKO_PROP(Player, "max_kcp", maxKcp)
            .KINOKO_PROP(Player, "checkpoint_factor", checkpointFactor)
            .KINOKO_PROP(Player, "checkpoint_start_lap_completion", checkpointStartLapCompletion)
            .KINOKO_PROP(Player, "lap_timers", lapTimers)
            .def("lap_timer", PlayerLapTimer, nb::arg("idx"))
            .KINOKO_PROP(Player, "race_timer", raceTimer)
            .KINOKO_PTR_PROP(Player, "inputs", inputs)
            .def("lap_split", PlayerLapSplit, nb::arg("lap"));

    raceManager.def_static("stage", []() { return Singleton<RaceManager>().stage(); })
            .def_static("is_stage_reached", IsStageReached, nb::arg("stage"))
            .def_static("countdown_timer",
                    []() { return Singleton<RaceManager>().getCountdownTimer(); })
            .def_static("timer", []() { return Singleton<RaceManager>().timer(); })
            .def_static("intro_timer", []() { return Singleton<RaceManager>().introTimer(); })
            .def_static(
                    "player", []() { return &Singleton<RaceManager>().player(); },
                    nb::rv_policy::reference)
            .def_static(
                    "timer_manager", []() { return &Singleton<RaceManager>().timerManager(); },
                    nb::rv_policy::reference)
            .def_static(
                    "random", []() { return &Singleton<RaceManager>().random(); },
                    nb::rv_policy::reference)
            .def_static("race_timer",
                    []() { return Singleton<RaceManager>().player().raceTimer(); })
            .def_static("lap_split", LapSplit, nb::arg("lap"));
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
