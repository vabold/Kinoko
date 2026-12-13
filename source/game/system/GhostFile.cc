#include "GhostFile.hh"

#include <egg/core/Decomp.hh>

#include <cstring>

namespace Kinoko::System {

/// @brief Constructor that initializes the raw ghost file buffer to zero
RawGhostFile::RawGhostFile() {
    memset(m_buffer, 0, sizeof(m_buffer));
}

/// @brief Constructor that initializes the raw ghost file buffer with the provided binary data
/// @param rkg Pointer to the binary data from a ghost file
RawGhostFile::RawGhostFile(const u8 *rkg) {
    init(rkg);
}

/// @brief Default destructor
RawGhostFile::~RawGhostFile() = default;

/// @brief Assignment operator that reinitializes the raw ghost file from the provided binary data
/// @param rkg Pointer to the binary data from a ghost file
/// @return Reference to the current `RawGhostFile` instance
/// @details First clears the buffer to avoid stale data before initializing it with the new
/// binary data.
RawGhostFile &RawGhostFile::operator=(const u8 *rkg) {
    memset(m_buffer, 0, sizeof(m_buffer));
    init(rkg);
    return *this;
}

/// @brief Initializes the raw ghost file
/// @param rkg Pointer to the binary data from a ghost file
/// @details Validates the provided raw ghost file buffer, decompresses it if necessary, and copies
/// it into the buffer.
void RawGhostFile::init(const u8 *rkg) {
    if (!IsValid(rkg)) {
        PANIC("Invalid RKG header");
    }

    if (IsCompressed(rkg)) {
        if (!decompress(rkg)) {
            PANIC("Failed to decompress RKG!");
        }
    } else {
        memcpy(m_buffer, rkg, sizeof(m_buffer));
    }
}

/// @addr{0x8051D1B4}
/// @brief Decompresses the input data section of the raw ghost file
/// @param rkg Pointer to the binary data from a ghost file
/// @return `false` if the uncompressed size is invalid, `true` otherwise
/// @pre The raw ghost file buffer must contain a YAZ1 compressed input data section
/// @details Copies the header of the provided `rkg` data into @ref m_buffer and clears its
/// compressed flag, since the resulting input data section will be uncompressed. Gets the size of
/// the uncompressed input data section, decodes it into the buffer after the header, and updates
/// the input data section length in the header accordingly.
bool RawGhostFile::decompress(const u8 *rkg) {
    memcpy(m_buffer, rkg, RKG_HEADER_SIZE);

    // Unset compressed flag
    *(m_buffer + 0xC) &= 0xF7;

    // Get uncompressed size. Skip past 0x4 bytes which represents the size of the compressed data
    s32 uncompressedSize = EGG::Decomp::GetExpandSize(rkg + RKG_HEADER_SIZE + 0x4);

    if (uncompressedSize <= 0 ||
            static_cast<u32>(uncompressedSize) > RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE) {
        return false;
    }

    EGG::Decomp::DecodeSZS(rkg + RKG_HEADER_SIZE + 0x4, m_buffer + RKG_HEADER_SIZE);

    // Set input data section length
    *reinterpret_cast<u16 *>(m_buffer + 0xE) = static_cast<u16>(uncompressedSize);

    return true;
}

/// @addr{0x8051C120}
/// @brief Checks if the provided raw ghost file buffer contains a valid RKG header
/// @param rkg Pointer to the binary data from a ghost file
/// @return `true` if the raw ghost file buffer is valid, `false` otherwise
/// @details Checks that the file magic is present in the first 4 bytes (`RKGD`). Checks that the
/// vehicle and character combo is valid. Requires that the ghost was set within 100 years after
/// 2000 and that the month is within the expected value range.
/// @warning This function shows that in or after the year 2100, any times set will be considered
/// inauthentic and will not appear in the time trial ghost menu.
/// @todo Check for valid controller type?
/// @todo Check lap times sum to race time?
/// @todo Check that month is not 0? The base game does not fail here
/// @todo Check that day is not 0?
bool RawGhostFile::IsValid(const u8 *rkg) {
    if (strncmp(reinterpret_cast<const char *>(rkg), "RKGD", 4) != 0) {
        PANIC("RKG header malformed");
        return false;
    }

    u32 ids = parse<u32>(*reinterpret_cast<const u32 *>(rkg + 0x8));
    Vehicle vehicle = static_cast<Vehicle>(ids >> 0x1a);
    Character character = static_cast<Character>((ids >> 0x14) & 0x3f);
    u8 year = (ids >> 0xd) & 0x7f;
    u8 month = (ids >> 0x9) & 0xf;

    if (vehicle >= Vehicle::Max || character >= Character::Max) {
        return false;
    }

    // We don't check the day since its 5-bit field has a maximum value of 31
    if (year >= 100 || month > 12) {
        return false;
    }

    // Validate weight class match
    WeightClass charWeight = CharacterToWeight(character);
    WeightClass vehicleWeight = VehicleToWeight(vehicle);

    if (charWeight == WeightClass::Invalid) {
        PANIC("Invalid character weight class!");
    }
    if (vehicleWeight == WeightClass::Invalid) {
        PANIC("Invalid vehicle weight class!");
    }
    if (charWeight != vehicleWeight) {
        PANIC("Character/Bike weight class mismatch!");
    }

    return true;
}

/// @brief Gets the "compressed" flag bit from the provided `.rkg` file pointer
/// @param rkg The `.rkg` file pointer to check for the compressed flag
/// @return `true` if the "compressed" flag is set, `false` otherwise
bool RawGhostFile::IsCompressed(const u8 *rkg) {
    return ((*(rkg + 0xC) >> 3) & 1) == 1;
}

/// @addr{0x8051C398}
/// @brief Constructor
/// @param raw The raw ghost file to parse and initialize the `GhostFile` instance from
/// @details Creates a @ref EGG::RamStream to read the header section of the raw ghost file.
GhostFile::GhostFile(const RawGhostFile &raw) : m_inputs(raw.buffer() + RKG_HEADER_SIZE) {
    u8 *streamPtr = const_cast<u8 *>(raw.buffer());
    EGG::RamStream stream(streamPtr, RKG_HEADER_SIZE);
    read(stream);
}

/// @addr{0x8051CF90}
/// @brief Default destructor
GhostFile::~GhostFile() = default;

/// @addr{0x8051C530}
/// @brief Reads and parses the ghost file data from the provided @ref EGG::RamStream
/// @param stream The stream containing the raw ghost file data
void GhostFile::read(EGG::RamStream &stream) {
    stream.skip(0x4); // RKGD

    // 0x04 - 0x07
    u32 data = stream.read_u32();
    m_raceTime = Timer(data);
    m_course = static_cast<Course>(data >> 0x2 & 0x3F);

    // 0x08 - 0x0B (date and controller ID are unused)
    data = stream.read_u32();
    m_vehicle = static_cast<Vehicle>(data >> 0x1A);
    m_character = static_cast<Character>(data >> 0x14 & 0x3F);

    // 0x0C - 0x0F (ghost type and input data length are unused)
    data = stream.read_u32();
    m_driftIsAuto = data >> 0x11 & 0x1;

    stream.skip(0x1); // 0x10: Lap count

    // 0x11 - 0x1F
    for (size_t i = 0; i < 5; ++i) {
        m_lapTimes[i] = Timer(stream.read_u32());
        stream.jump(stream.index() - 1);
    }
}

} // namespace Kinoko::System
