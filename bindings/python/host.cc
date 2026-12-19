// source/host: KHostSystem (Kinoko namespace) and Host::Init (Kinoko::Host namespace)

#include "Bindings.hh"

#include <host/Context.hh>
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

void BindConfig(nb::class_<KHostSystem> &hostSystem) {
    nb::class_<KHostSystem::Config>(hostSystem, "Config")
            .def(nb::init<>())
            .def_rw("course", &KHostSystem::Config::course)
            .def_rw("character", &KHostSystem::Config::character)
            .def_rw("vehicle", &KHostSystem::Config::vehicle)
            .def_rw("drift_is_auto", &KHostSystem::Config::driftIsAuto);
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

    hostSystem.def_static("create_instance", CreateInstance, nb::rv_policy::reference)
            .def_static("destroy_instance", DestroyInstance)
            .def_static("instance", &KHostSystem::Instance, nb::rv_policy::reference,
                    "Returns the KHostSystem, or None if there isn't one")
            .def("configure", Configure, nb::arg("config"))
            .def("init", Init)
            .def("calc", [](KHostSystem &sys) { CheckedInstance(sys).calc(); })
            .def("reset", Reset)
            .def("set_inputs", SetInputs, nb::arg("buttons"), nb::arg("stick_x"),
                    nb::arg("stick_y"), nb::arg("trick") = System::Trick::None)
            .def("set_inputs_raw_stick", SetInputsRawStick, nb::arg("buttons"),
                    nb::arg("stick_x_raw"), nb::arg("stick_y_raw"),
                    nb::arg("trick") = System::Trick::None)
            .def("countdown_started",
                    [](KHostSystem &sys) { return CheckedInstance(sys).hasCountdownStarted(); })
            .def("race_started",
                    [](KHostSystem &sys) { return CheckedInstance(sys).hasRaceStarted(); })
            .def("race_finished",
                    [](KHostSystem &sys) { return CheckedInstance(sys).hasRaceFinished(); })
            .def("is_initialized",
                    [](KHostSystem &sys) { return CheckedInstance(sys).isInitialized(); })
            .def("config", [](KHostSystem &sys) { return CheckedInstance(sys).config(); });
}

void BindContext(nb::module_ &host, nb::class_<KHostSystem> &hostSystem) {
    auto SaveState = [](KHostSystem &sys) { return CheckedInstance(sys).saveState(); };

    auto LoadState = [](KHostSystem &sys, const Host::Context &context) {
        CheckedInstance(sys).loadState(context);
    };

    nb::class_<Host::Context>(host, "Context",
            "A saved state of the game, from KHostSystem.save_state()");

    hostSystem.def("save_state", SaveState).def("load_state", LoadState, nb::arg("state"));
}

} // namespace

void BindHost(nb::module_ &kinoko, nb::module_ &host) {
    host.def("init", &Host::Init,
            "Allocates Kinoko's memory and sets CPU behavior for denormalized floats. Call this "
            "before creating KHostSystem and on any other thread that will interface with Kinoko.");

    auto hostSystem = nb::class_<KHostSystem>(kinoko, "KHostSystem");

    BindConfig(hostSystem);
    BindHostSystem(hostSystem);
    BindContext(host, hostSystem);
}

} // namespace Kinoko::Bindings
