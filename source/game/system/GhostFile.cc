#include "GhostFile.hh"

#include <egg/core/Decomp.hh>

#include <cstring>

namespace Kinoko::System {

/// @brief Constructor that initializes the raw ghost file buffer to zero
RawGhostFile::RawGhostFile() {
    memset(m_buffer, 0, sizeof(m_buffer));
}

/// @brief Constructor that initializes the raw ghost file buffer with the provided binary data
/// @param rkg Span of the binary data from a ghost file
RawGhostFile::RawGhostFile(std::span<const u8> rkg) {
    init(rkg);
}

/// @brief Default destructor
RawGhostFile::~RawGhostFile() = default;

/// @brief Assignment operator that reinitializes the raw ghost file from the provided binary data
/// @param rkg Span of the binary data from a ghost file
/// @return Reference to the current `RawGhostFile` instance
RawGhostFile &RawGhostFile::operator=(std::span<const u8> rkg) {
    init(rkg);
    return *this;
}

/// @brief Initializes the raw ghost file
/// @param rkg Span of the binary data from a ghost file
/// @details Zeroes the @ref m_buffer. Validates the provided raw ghost file buffer. Decompresses
/// the raw buffer if necessary, otherwise copies the binary data into @ref m_buffer. Finally,
/// validates the input data's sequence counts against the input data the file actually contains.
void RawGhostFile::init(std::span<const u8> rkg) {
    memset(m_buffer, 0, sizeof(m_buffer));

    if (!IsValid(rkg)) {
        PANIC("Invalid RKG header");
    }

    size_t inputSize;
    if (IsCompressed(rkg)) {
        if (!decompress(rkg)) {
            PANIC("Failed to decompress RKG!");
        }

        inputSize = form<u16>(m_buffer + 0xE);
    } else {
        // IsValid() guarantees the size is safe
        memcpy(m_buffer, rkg.data(), rkg.size());

        inputSize =
                std::min(rkg.size() - RKG_HEADER_SIZE, RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE);
    }

    if (!IsInputDataValid({m_buffer + RKG_HEADER_SIZE, inputSize})) {
        PANIC("Invalid sequence counts in RKG!");
    }
}

/// @addr{0x8051D1B4}
/// @brief Decompresses the input data section of the raw ghost file
/// @param rkg Span of the binary data from a ghost file
/// @return `false` if the file is too short or the compressed/uncompressed sizes are invalid,
/// `true` otherwise
/// @pre The raw ghost file buffer must contain a YAZ1 compressed input data section
/// @details Checks that the file buffer is long enough to read the necessary bytes and checks that
/// the compressed size specified by the RKG header is at most the remaining size of the file
/// buffer. Copies the header of the provided `rkg` data into @ref m_buffer and clears its
/// compressed flag, since the resulting input data section will be uncompressed. Gets the size of
/// the uncompressed input data section, decodes it into the buffer after the header, and updates
/// the input data section length in the header accordingly.
bool RawGhostFile::decompress(std::span<const u8> rkg) {
    constexpr size_t YAZ_OFFSET = RKG_HEADER_SIZE + 0x4;

    if (YAZ_OFFSET + EGG::Decomp::YAZ_HEADER_SIZE > rkg.size()) {
        return false;
    }

    u32 compressedSize = form<u32>(rkg.data() + RKG_HEADER_SIZE);
    if (compressedSize > rkg.size() - YAZ_OFFSET) {
        return false;
    }

    memcpy(m_buffer, rkg.data(), RKG_HEADER_SIZE);

    // Unset compressed flag
    *(m_buffer + 0xC) &= 0xF7;

    s32 uncompressedSize = EGG::Decomp::GetExpandSize(rkg.subspan(YAZ_OFFSET));
    if (uncompressedSize <= 0 ||
            static_cast<u32>(uncompressedSize) > RKG_UNCOMPRESSED_INPUT_DATA_SECTION_SIZE) {
        return false;
    }

    EGG::Decomp::DecodeSZS(rkg.subspan(YAZ_OFFSET, compressedSize),
            std::span<u8>(m_buffer + RKG_HEADER_SIZE, sizeof(m_buffer) - RKG_HEADER_SIZE));

    // Set input data section length (big-endian, like the rest of the header)
    m_buffer[0xE] = static_cast<u8>(uncompressedSize >> 8);
    m_buffer[0xF] = static_cast<u8>(uncompressedSize);

    return true;
}

/// @addr{0x8051C120}
/// @brief Checks if the provided raw ghost file buffer contains a valid RKG header
/// @param rkg Span of the binary data from a ghost file
/// @return `true` if the raw ghost file buffer is valid, `false` otherwise
/// @details Checks the length of the binary data to make sure it is within the expected filesize
/// range. Checks that the file magic is present in the first 4 bytes (`RKGD`). Checks that the
/// vehicle and character combo is valid. Requires that the ghost was set within 100 years after
/// 2000 and that the month is within the expected value range. Checks that the course is valid.
/// @warning This function shows that in or after the year 2100, any times set will be considered
/// inauthentic and will not appear in the time trial ghost menu.
bool RawGhostFile::IsValid(std::span<const u8> rkg) {
    if (rkg.size() < RKG_HEADER_SIZE || rkg.size() > RKG_MAX_FILE_SIZE) {
        return false;
    }

    if (strncmp(reinterpret_cast<const char *>(rkg.data()), "RKGD", 4) != 0) {
        return false;
    }

    u32 ids = form<u32>(rkg.data() + 0x8);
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
        return false;
    }
    if (vehicleWeight == WeightClass::Invalid) {
        return false;
    }
    if (charWeight != vehicleWeight) {
        return false;
    }

    // Validate course
    Course course = static_cast<Course>(form<u32>(rkg.data() + 0x4) >> 0x2 & 0x3F);
    if (course > Course::GBA_Shy_Guy_Beach) {
        return false;
    }

    return true;
}

/// @brief Gets the "compressed" flag bit from the provided `.rkg` file data span
/// @param rkg Span of the `.rkg` file data to check for the compressed flag
/// @return `true` if the "compressed" flag is set, `false` otherwise
/// @details Panics if the span is shorter than `0xD` bytes.
bool RawGhostFile::IsCompressed(std::span<const u8> rkg) {
    constexpr size_t OFFSET = 0xC;

    if (rkg.size() < OFFSET + sizeof(u8)) {
        PANIC("Could not read the compressed flag!");
    }

    return ((*(rkg.data() + OFFSET) >> 3) & 1) == 1;
}

/// @brief Checks that the sequence counts of the input data section are valid
/// @param inputs Span of the uncompressed input data section, limited to the bytes the ghost
/// actually contains
/// @return `true` if every stream has at least one sequence and all sequences fit within `inputs`,
/// `false` otherwise
/// @details The input data section starts with the face, direction, and trick sequence counts,
/// followed by 2 bytes of padding. The counts must be greater than zero and must not result in the
/// input data section exceeding the size of `inputs`.
bool RawGhostFile::IsInputDataValid(std::span<const u8> inputs) {
    constexpr size_t COUNTS_SIZE = 0x8;
    constexpr size_t SEQUENCE_SIZE = 0x2;

    if (inputs.size() < COUNTS_SIZE) {
        return false;
    }

    u16 faceCount = form<u16>(inputs.data());
    u16 directionCount = form<u16>(inputs.data() + 0x2);
    u16 trickCount = form<u16>(inputs.data() + 0x4);

    if (faceCount == 0 || directionCount == 0 || trickCount == 0) {
        return false;
    }

    size_t sequenceBytes = (faceCount + directionCount + trickCount) * SEQUENCE_SIZE;
    return COUNTS_SIZE + sequenceBytes <= inputs.size();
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
