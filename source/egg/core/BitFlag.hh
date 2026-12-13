#pragma once

#include <Logger.hh>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace Kinoko {

// We can't include Common.hh, because we have a cyclic dependency
typedef uint32_t u32;

namespace EGG {

/// @brief Wrapper around an integral type with an enum corresponding to its bits
/// @tparam T The underlying integral type
/// @tparam E The enum corresponding to the bits
/// @details Each enum value is the index of a bit, so `E::Foo = 3` refers to the mask `1 << 3`.
template <typename T, typename E>
    requires(std::is_enum_v<E> && std::is_integral_v<T>)
struct TBitFlag {
    /// @brief Default constructor, which turns all bits off
    /// @details Matches the expression `bits = 0`.
    constexpr TBitFlag() {
        makeAllZero();
    }

    /// @brief Constructor that initializes the bits with a mask
    /// @param mask The initial mask
    /// @details Matches the expression `bits = mask`.
    constexpr TBitFlag(T mask) {
        setDirect(mask);
    }

    /// @brief Constructor that turns on the bit for an enum value
    /// @param e The bit to turn on
    /// @details Matches the expression `bits = 1 << e`.
    constexpr TBitFlag(E e) : TBitFlag() {
        setBit(e);
    }

    /// @brief Constructor that turns on the bits for several enum values
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to turn on
    /// @details Matches the expression `bits = mask`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlag(Es... es) : TBitFlag() {
        (setBit(es), ...);
    }

    /// @brief Conversion operator to the underlying integral type
    /// @return The current bits
    [[nodiscard]] constexpr operator T() const {
        return getDirect();
    }

    /// @brief Assignment operator
    /// @param rhs The flags to copy
    /// @return Reference for chaining
    constexpr TBitFlag<T, E> &operator=(const TBitFlag<T, E> &rhs) {
        bits = rhs.bits;
        return *this;
    }

    /// @brief Turns on the bits for the provided enum values
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to turn on
    /// @return Reference for chaining
    /// @details Matches the expression `bits |= mask`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlag<T, E> &setBit(Es... es) {
        (setBit_(es), ...);
        return *this;
    }

    /// @brief Turns off the bits for the provided enum values
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to turn off
    /// @return Reference for chaining
    /// @details Matches the expression `bits &= ~mask`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlag<T, E> &resetBit(Es... es) {
        (resetBit_(es), ...);
        return *this;
    }

    /// @brief Creates a copy with the bits for the provided enum values turned on
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to turn on
    /// @return A copy of this object with the bits turned on
    /// @details Unlike @ref setBit, this doesn't modify the original object.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr TBitFlag<T, E> withBit(Es... es) const {
        TBitFlag<T, E> copy = *this;
        copy.setBit(es...);
        return copy;
    }

    /// @brief Creates a copy with the bits for the provided enum values turned off
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to turn off
    /// @return A copy of this object with the bits turned off
    /// @details Unlike @ref resetBit, this doesn't modify the original object.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr TBitFlag<T, E> withoutBit(Es... es) const {
        TBitFlag<T, E> copy = *this;
        copy.resetBit(es...);
        return copy;
    }

    /// @brief Creates a copy with the bits in a mask turned on
    /// @param mask The bits to turn on
    /// @return A copy of this object with the bits in `mask` turned on
    /// @details Unlike @ref set, this doesn't modify the original object.
    [[nodiscard]] constexpr TBitFlag<T, E> withMask(T mask) const {
        TBitFlag<T, E> copy = *this;
        copy.set(mask);
        return copy;
    }

    /// @brief Creates a copy with the bits in a mask turned off
    /// @param mask The bits to turn off
    /// @return A copy of this object with the bits in `mask` turned off
    /// @details Unlike @ref reset, this doesn't modify the original object.
    [[nodiscard]] constexpr TBitFlag<T, E> withoutMask(T mask) const {
        TBitFlag<T, E> copy = *this;
        copy.reset(mask);
        return copy;
    }

    /// @brief Turns the bits for the provided enum values on or off
    /// @tparam ...Es Variadic template for packing
    /// @param on Whether to turn the bits on or off
    /// @param ...es The bits to change
    /// @return Reference for chaining
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlag<T, E> &changeBit(bool on, Es... es) {
        (changeBit_(on, es), ...);
        return *this;
    }

    /// @brief Toggles the bits for the provided enum values
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to toggle
    /// @return Reference for chaining
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlag<T, E> &toggleBit(Es... es) {
        (toggleBit_(es), ...);
        return *this;
    }

    /// @brief Checks if any of the bits for the provided enum values are on
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if any of the bits are on, `false` otherwise
    /// @details Same as @ref onAnyBit. Matches the expression `(bits & mask) != 0`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onBit(Es... es) const {
        return (onAnyBit(es...));
    }

    /// @brief Checks if any of the bits for the provided enum values are on
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if any of the bits are on, `false` otherwise
    /// @details Matches the expression `(bits & mask) != 0`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onAnyBit(Es... es) const {
        return (onBit_(es) || ...);
    }

    /// @brief Checks if all of the bits for the provided enum values are on
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if all of the bits are on, `false` otherwise
    /// @details Matches the expression `(bits & mask) == mask`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onAllBit(Es... es) const {
        return (onBit_(es) && ...);
    }

    /// @brief Checks if all of the bits for the provided enum values are off
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if all of the bits are off, `false` otherwise
    /// @details Same as @ref offAllBit. Matches the expression `(bits & mask) == 0`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offBit(Es... es) const {
        return offAllBit(es...);
    }

    /// @brief Checks if all of the bits for the provided enum values are off
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if all of the bits are off, `false` otherwise
    /// @details Matches the expression `(bits & mask) == 0`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offAllBit(Es... es) const {
        return (offBit_(es) && ...);
    }

    /// @brief Checks if any of the bits for the provided enum values are off
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if any of the bits are off, `false` otherwise
    /// @details Matches the expression `(bits & mask) != mask`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offAnyBit(Es... es) const {
        return (offBit_(es) || ...);
    }

    /// @brief Gets which of the bits for the provided enum values are on
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return The bits that are on, out of the ones provided
    /// @details Matches the expression `(bits & mask)`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr T maskBit(Es... es) const {
        return bits & MakeMask(es...);
    }

    /// @brief Creates a mask from the provided enum values
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to include in the mask
    /// @return The mask
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] static constexpr T MakeMask(Es... es) {
        return (MakeMask_(es) | ...);
    }

    /// @brief Turns on the bits in a mask
    /// @param mask The bits to turn on
    /// @return Reference for chaining
    constexpr TBitFlag<T, E> &set(T mask) {
        bits |= mask;
        return *this;
    }

    /// @brief Turns off the bits in a mask
    /// @param mask The bits to turn off
    /// @return Reference for chaining
    constexpr TBitFlag<T, E> &reset(T mask) {
        bits &= ~mask;
        return *this;
    }

    /// @brief Turns the bits in a mask on or off
    /// @param on Whether to turn the bits on or off
    /// @param mask The bits to change
    /// @return Reference for chaining
    constexpr TBitFlag<T, E> &change(bool on, T mask) {
        return on ? set(mask) : reset(mask);
    }

    /// @brief Checks if any of the bits in a mask are on
    /// @param mask The bits to check
    /// @return `true` if any of the bits are on, `false` otherwise
    [[nodiscard]] constexpr bool on(T mask) const {
        return (bits & mask) != 0;
    }

    /// @brief Checks if all of the bits in a mask are on
    /// @param mask The bits to check
    /// @return `true` if all of the bits are on, `false` otherwise
    [[nodiscard]] constexpr bool onAll(T mask) const {
        return (bits | mask) == bits;
    }

    /// @brief Checks if all of the bits in a mask are off
    /// @param mask The bits to check
    /// @return `true` if all of the bits are off, `false` otherwise
    [[nodiscard]] constexpr bool off(T mask) const {
        return (bits & mask) == 0;
    }

    /// @brief Turns all bits off
    constexpr void makeAllZero() {
        bits = 0;
    }

    /// @brief Gets the current bits
    /// @return The current bits
    [[nodiscard]] constexpr T getDirect() const {
        return bits;
    }

    /// @brief Replaces all of the bits with a mask
    /// @param mask The new bits
    constexpr void setDirect(T mask) {
        bits = mask;
    }

private:
    /// @brief The enum's underlying integral type
    typedef std::underlying_type_t<E> EI;

    /// @brief The number of bits in `T`
    static constexpr size_t MAX_CAPACITY = std::numeric_limits<T>::digits;

    /// @brief Turns on the bit for an enum value
    /// @param e The bit to turn on
    /// @pre The underlying value of `e` must be less than @ref MAX_CAPACITY
    constexpr void setBit_(E e) {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        set(MakeMask_(e));
    }

    /// @brief Turns off the bit for an enum value
    /// @param e The bit to turn off
    /// @pre The underlying value of `e` must be less than @ref MAX_CAPACITY
    constexpr void resetBit_(E e) {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        reset(MakeMask_(e));
    }

    /// @brief Turns the bit for an enum value on or off
    /// @param on Whether to turn the bit on or off
    /// @param e The bit to change
    /// @pre The underlying value of `e` must be less than @ref MAX_CAPACITY
    constexpr void changeBit_(bool on, E e) {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        change(on, MakeMask_(e));
    }

    /// @brief Toggles the bit for an enum value
    /// @param e The bit to toggle
    /// @pre The underlying value of `e` must be less than @ref MAX_CAPACITY
    constexpr void toggleBit_(E e) {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        changeBit_(offBit_(e), e);
    }

    /// @brief Checks if the bit for an enum value is on
    /// @param e The bit to check
    /// @return `true` if the bit is on, `false` otherwise
    /// @pre The underlying value of `e` must be less than @ref MAX_CAPACITY
    [[nodiscard]] constexpr bool onBit_(E e) const {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        return on(MakeMask_(e));
    }

    /// @brief Checks if the bit for an enum value is off
    /// @param e The bit to check
    /// @return `true` if the bit is off, `false` otherwise
    /// @pre The underlying value of `e` must be less than @ref MAX_CAPACITY
    [[nodiscard]] constexpr bool offBit_(E e) const {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        return off(MakeMask_(e));
    }

    /// @brief Creates the mask for an enum value
    /// @param e The bit
    /// @return The mask
    /// @pre The underlying value of `e` must be less than @ref MAX_CAPACITY
    /// @details Matches the expression `(1 << e)`.
    [[nodiscard]] static constexpr T MakeMask_(E e) {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        return static_cast<T>(1) << static_cast<T>(e);
    }

    T bits; ///< The bits
};

/// @brief Wrapper around a bitfield of any length, with an enum corresponding to its bits
/// @tparam N The number of bits in the bitfield. Must be greater than 64
/// @tparam E The enum corresponding to the bits
/// @details The bits are stored in an array of 32-bit words. Use @ref TBitFlag for bitfields that
/// fit in an integral type.
template <size_t N, typename E>
    requires(std::is_enum_v<E> && N > 64)
class TBitFlagExt {
public:
    /// @brief Default constructor, which turns all bits off
    /// @details Matches the expression `bits = 0`.
    constexpr TBitFlagExt() {
        makeAllZero();
    }

    /// @brief Turns all bits off
    /// @return Reference for chaining
    constexpr TBitFlagExt<N, E> &makeAllZero() {
        std::fill(bits.begin(), bits.end(), 0);
        return *this;
    }

    /// @brief Turns on the bits for the provided enum values
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to turn on
    /// @return Reference for chaining
    /// @details Matches the expression `bits |= mask`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlagExt<N, E> &setBit(Es... es) {
        (setBit_(es), ...);
        return *this;
    }

    /// @brief Turns off the bits for the provided enum values
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to turn off
    /// @return Reference for chaining
    /// @details Matches the expression `bits &= ~mask`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlagExt<N, E> &resetBit(Es... es) {
        (resetBit_(es), ...);
        return *this;
    }

    /// @brief Turns the bits for the provided enum values on or off
    /// @tparam ...Es Variadic template for packing
    /// @param on Whether to turn the bits on or off
    /// @param ...es The bits to change
    /// @return Reference for chaining
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlagExt<N, E> &changeBit(bool on, Es... es) {
        (changeBit_(on, es), ...);
        return *this;
    }

    /// @brief Checks if any of the bits for the provided enum values are on
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if any of the bits are on, `false` otherwise
    /// @details Same as @ref onAnyBit. Matches the expression `(bits & mask) != 0`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onBit(Es... es) const {
        return onAnyBit(es...);
    }

    /// @brief Checks if any of the bits for the provided enum values are on
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if any of the bits are on, `false` otherwise
    /// @details Matches the expression `(bits & mask) != 0`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onAnyBit(Es... es) const {
        return (onBit_(es) || ...);
    }

    /// @brief Checks if all of the bits for the provided enum values are on
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if all of the bits are on, `false` otherwise
    /// @details Matches the expression `(bits & mask) == mask`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onAllBit(Es... es) const {
        return (onBit_(es) && ...);
    }

    /// @brief Checks if all of the bits for the provided enum values are off
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if all of the bits are off, `false` otherwise
    /// @details Same as @ref offAllBit. Matches the expression `(bits & mask) == 0`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offBit(Es... es) const {
        return offAllBit(es...);
    }

    /// @brief Checks if all of the bits for the provided enum values are off
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if all of the bits are off, `false` otherwise
    /// @details Matches the expression `(bits & mask) == 0`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offAllBit(Es... es) const {
        return (offBit_(es) && ...);
    }

    /// @brief Checks if any of the bits for the provided enum values are off
    /// @tparam ...Es Variadic template for packing
    /// @param ...es The bits to check
    /// @return `true` if any of the bits are off, `false` otherwise
    /// @details Matches the expression `(bits & mask) != mask`.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offAnyBit(Es... es) const {
        return (offBit_(es) || ...);
    }

private:
    /// @brief The enum's underlying integral type
    typedef std::underlying_type_t<E> EI;

    /// @brief Turns on the bit for an enum value
    /// @param e The bit to turn on
    /// @pre The underlying value of `e` must be less than `N`
    constexpr void setBit_(E e) {
        auto [field, mask] = makeMask_(e);
        field |= mask;
    }

    /// @brief Turns off the bit for an enum value
    /// @param e The bit to turn off
    /// @pre The underlying value of `e` must be less than `N`
    constexpr void resetBit_(E e) {
        auto [field, mask] = makeMask_(e);
        field &= ~mask;
    }

    /// @brief Turns the bit for an enum value on or off
    /// @param on Whether to turn the bit on or off
    /// @param e The bit to change
    /// @pre The underlying value of `e` must be less than `N`
    constexpr void changeBit_(bool on, E e) {
        on ? setBit_(e) : resetBit_(e);
    }

    /// @brief Checks if the bit for an enum value is on
    /// @param e The bit to check
    /// @return `true` if the bit is on, `false` otherwise
    /// @pre The underlying value of `e` must be less than `N`
    [[nodiscard]] constexpr bool onBit_(E e) const {
        auto [field, mask] = makeMask_(e);
        return (field & mask) != 0;
    }

    /// @brief Checks if the bit for an enum value is off
    /// @param e The bit to check
    /// @return `true` if the bit is off, `false` otherwise
    /// @pre The underlying value of `e` must be less than `N`
    [[nodiscard]] constexpr bool offBit_(E e) const {
        auto [field, mask] = makeMask_(e);
        return (field & mask) == 0;
    }

    /// @brief The type of each word in @ref bits
    typedef u32 T;

    /// @brief Gets the word that holds the bit for an enum value, and the bit's mask within it
    /// @param e The bit
    /// @return A copy of the word, and the mask
    /// @pre The underlying value of `e` must be less than `N`
    /// @details The mask matches the expression `(1 << (e % C))`.
    [[nodiscard]] constexpr std::pair<T, T> makeMask_(E e) const {
        EI ei = static_cast<EI>(e);
        ASSERT(ei < N);
        return std::pair<T, T>(bits[ei / C], static_cast<T>(1) << (ei % C));
    }

    /// @brief Gets the word that holds the bit for an enum value, and the bit's mask within it
    /// @param e The bit
    /// @return A reference to the word, and the mask
    /// @pre The underlying value of `e` must be less than `N`
    /// @details The mask matches the expression `(1 << (e % C))`.
    [[nodiscard]] constexpr std::pair<T &, T> makeMask_(E e) {
        EI ei = static_cast<EI>(e);
        ASSERT(ei < N);
        return std::pair<T &, T>(bits[ei / C], static_cast<T>(1) << (ei % C));
    }

    static constexpr size_t C = 8 * sizeof(T); ///< The number of bits in each word
    std::array<T, (N + C - 1) / C> bits;       ///< The words holding the bits
};

} // namespace EGG

} // namespace Kinoko
