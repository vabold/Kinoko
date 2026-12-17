#pragma once

/// Based off https://github.com/em-eight/mkw/blob/master/source/game/util/Random.cpp

#include <Common.hh>

namespace Kinoko::System {

/// @brief The game's random number generator (RNG)
/// @details The RNG is a linear congruential generator (LCG) with a 64-bit state, using the
/// following formula:
/// @f[
///     X_{n+1} = (A \cdot X_n + C) \bmod 2^{64}
/// @f]
/// where:
/// - @f$ A = \mathrm{0x690379B2B2E3D431} @f$
/// - @f$ C = \mathrm{0x508EBD} @f$
///
/// Random numbers are taken from the upper 32 bits of the state.
/// @see https://en.wikipedia.org/wiki/Linear_congruential_generator
class Random {
public:
    /// @brief Constructor that sets the initial RNG state
    /// @param seed The initial seed value for the RNG
    /// @details Sets both @ref m_x and @ref m_seed to `seed`.
    Random(u32 seed) : m_x(seed), m_seed(seed) {}

    /// @brief Copy constructor
    /// @param rhs The @ref Random instance to copy from
    /// @details Marked explicit to prevent accidental copies when a reference was intended.
    explicit Random(const Random &rhs) = default;

    /// @brief Default destructor
    ~Random() = default;

    /// @brief Advances the RNG state to the next value
    void next() {
        m_x = A * m_x + C;
    }

    /// @brief Advances the RNG state and returns its upper 32 bits
    /// @return The upper 32 bits of the new RNG state
    [[nodiscard]] u32 getU32() {
        next();
        return static_cast<u32>(m_x >> 0x20);
    }

    /// @brief Advances the RNG state and returns a random integer in the range `[0, range)`
    /// @param range The exclusive upper bound of the random value
    /// @return The upper 32 bits of the new RNG state, scaled to the range `[0, range)`
    [[nodiscard]] u32 getU32(u32 range) {
        next();
        return ((m_x >> 0x20) * range) >> 0x20;
    }

    /// @brief Advances the RNG state and returns a random float in the range `[0.0f, 1.0f]`
    /// @return The upper 32 bits of the new RNG state, scaled to the range `[0.0f, 1.0f]`
    [[nodiscard]] f32 getF32() {
        return MUL * static_cast<f32>(getU32());
    }

    /// @brief Advances the RNG state and returns a random float in the range `[0.0f, range]`
    /// @param range The upper bound of the random value
    /// @return The result of @ref getF32() scaled by `range`
    [[nodiscard]] f32 getF32(f32 range) {
        return range * getF32();
    }

    /// @beginGetters

    /// @brief Gets the current state of the RNG
    /// @return The current state, @ref m_x
    [[nodiscard]] u64 val() const {
        return m_x;
    }

    /// @brief Gets the initial seed value for the RNG
    /// @return The initial seed, @ref m_seed
    [[nodiscard]] u64 seed() const {
        return m_seed;
    }

    /// @endGetters

private:
    u64 m_x;    ///< The current state of the RNG
    u64 m_seed; ///< The initial seed value for the RNG

    static constexpr u64 A = 0x690379B2B2E3D431;     ///< The LCG multiplier
    static constexpr u32 C = 0x508EBD;               ///< The LCG increment
    static constexpr f32 MUL = 1.0f / 4294967296.0f; ///< Converts a u32 to a float: 1 / (2 ^ 32)
};

} // namespace Kinoko::System
