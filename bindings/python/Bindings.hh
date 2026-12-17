#pragma once

/// @file Bindings.hh
/// @brief Shared declarations for the _kinoko Python module
/// @details Each bindings file mirrors a directory in source/ and registers its classes into the
/// Python submodule for their C++ namespace (e.g. Kinoko::Kart namespace -> kinoko.kart submodule).

#include <Common.hh>

#include <egg/math/Vector.hh>

#include <nanobind/nanobind.h>

#include <concepts>
#include <stdexcept>
#include <utility>

namespace nb = nanobind;

/// @brief Binds a getter without parameters as a read-only property that returns a copy
/// @param T The C++ class type
/// @param name The name for the property
/// @param getter The name of the C++ class's getter function
#define KINOKO_PROP(T, name, getter) def_prop_ro(name, [](const T &self) { return self.getter(); })

/// @brief Binds a getter that returns a pointer into game memory as a read-only property
/// @param T The C++ class type
/// @param name The name for the property
/// @param getter The name of the C++ class's getter function
/// @warning The lifecycle of the pointed-to memory is not managed by Python, so users need to
/// re-fetch pointers if the race is restarted.
#define KINOKO_PTR_PROP(T, name, getter) \
    def_prop_ro(name, [](const T &self) { return self.getter(); }, nb::rv_policy::reference)

/// @brief Binds a getter that returns a reference into game memory as a read-only property
/// @param T The C++ class type
/// @param name The name for the property
/// @param getter The name of the C++ class's getter function
/// @warning The lifecycle of the reference is not managed by Python, so users need to re-fetch
/// references if the race is restarted.
#define KINOKO_REF_PROP(T, name, getter) \
    def_prop_ro(name, [](const T &self) { return &self.getter(); }, nb::rv_policy::reference)

/// @brief Houses the bindings that enable a Python script to interface with Kinoko
namespace Kinoko::Bindings {

/// @brief A class with a static `Instance()` function that returns a pointer to its singleton
template <typename T>
concept SingletonClass = requires {
    { T::Instance() } -> std::convertible_to<T *>;
};

/// @brief Gets a singleton's instance, or throws if it doesn't exist
/// @tparam T The singleton class
/// @return A reference to the singleton instance
template <SingletonClass T>
T &Singleton() {
    auto *instance = T::Instance();
    if (!instance) {
        nb::handle type = nb::type<T>();
        std::string name = type ? nb::type_name(type).c_str() : "The singleton";
        throw std::runtime_error(name + " doesn't exist (has KHostSystem.init() been called?)");
    }

    return *instance;
}

/// @brief Wraps a const method of a singleton class in a function that calls it on the instance
/// @tparam Getter A pointer to the method, such as `&RaceManager::stage`
/// @return A function with the method's parameters (if any), to bind with `def_static()`
/// @details The outer lambda is called once with `Getter` in order to deduce the class type, the
/// getter's return type, and the getter's arguments. The outer lambda then returns a lambda, which
/// then has concrete parameters from the earlier deduction. The inner lambda returns
/// `decltype(auto)` so that a getter returning a reference isn't copied.
template <auto Getter>
auto SingletonGetter() {
    return []<typename T, typename R, typename... Args>(R (T::*)(Args...) const) {
        return [](Args... args) -> decltype(auto) {
            return (Singleton<T>().*Getter)(std::forward<Args>(args)...);
        };
    }(Getter);
}

/// @brief Creates the bindings for the @ref Host namespace
/// @param kinoko The top-level `kinoko` module
/// @param host The `kinoko.host` submodule
/// @details Defined in @ref host.cc
void BindHost(nb::module_ &kinoko, nb::module_ &host);

/// @brief Creates the bindings for @ref Common.hh
/// @param kinoko The top-level `kinoko` module
/// @details Defined in @ref common.cc
void BindCommon(nb::module_ &kinoko);

/// @brief Creates the bindings for the @ref System namespace
/// @param system The `system` module
/// @details Defined in @ref game/system.cc
void BindSystem(nb::module_ &system);

} // namespace Kinoko::Bindings

namespace nanobind::detail {

inline bool LoadFloatTuple(handle src, Kinoko::f32 *out, size_t n) noexcept {
    if (!PyTuple_Check(src.ptr()) || static_cast<size_t>(PyTuple_GET_SIZE(src.ptr())) != n) {
        return false;
    }

    for (size_t i = 0; i < n; ++i) {
        double d = PyFloat_AsDouble(PyTuple_GET_ITEM(src.ptr(), i));
        if (d == -1.0 && PyErr_Occurred()) {
            PyErr_Clear();
            return false;
        }
        out[i] = static_cast<Kinoko::f32>(d);
    }
    return true;
}

template <>
struct type_caster<Kinoko::EGG::Vector2f> {
    NB_TYPE_CASTER(Kinoko::EGG::Vector2f, const_name("tuple[float, float]"))

    bool from_python(handle src, uint32_t, cleanup_list *) noexcept {
        Kinoko::f32 f[2];
        if (!LoadFloatTuple(src, f, 2)) {
            return false;
        }
        value = Value(f[0], f[1]);
        return true;
    }

    static handle from_cpp(const Value &v, rv_policy, cleanup_list *) noexcept {
        return make_tuple(v.x, v.y).release();
    }
};

} // namespace nanobind::detail
