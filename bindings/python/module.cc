#include "Bindings.hh"

NB_MODULE(_kinoko, m) {
    m.doc() = "Python bindings for Kinoko";

    Kinoko::Bindings::BindCommon(m);
}
