#pragma once

#include <Logger.hh>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace Kinoko {

// We can't include Common.hh, because we have a cyclic dependency
typedef uint32_t u32;

namespace EGG {

/// @brief Wrapper around an integral type with an enum corresponding to its bits.
/// @tparam T The underlying integral type.
/// @tparam E The enum to correspond to.
template <typename T, typename E>
    requires(std::is_enum_v<E> && std::is_integral_v<T>)
struct TBitFlag {
    /// @brief Default constructor, initializes all flags to off.
    /// @details Matches the expression `bits = 0`.
    constexpr TBitFlag() {
        makeAllZero();
    }

    /// @brief Constructor that initializes the bit flags with a given mask.
    /// @details Matches the expression `bits = mask`.
    /// @param mask The initial bit mask.
    constexpr TBitFlag(T mask) {
        setDirect(mask);
    }

    /// @brief Constructor that initializes the bit flags with a given enum.
    /// @details Matches the expression `bits = eEnum::val`.
    /// @param e The initial enum.
    constexpr TBitFlag(E e) : TBitFlag() {
        setBit(e);
    }

    /// @brief Constructor that initializes the bit flags with the given enums.
    /// @details Matches the expression `bits = mask`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to set.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlag(Es... es) : TBitFlag() {
        (setBit(es), ...);
    }

    /// @brief Conversion operator to the underlying integral type.
    [[nodiscard]] constexpr operator T() const {
        return getDirect();
    }

    /// @brief Assignment operator.
    /// @param rhs Source.
    /// @return Reference for chaining.
    constexpr TBitFlag<T, E> &operator=(const TBitFlag<T, E> &rhs) {
        bits = rhs.bits;
        return *this;
    }

    /// @brief Sets the corresponding bits for the provided enum values.
    /// @details Matches the expression `bits |= mask`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to set.
    /// @return Reference for chaining.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlag<T, E> &setBit(Es... es) {
        (setBit_(es), ...);
        return *this;
    }

    /// @brief Resets the corresponding bits for the provided enum values.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to reset.
    /// @return Reference for chaining.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlag<T, E> &resetBit(Es... es) {
        (resetBit_(es), ...);
        return *this;
    }

    /// @brief Creates a copy with the corresponding bits for the provided enum values set.
    /// @details Unlike @ref setBit, this does not modify the original object.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to set.
    /// @return A copy of this object with the specified bits set.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr TBitFlag<T, E> withBit(Es... es) const {
        TBitFlag<T, E> copy = *this;
        copy.setBit(es...);
        return copy;
    }

    /// @brief Creates a copy with the corresponding bits for the provided enum values reset.
    /// @details Unlike @ref resetBit, this does not modify the original object.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to reset.
    /// @return A copy of this object with the specified bits reset.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr TBitFlag<T, E> withoutBit(Es... es) const {
        TBitFlag<T, E> copy = *this;
        copy.resetBit(es...);
        return copy;
    }

    /// @brief Creates a copy with the bits in the provided mask set.
    /// @details Unlike @ref set, this does not modify the original object.
    /// @param mask The bit mask to set.
    /// @return A copy of this object with the bits in `mask` set.
    [[nodiscard]] constexpr TBitFlag<T, E> withMask(T mask) const {
        TBitFlag<T, E> copy = *this;
        copy.set(mask);
        return copy;
    }

    /// @brief Creates a copy with the bits in the provided mask reset.
    /// @details Unlike @ref reset, this does not modify the original object.
    /// @param mask The bit mask to reset.
    /// @return A copy of this object with the bits in `mask` reset.
    [[nodiscard]] constexpr TBitFlag<T, E> withoutMask(T mask) const {
        TBitFlag<T, E> copy = *this;
        copy.reset(mask);
        return copy;
    }

    /// @brief Changes the state of the corresponding bits for the provided enum values.
    /// @tparam ...Es Variadic template for packing.
    /// @param on Determines whether to set or reset the bits.
    /// @param ...es Enum values representing the bits to change.
    /// @return Reference for chaining.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlag<T, E> &changeBit(bool on, Es... es) {
        (changeBit_(on, es), ...);
        return *this;
    }

    /// @brief Toggles the corresponding bits for the provided enum values.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to toggle.
    /// @return Reference for chaining.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlag<T, E> &toggleBit(Es... es) {
        (toggleBit_(es), ...);
        return *this;
    }

    /// @brief Checks if any of the corresponding bits for the provided enum values are on.
    /// @details Matches the expression `(bits & mask) != 0`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if one of the specified bits are on, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onBit(Es... es) const {
        return (onAnyBit(es...));
    }

    /// @brief Checks if any of the corresponding bits for the provided enum values are on.
    /// @details Matches the expression `(bits & mask) != 0`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if one of the specified bits are on, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onAnyBit(Es... es) const {
        return (onBit_(es) || ...);
    }

    /// @brief Checks if all of the corresponding bits for the provided enum values are on.
    /// @details Matches the expression `(bits & mask) == mask`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if all of the specified bits are on, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onAllBit(Es... es) const {
        return (onBit_(es) && ...);
    }

    /// @brief Checks if all of the corresponding bits for the provided enum values are off.
    /// @details Matches the expression `(bits & mask) == 0`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if all of the specified bits are off, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offBit(Es... es) const {
        return offAllBit(es...);
    }

    /// @brief Checks if all of the corresponding bits for the provided enum values are off.
    /// @details Matches the expression `(bits & mask) == 0`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if all of the specified bits are off, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offAllBit(Es... es) const {
        return (offBit_(es) && ...);
    }

    /// @brief Checks if any of the corresponding bits for the provided enum values are off.
    /// @details Matches the expression `(bits & mask) != mask`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if any of the specified bits are off, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offAnyBit(Es... es) const {
        return (offBit_(es) || ...);
    }

    /// @brief Creates an applied mask of the corresponding bits for the provided enum values.
    /// @details Matches the expression `(bits & mask)`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return The applied mask for the specified bits.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr T maskBit(Es... es) const {
        return bits & makeMask(es...);
    }

    /// @brief Creates a mask of the corresponding bits for the provided enum values.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return The mask for the specified bits.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr T makeMask(Es... es) const {
        return (makeMask_(es) | ...);
    }

    /// @brief Sets the bits using a direct mask.
    /// @param mask The bit mask to set.
    /// @return Reference for chaining.
    constexpr TBitFlag<T, E> &set(T mask) {
        bits |= mask;
        return *this;
    }

    /// @brief Resets the bits using a direct mask.
    /// @param mask The bit mask to reset.
    /// @return Reference for chaining.
    constexpr TBitFlag<T, E> &reset(T mask) {
        bits &= ~mask;
        return *this;
    }

    /// @brief Changes the bits using a direct mask.
    /// @param on Determines whether to set or reset the bits.
    /// @param mask The bit mask to change.
    /// @return Reference for chaining.
    constexpr TBitFlag<T, E> &change(bool on, T mask) {
        return on ? set(mask) : reset(mask);
    }

    /// @brief Checks if any bits are on in the specified mask.
    /// @param mask The bit mask to check.
    /// @return True if any bits in the mask are on, otherwise false.
    [[nodiscard]] constexpr bool on(T mask) const {
        return (bits & mask) != 0;
    }

    /// @brief Checks if all bits are on in the specified mask.
    /// @param mask The bit mask to check.
    /// @return True if all bits in the mask are on, otherwise false.
    [[nodiscard]] constexpr bool onAll(T mask) const {
        return (bits | mask) == bits;
    }

    /// @brief Checks if all bits are off in the specified mask.
    /// @param mask The bit mask to check.
    /// @return True if all bits in the mask are off, otherwise false.
    [[nodiscard]] constexpr bool off(T mask) const {
        return (bits & mask) == 0;
    }

    /// @brief Resets all the bits to zero.
    constexpr void makeAllZero() {
        bits = 0;
    }

    /// @brief Gets the current bit mask.
    /// @return The current bit mask.
    [[nodiscard]] constexpr T getDirect() const {
        return bits;
    }

    /// @brief Sets the bits using a direct mask.
    /// @param mask The bit mask to set.
    constexpr void setDirect(T mask) {
        bits = mask;
    }

private:
    typedef std::underlying_type_t<E> EI;
    static constexpr size_t MAX_CAPACITY = std::numeric_limits<T>::digits;

    /// @brief Internal. Sets a specific bit.
    /// @details Validates that `e` is in the range of `T`.
    /// @param e Enum value representing the bit to set.
    constexpr void setBit_(E e) {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        set(makeMask_(e));
    }

    /// @brief Internal. Resets a specific bit.
    /// @details Validates that `e` is in the range of `T`.
    /// @param e Enum value representing the bit to reset.
    constexpr void resetBit_(E e) {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        reset(makeMask_(e));
    }

    /// @brief Internal. Changes a specific bit.
    /// @details Validates that `e` is in the range of `T`.
    /// @param on Determines whether to set or reset the bit.
    /// @param e Enum value representing the bit to change.
    constexpr void changeBit_(bool on, E e) {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        change(on, makeMask_(e));
    }

    /// @brief Internal. Toggles a specific bit.
    /// @details Validates that `e` is in the range of `T`.
    /// @param e Enum value representing the bit to change.
    constexpr void toggleBit_(E e) {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        changeBit_(offBit_(e), e);
    }

    /// @brief Checks if a specific bit is on.
    /// @details Validates that `e` is in the range of `T`.
    /// @param e Enum value representing the bit to change.
    /// @return True if the specified bit is on, otherwise false.
    [[nodiscard]] constexpr bool onBit_(E e) const {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        return on(makeMask_(e));
    }

    /// @brief Checks if a specific bit is off.
    /// @details Validates that `e` is in the range of `T`.
    /// @param e Enum value representing the bit to change.
    /// @return True if the specified bit is off, otherwise false.
    [[nodiscard]] constexpr bool offBit_(E e) const {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        return off(makeMask_(e));
    }

    /// @brief Creates a mask for a specific bit.
    /// @details Matches the expression `(1 << e)`. Validates that `e` is in the range of `T`.
    /// @param e
    /// @return The mask for the specified bit.
    [[nodiscard]] constexpr T makeMask_(E e) const {
        ASSERT(static_cast<EI>(e) < MAX_CAPACITY);
        return static_cast<T>(1) << static_cast<T>(e);
    }

    T bits; ///< The bit mask representing the flags.
};

/// @brief Wrapper around a variable length bitfield with an enum corresponding to its bits.
/// @tparam N The number of bits in the bitfield. Must be >= 64 to distinguish from TBitFlag.
/// @tparam E The enum to correspond to.
template <size_t N, typename E>
    requires(std::is_enum_v<E> && N > 64)
class TBitFlagExt {
public:
    /// @brief Default constructor, initializes all flags to off.
    /// @details Matches the expression `bits = 0`.
    constexpr TBitFlagExt() {
        makeAllZero();
    }

    /// @brief Resets all the bits to zero across the entire bitfield array.
    /// @return Reference for chaining.
    constexpr TBitFlagExt<N, E> &makeAllZero() {
        std::fill(bits.begin(), bits.end(), 0);
        return *this;
    }

    /// @brief Sets the corresponding bits for the provided enum values.
    /// @details Matches the expression `bits |= mask`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to set.
    /// @return Reference for chaining.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlagExt<N, E> &setBit(Es... es) {
        (setBit_(es), ...);
        return *this;
    }

    /// @brief Resets the corresponding bits for the provided enum values.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to reset.
    /// @return Reference for chaining.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlagExt<N, E> &resetBit(Es... es) {
        (resetBit_(es), ...);
        return *this;
    }

    /// @brief Changes the state of the corresponding bits for the provided enum values.
    /// @tparam ...Es Variadic template for packing.
    /// @param on Determines whether to set or reset the bits.
    /// @param ...es Enum values representing the bits to change.
    /// @return Reference for chaining.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    constexpr TBitFlagExt<N, E> &changeBit(bool on, Es... es) {
        (changeBit_(on, es), ...);
        return *this;
    }

    /// @brief Checks if any of the corresponding bits for the provided enum values are on.
    /// @details Matches the expression `(bits & mask) != 0`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if one of the specified bits are on, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onBit(Es... es) const {
        return onAnyBit(es...);
    }

    /// @brief Checks if any of the corresponding bits for the provided enum values are on.
    /// @details Matches the expression `(bits & mask) != 0`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if one of the specified bits are on, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onAnyBit(Es... es) const {
        return (onBit_(es) || ...);
    }

    /// @brief Checks if all of the corresponding bits for the provided enum values are on.
    /// @details Matches the expression `(bits & mask) == mask`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if all of the specified bits are on, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool onAllBit(Es... es) const {
        return (onBit_(es) && ...);
    }

    /// @brief Checks if all of the corresponding bits for the provided enum values are off.
    /// @details Matches the expression `(bits & mask) == 0`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if all of the specified bits are off, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offBit(Es... es) const {
        return offAllBit(es...);
    }

    /// @brief Checks if all of the corresponding bits for the provided enum values are off.
    /// @details Matches the expression `(bits & mask) == 0`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if all of the specified bits are off, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offAllBit(Es... es) const {
        return (offBit_(es) && ...);
    }

    /// @brief Checks if any of the corresponding bits for the provided enum values are off.
    /// @details Matches the expression `(bits & mask) != mask`.
    /// @tparam ...Es Variadic template for packing.
    /// @param ...es Enum values representing the bits to check.
    /// @return True if any of the specified bits are off, otherwise false.
    template <typename... Es>
        requires(std::is_same_v<Es, E> && ...)
    [[nodiscard]] constexpr bool offAnyBit(Es... es) const {
        return (offBit_(es) || ...);
    }

private:
    typedef std::underlying_type_t<E> EI;

    /// @brief Internal. Sets a specific bit.
    /// @details Validates that `e` is in the range of `N`.
    /// @param e Enum value representing the bit to set.
    constexpr void setBit_(E e) {
        auto [field, mask] = makeMask_(e);
        field |= mask;
    }

    /// @brief Internal. Resets a specific bit.
    /// @details Validates that `e` is in the range of `N`.
    /// @param e Enum value representing the bit to set.
    constexpr void resetBit_(E e) {
        auto [field, mask] = makeMask_(e);
        field &= ~mask;
    }

    /// @brief Internal. Changes a specific bit.
    /// @details Validates that `e` is in the range of `N`.
    /// @param on Determines whether to set or reset the bit.
    /// @param e Enum value representing the bit to change.
    [[nodiscard]] constexpr void changeBit_(bool on, E e) {
        on ? setBit_(e) : resetBit_(e);
    }

    /// @brief Checks if a specific bit is on.
    /// @details Validates that `e` is in the range of `N`.
    /// @param e Enum value representing the bit to change.
    /// @return True if the specified bit is on, otherwise false.
    [[nodiscard]] constexpr bool onBit_(E e) const {
        auto [field, mask] = makeMask_(e);
        return (field & mask) != 0;
    }

    /// @brief Checks if a specific bit is off.
    /// @details Validates that `e` is in the range of `N`.
    /// @param e Enum value representing the bit to change.
    /// @return True if the specified bit is off, otherwise false.
    [[nodiscard]] constexpr bool offBit_(E e) const {
        auto [field, mask] = makeMask_(e);
        return (field & mask) == 0;
    }

    typedef u32 T;

    /// @brief Gets bit index and mask for a specific bit.
    /// @details Matches the expression `(1 << e)`. Validates that `e` is in the range of N.
    /// @param e Enum value representing the bit to make.
    /// @return The index and mask for the specified bit.
    [[nodiscard]] constexpr std::pair<T, T> makeMask_(E e) const {
        EI ei = static_cast<EI>(e);
        ASSERT(ei < N);
        return std::pair<T, T>(bits[ei / C], static_cast<T>(1) << (ei % C));
    }

    /// @brief Gets bit index and mask for a specific bit.
    /// @details Matches the expression `(1 << e)`. Validates that `e` is in the range of N.
    /// @param e Enum value representing the bit to make.
    /// @return The index and mask for the specified bit.
    [[nodiscard]] constexpr std::pair<T &, T> makeMask_(E e) {
        EI ei = static_cast<EI>(e);
        ASSERT(ei < N);
        return std::pair<T &, T>(bits[ei / C], static_cast<T>(1) << (ei % C));
    }

    static constexpr size_t C = 8 * sizeof(T);
    std::array<T, (N + C - 1) / C> bits;
};

} // namespace EGG

} // namespace Kinoko
