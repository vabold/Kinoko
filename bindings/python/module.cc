#include "Bindings.hh"

NB_MODULE(_kinoko, m) {
    m.doc() =
            "Python bindings for Kinoko\n"
            "\n"
            "Objects that refer to game memory, such as singletons and the objects their getters "
            "return, are only valid until KHostSystem.reset(), KHostSystem.destroy_instance() "
            "or a state is loaded. Using a stale object may read freed or replaced memory.";

    // One submodule per C++ namespace
    auto system = m.def_submodule("system", "Kinoko::System");
    auto kart = m.def_submodule("kart", "Kinoko::Kart");
    auto item = m.def_submodule("item", "Kinoko::Item");
    auto field = m.def_submodule("field", "Kinoko::Field");
    auto host = m.def_submodule("host", "Kinoko::Host");

    // Base classes must be registered before the classes derived from them, and a default argument
    // is converted when its function is bound, so its type must be registered first too
    Kinoko::Bindings::BindCommon(m);
    Kinoko::Bindings::BindField(field);
    Kinoko::Bindings::BindFieldObj(field);
    Kinoko::Bindings::BindSystem(system);
    Kinoko::Bindings::BindSystemMap(system);
    Kinoko::Bindings::BindKart(kart);
    Kinoko::Bindings::BindItem(item);
    Kinoko::Bindings::BindHost(m, host);
}
