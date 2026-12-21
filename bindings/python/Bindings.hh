#pragma once

/// @file Bindings.hh
/// @brief Shared declarations for the _kinoko Python module
/// @details Each bindings file mirrors a directory in source/ and registers its classes into the
/// Python submodule for their C++ namespace (e.g. Kinoko::Kart namespace -> kinoko.kart submodule).

#include <Common.hh>

#include <egg/math/BoundBox.hh>
#include <egg/math/Matrix.hh>
#include <egg/math/Quat.hh>
#include <egg/math/Vector.hh>

#include <nanobind/nanobind.h>

#include <concepts>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace nb = nanobind;

/// @brief Binds a getter without parameters as a read-only property that returns a copy
/// @param T The C++ class type
/// @param name The name for the property
/// @param getter The name of the C++ class's getter function
/// @param ... An optional docstring for the property
#define KINOKO_PROP(T, name, getter, ...) \
    def_prop_ro(name, [](const T &self) { return self.getter(); } __VA_OPT__(, ) __VA_ARGS__)

/// @brief Binds a getter that returns a pointer into game memory as a read-only property
/// @param T The C++ class type
/// @param name The name for the property
/// @param getter The name of the C++ class's getter function
/// @param ... An optional docstring for the property
/// @warning The lifecycle of the pointed-to memory is not managed by Python, so users need to
/// re-fetch pointers if the race is restarted.
#define KINOKO_PTR_PROP(T, name, getter, ...) \
    def_prop_ro( \
            name, [](const T &self) { return self.getter(); }, \
            nb::rv_policy::reference __VA_OPT__(, ) __VA_ARGS__)

/// @brief Binds a getter that returns a reference into game memory as a read-only property
/// @param T The C++ class type
/// @param name The name for the property
/// @param getter The name of the C++ class's getter function
/// @param ... An optional docstring for the property
/// @warning The lifecycle of the reference is not managed by Python, so users need to re-fetch
/// references if the race is restarted.
#define KINOKO_REF_PROP(T, name, getter, ...) \
    def_prop_ro( \
            name, [](const T &self) { return &self.getter(); }, \
            nb::rv_policy::reference __VA_OPT__(, ) __VA_ARGS__)

/// @brief Binds a bitfield getter as a read-only property that returns the set of flags that are on
/// @param T The C++ class type
/// @param name The name for the property
/// @param getter The name of the C++ class's bitfield getter function
/// @param E The bitfield's flag enum, which must already be bound with `nb::enum_`
/// @param ... An optional docstring for the property
/// @see FlagSet
#define KINOKO_FLAGS_PROP(T, name, getter, E, ...) \
    def_prop_ro(name, \
            [](const T &self) { return FlagSet<E>(self.getter()); } __VA_OPT__(, ) __VA_ARGS__)

/// @brief Binds a base class `T` to `scope` under the same name it has in C++
/// @param scope The module or class to bind into
/// @param T The class to bind, which must be named without a namespace qualifier
/// @param ... An optional docstring and any other `nb::class_` arguments
/// @details This is added to prevent typos and ensure that the Python class names always match the
/// C++ names.
#define KINOKO_CLASS(scope, T, ...) nb::class_<T>(scope, #T __VA_OPT__(, ) __VA_ARGS__)

/// @brief Binds a class `T` derived from `Base` to `scope` under the same name it has in C++
/// @param scope The module or class to bind into
/// @param T The class to bind, which must be named without a namespace qualifier
/// @param Base The class's base class, which must already be bound
/// @param ... An optional docstring and any other `nb::class_` arguments
/// @details This is added to prevent typos and ensure that the Python class names always match the
/// C++ names.
#define KINOKO_SUBCLASS(scope, T, Base, ...) \
    nb::class_<T, Base>(scope, #T __VA_OPT__(, ) __VA_ARGS__)

/// @brief Binds an enum `E` to `scope` under the same name it has in C++
/// @param scope The module or class to bind into
/// @param E The enum to bind, which must be named without a namespace qualifier
/// @param ... An optional docstring and any other `nb::enum_` arguments
/// @details This is added to prevent typos and ensure that the Python enum names always match the
/// C++ names.
#define KINOKO_ENUM(scope, E, ...) nb::enum_<E>(scope, #E __VA_OPT__(, ) __VA_ARGS__)

/// @brief Binds an enumerator of `E` under the same name it has in C++
/// @param E The enumerator's enum type
/// @param name The enumerator to bind, without the enum qualifier
/// @param ... An optional docstring for the enumerator
/// @details This is added to prevent typos and ensure that the Python enumerator names always match
/// the C++ names. Enumerators named `None` must be bound with `value()` under another name, since
/// `None` is reserved in Python.
#define KINOKO_VALUE(E, name, ...) value(#name, E::name __VA_OPT__(, ) __VA_ARGS__)

/// @brief Binds a const method of a singleton class as a static function that calls it on the
/// singleton's instance
/// @param T The singleton class
/// @param name The name for the static function
/// @param getter The name of the singleton class's const method
/// @param ... An optional docstring and any other `def_static` arguments, such as `nb::arg`
/// @see SingletonGetter
#define KINOKO_STATIC(T, name, getter, ...) \
    def_static(name, SingletonGetter<&T::getter>() __VA_OPT__(, ) __VA_ARGS__)

/// @brief Binds a const method of a singleton class that returns a pointer or reference into game
/// memory as a static function that calls it on the singleton's instance
/// @param T The singleton class
/// @param name The name for the static function
/// @param getter The name of the singleton class's const method
/// @param ... An optional docstring and any other `def_static` arguments, such as `nb::arg`
/// @warning The lifecycle of the pointed-to memory is not managed by Python, so users need to
/// re-fetch pointers if the race is restarted.
/// @see SingletonGetter
#define KINOKO_STATIC_REF(T, name, getter, ...) \
    def_static(name, SingletonGetter<&T::getter>(), \
            nb::rv_policy::reference __VA_OPT__(, ) __VA_ARGS__)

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

/// @brief Gets the members of a bound enum
/// @tparam E The C++ enum type, which must already be bound with `nb::enum_`
/// @return The enum's members, in the order they were bound
/// @details Collected from the Python enum on the first call and cached. Uses an STL container
/// because Kinoko's heaps may not exist yet. Only these members are reported when @ref FlagSet
/// turns a bitfield into a set, so that unused bits are not exposed.
template <typename E>
const std::vector<E> &EnumMembers() {
    static const std::vector<E> members = [] {
        std::vector<E> result;

        for (nb::handle member : nb::type<E>()) {
            result.push_back(nb::cast<E>(member));
        }

        return result;
    }();

    return members;
}

/// @brief Turns a bitfield into the set of named flags that are on
/// @tparam E The C++ enum type for the flags, which must already be bound with `nb::enum_`
/// @tparam Bits The bitfield type, which has an `onBit(E)` function (e.g. EGG::TBitFlag)
/// @param bits The bitfield to read
/// @return The members of `E`, from @ref EnumMembers, that are on in `bits`
template <typename E, typename Bits>
nb::typed<nb::set, E> FlagSet(const Bits &bits) {
    nb::typed<nb::set, E> flags;
    for (E flag : EnumMembers<E>()) {
        if (bits.onBit(flag)) {
            flags.add(nb::cast(flag));
        }
    }
    return flags;
}

/// @brief Helper function that throws `IndexError` if an index is out of range
/// @param idx The index to check
/// @param count The number of valid indices
/// @details Kinoko returns `nullptr` or asserts on a bad index, so the bindings check it first
inline void CheckIdx(size_t idx, size_t count) {
    if (idx >= count) {
        throw std::out_of_range("Index out of range");
    }
}

/// @brief Throws `IndexError` if there is no player with this index
/// @param idx The index to check
/// @details Defined in @ref game/system.cc
void CheckPlayerIdx(size_t idx);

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

/// @brief Creates the bindings for the map family of classes in the @ref System namespace
/// @param system The `system` module
/// @details Defined in @ref game/system/map.cc
void BindSystemMap(nb::module_ &system);

/// @brief Creates the bindings for the @ref Kart namespace
/// @param kart The `kart` module
/// @details Defined in @ref game/kart.cc
void BindKart(nb::module_ &kart);

/// @brief Creates the bindings for the @ref Item namespace
/// @param item The `item` module
/// @details Defined in @ref game/item.cc
void BindItem(nb::module_ &item);

/// @brief Creates the bindings for the @ref Field namespace
/// @param field The `field` module
/// @details Defined in @ref game/field.cc
void BindField(nb::module_ &field);

/// @brief Creates the bindings for the object classes in the @ref Field namespace
/// @param field The `field` module
/// @details Defined in @ref game/field/obj.cc
void BindFieldObj(nb::module_ &field);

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

template <>
struct type_caster<Kinoko::EGG::Vector3f> {
    NB_TYPE_CASTER(Kinoko::EGG::Vector3f, const_name("tuple[float, float, float]"))

    bool from_python(handle src, uint32_t, cleanup_list *) noexcept {
        Kinoko::f32 f[3];

        if (!LoadFloatTuple(src, f, 3)) {
            return false;
        }

        value = Value(f[0], f[1], f[2]);
        return true;
    }

    static handle from_cpp(const Value &v, rv_policy, cleanup_list *) noexcept {
        return make_tuple(v.x, v.y, v.z).release();
    }
};

template <>
struct type_caster<Kinoko::EGG::Quatf> {
    NB_TYPE_CASTER(Kinoko::EGG::Quatf, const_name("tuple[float, float, float, float]"))

    bool from_python(handle src, uint32_t, cleanup_list *) noexcept {
        Kinoko::f32 f[4];

        if (!LoadFloatTuple(src, f, 4)) {
            return false;
        }

        value = Value(f[3], f[0], f[1], f[2]);
        return true;
    }

    static handle from_cpp(const Value &q, rv_policy, cleanup_list *) noexcept {
        return make_tuple(q.v.x, q.v.y, q.v.z, q.w).release();
    }
};

template <>
struct type_caster<Kinoko::EGG::Matrix34f> {
    NB_TYPE_CASTER(Kinoko::EGG::Matrix34f,
            const_name("tuple[tuple[float, float, float, float], tuple[float, float, float, "
                       "float], tuple[float, float, float, float]]"))

    bool from_python(handle src, uint32_t, cleanup_list *) noexcept {
        if (!PyTuple_Check(src.ptr()) || PyTuple_GET_SIZE(src.ptr()) != 3) {
            return false;
        }

        for (size_t row = 0; row < 3; ++row) {
            Kinoko::f32 f[4];

            if (!LoadFloatTuple(PyTuple_GET_ITEM(src.ptr(), row), f, 4)) {
                return false;
            }

            for (size_t col = 0; col < 4; ++col) {
                value[row, col] = f[col];
            }
        }

        return true;
    }

    static handle from_cpp(const Value &m, rv_policy, cleanup_list *) noexcept {
        auto row = [&m](size_t r) { return make_tuple(m[r, 0], m[r, 1], m[r, 2], m[r, 3]); };
        return make_tuple(row(0), row(1), row(2)).release();
    }
};

template <>
struct type_caster<Kinoko::EGG::BoundBox3f> {
    NB_TYPE_CASTER(Kinoko::EGG::BoundBox3f,
            const_name("tuple[tuple[float, float, float], tuple[float, float, float]]"))

    bool from_python(handle src, uint32_t, cleanup_list *) noexcept {
        if (!PyTuple_Check(src.ptr()) || PyTuple_GET_SIZE(src.ptr()) != 2) {
            return false;
        }

        Kinoko::f32 lo[3], hi[3];
        if (!LoadFloatTuple(PyTuple_GET_ITEM(src.ptr(), 0), lo, 3) ||
                !LoadFloatTuple(PyTuple_GET_ITEM(src.ptr(), 1), hi, 3)) {
            return false;
        }
        value.min = Kinoko::EGG::Vector3f(lo[0], lo[1], lo[2]);
        value.max = Kinoko::EGG::Vector3f(hi[0], hi[1], hi[2]);
        return true;
    }

    static handle from_cpp(const Value &b, rv_policy, cleanup_list *) noexcept {
        return make_tuple(b.min, b.max).release();
    }
};

// Converts a span to a list
template <typename T>
struct type_caster<std::span<T>> {
    using Caster = make_caster<std::remove_cv_t<T>>;

    NB_TYPE_CASTER(std::span<T>, const_name("list[") + Caster::Name + const_name("]"))

    static handle from_cpp(std::span<T> src, rv_policy policy, cleanup_list *cleanup) noexcept {
        PyObject *list = PyList_New(static_cast<Py_ssize_t>(src.size()));
        if (!list) {
            return {};
        }

        for (size_t i = 0; i < src.size(); ++i) {
            handle h = Caster::from_cpp(src[i], policy, cleanup);

            if (!h.is_valid()) {
                Py_DECREF(list);
                return {};
            }

            PyList_SET_ITEM(list, static_cast<Py_ssize_t>(i), h.ptr());
        }

        return list;
    }
};

} // namespace nanobind::detail
