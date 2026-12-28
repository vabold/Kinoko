// source/host: KHostSystem (Kinoko namespace) and Host::Init (Kinoko::Host namespace)

#include "Bindings.hh"

#include <host/Environment.hh>
#include <host/KHostSystem.hh>

namespace Kinoko::Bindings {

namespace {

// Rejects calls made through a Python reference that outlived KHostSystem::DestroyInstance()
KHostSystem &CheckedInstance(KHostSystem &sys) {
    if (KHostSystem::Instance() != &sys) {
        throw std::runtime_error("This KHostSystem has been destroyed");
    }
    return sys;
}

// Wraps a KHostSystem method with no parameters, so that calls through a destroyed instance raise
template <auto Method>
auto Checked() {
    return [](KHostSystem &sys) -> decltype(auto) { return (CheckedInstance(sys).*Method)(); };
}

void BindConfig(nb::class_<KHostSystem> &hostSystem) {
    using Config = KHostSystem::Config;

    KINOKO_CLASS(hostSystem, Config, "The configuration to apply for an instance of a race")
            .def(nb::init<>())
            .def_rw("course", &Config::course, "The course to select")
            .def_rw("character", &Config::character, "The character to select")
            .def_rw("vehicle", &Config::vehicle, "The vehicle to select")
            .def_rw("drift_is_auto", &Config::driftIsAuto, "`True` for Auto, `False` for Manual");
}

void BindHostSystem(nb::class_<KHostSystem> &hostSystem) {
    auto CreateInstance = []() {
        if (KHostSystem::Instance()) {
            throw std::runtime_error("A KHostSystem already exists");
        }

        return KHostSystem::CreateInstance();
    };

    auto DestroyInstance = []() {
        if (!KHostSystem::Instance()) {
            throw std::runtime_error("There is no KHostSystem to destroy");
        }

        KHostSystem::DestroyInstance();
    };

    auto Configure = [](KHostSystem &sys, const KHostSystem::Config &config) {
        if (!CheckedInstance(sys).configure(config)) {
            throw std::invalid_argument("Invalid course, character or vehicle");
        }
    };

    auto Init = [](KHostSystem &sys) {
        if (CheckedInstance(sys).isInitialized()) {
            throw std::runtime_error("init() has already been called");
        }

        sys.init();
    };

    auto Reset = [](KHostSystem &sys) {
        if (!CheckedInstance(sys).reset()) {
            throw std::runtime_error("init() has not been called");
        }
    };

    static constexpr auto CheckInputs = [](bool valid) {
        if (!valid) {
            throw std::invalid_argument("Inputs were invalid");
        }
    };

    auto SetInputs = [](KHostSystem &sys, u16 buttons, f32 stickX, f32 stickY,
                             System::Trick trick) {
        CheckInputs(CheckedInstance(sys).setInputs(buttons, stickX, stickY, trick));
    };

    auto SetInputsRawStick = [](KHostSystem &sys, u16 buttons, u8 stickXRaw, u8 stickYRaw,
                                     System::Trick trick) {
        CheckInputs(CheckedInstance(sys).setInputsRawStick(buttons, stickXRaw, stickYRaw, trick));
    };

    auto SetInputsRawStickZeroCenter = [](KHostSystem &sys, u16 buttons, s8 stickXRaw, s8 stickYRaw,
                                               System::Trick trick) {
        CheckInputs(CheckedInstance(sys).setInputsRawStickZeroCenter(buttons, stickXRaw, stickYRaw,
                trick));
    };

    auto LoadState = [](KHostSystem &sys, const Host::Context &context) {
        CheckedInstance(sys).loadState(context);
    };

    hostSystem
            .def_static("create_instance", CreateInstance, nb::rv_policy::reference,
                    "Creates the singleton instance of the `KHostSystem`")
            .def_static("destroy_instance", DestroyInstance,
                    "Destroys the singleton instance of the `KHostSystem`")
            .def_static("instance", &KHostSystem::Instance, nb::rv_policy::reference,
                    "Returns the `KHostSystem` singleton instance, or `None` if there isn't one")
            .def("configure", Configure, nb::arg("config"),
                    "Sets the configuration to use for the race")
            .def("init", Init,
                    "Initializes the `KHostSystem` and starts the race\n"
                    "\n"
                    "NOTE: `host.init()` must be called on this thread first")
            .def("calc", Checked<&KHostSystem::calc>(), "Evaluates the next frame of the race")
            .def("reset", Reset,
                    "Starts a new race using the config set at the time of this call.\n"
                    "\n"
                    "NOTE: This also clears the controller state, so `set_inputs` or "
                    "`set_inputs_raw_stick` must be called again")
            .def("set_inputs", SetInputs, nb::arg("buttons"), nb::arg("stick_x"),
                    nb::arg("stick_y"), nb::arg("trick") = System::Trick::None,
                    "Sets controller inputs. Expects `stick_x` and `stick_y` to be floats in the "
                    "range `[-1.0, 1.0]`")
            .def("set_inputs_raw_stick", SetInputsRawStick, nb::arg("buttons"),
                    nb::arg("stick_x_raw"), nb::arg("stick_y_raw"),
                    nb::arg("trick") = System::Trick::None,
                    "Sets controller inputs. Expects `stick_x_raw` and `stick_y_raw` to be "
                    "integers in the range `[0, 14]`")
            .def("set_inputs_raw_stick_zero_center", SetInputsRawStickZeroCenter,
                    nb::arg("buttons"), nb::arg("stick_x_raw"), nb::arg("stick_y_raw"),
                    nb::arg("trick") = System::Trick::None,
                    "Sets controller inputs. Expects `stick_x_raw` and `stick_y_raw` to be "
                    "integers in the range `[-7, 7]`")
            .def("countdown_started", Checked<&KHostSystem::hasCountdownStarted>(),
                    "Checks whether the countdown has started and controller inputs will start "
                    "being processed")
            .def("race_started", Checked<&KHostSystem::hasRaceStarted>(),
                    "Checks whether the countdown has ended and the race has started")
            .def("race_finished", Checked<&KHostSystem::hasRaceFinished>(),
                    "Checks whether the player has crossed the finish line and the race has ended")
            .def("is_initialized", Checked<&KHostSystem::isInitialized>(),
                    "Checks whether the `KHostSystem` instance is initialized yet")
            .def("config", Checked<&KHostSystem::config>(),
                    "Gets a copy of the config that will be used for the next race. Pass a "
                    "modified copy to `configure()` to change it.")
            .def("save_state", Checked<&KHostSystem::saveState>(),
                    "Saves a snapshot of the current game state")
            .def("load_state", LoadState, nb::arg("state"),
                    "Restores a snapshot of the game's state");
}

void BindContext(nb::module_ &host) {
    using namespace Host;

    KINOKO_CLASS(host, Context,
            "A saved state of the game, from `KHostSystem.save_state()`. States are loaded with "
            "`KHostSystem.load_state()`");
}

} // namespace

void BindHost(nb::module_ &kinoko, nb::module_ &host) {
    host.def("init", &Host::Init,
            "Allocates Kinoko's memory and sets CPU behavior for denormalized floats. Call this "
            "before creating KHostSystem and on any other thread that will interface with Kinoko.");

    auto hostSystem = KINOKO_CLASS(kinoko, KHostSystem,
            "Interface for interacting with Kinoko\n"
            "\n"
            "Runs a race and exposes savestate functionality. Create it with `create_instance()`. "
            "Change the race settings with `configure()` and begin the race with `init()`. Call "
            "`calc()` to step frame-by-frame. Call `reset()` to start a new race.");

    BindConfig(hostSystem);
    BindContext(host);
    BindHostSystem(hostSystem);
}

} // namespace Kinoko::Bindings
