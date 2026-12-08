#include "FrameHeap.hh"

#include <cstdlib>

namespace Kinoko::Abstract::Memory {

/// @brief Constructor
/// @param end The end of the heap's memory, exclusive
/// @param opt The heap's options for filling memory
/// @details The heap's memory starts directly after this header.
MEMiFrmHeapHead::MEMiFrmHeapHead(void *end, u16 opt)
    : MEMiHeapHead(FRM_HEAP_SIGNATURE, AddOffset(this, sizeof(MEMiFrmHeapHead)), end, opt),
      m_headAllocator(getHeapStart()),
      m_tailAllocator(getHeapEnd()) {}

/// @addr{0x801994B4}
/// @brief Destructor
MEMiFrmHeapHead::~MEMiFrmHeapHead() = default;

/// @addr{0x80199430}
/// @brief Creates a frame heap in a region of memory
/// @param startAddress The start of the region
/// @param size The size of the region in bytes
/// @param flag The heap's options for filling memory, as @ref MEMiHeapHead::eOptFlag bits
/// @return The heap, whose header is at the start of the region, or `nullptr` if the region is too
/// small
/// @details The region is shrunk to 4-byte alignment at both ends first.
MEMiFrmHeapHead *MEMiFrmHeapHead::Create(void *startAddress, size_t size, u16 flag) {
    void *endAddress = AddOffset(startAddress, size);

    startAddress = RoundUp(startAddress, 4);
    endAddress = RoundDown(endAddress, 4);

    uintptr_t startAddrNum = GetAddrNum(startAddress);
    uintptr_t endAddrNum = GetAddrNum(endAddress);

    if (startAddrNum > endAddrNum) {
        return nullptr;
    }

    if (endAddrNum - startAddrNum < sizeof(MEMiFrmHeapHead) + 4) {
        return nullptr;
    }

    return new (startAddress) MEMiFrmHeapHead(endAddress, flag);
}

/// @brief Destroys the heap
/// @details Doesn't free the heap's memory, which belongs to whoever called @ref Create().
void MEMiFrmHeapHead::destroy() {
    this->~MEMiFrmHeapHead();
}

/// @addr{0x801994E4}
/// @brief Allocates a block
/// @param size The block's size in bytes. It's rounded up to a multiple of 4, and 0 is treated as 1
/// @param align The block's alignment. A positive value allocates from the head and a negative
/// value allocates from the tail, aligned to its absolute value
/// @return The block, or `nullptr` if there isn't enough space
void *MEMiFrmHeapHead::alloc(size_t size, s32 align) {
    if (size == 0) {
        size = 1;
    }
    size = RoundUp(size, 4);

    void *block = nullptr;
    if (align >= 0) {
        block = allocFromHead(size, align);
    } else {
        block = allocFromTail(size, -align);
    }

    return block;
}

/// @addr{0x801996A4}
/// @brief Gets the size of the largest block that can be allocated
/// @param align The block's alignment. Its sign is ignored
/// @return The size in bytes
u32 MEMiFrmHeapHead::getAllocatableSize(s32 align) const {
    // Doesn't matter which direction it can be allocated from, take absolute value
    align = std::abs(align);
    void *block = RoundUp(m_headAllocator, align);
    return block > m_tailAllocator ? 0 : GetAddrNum(SubOffset(m_tailAllocator, GetAddrNum(block)));
}

/// @brief Finds the end of the heap's used memory
/// @return The end of the blocks allocated from the head, or the heap's end if anything was
/// allocated from the tail
/// @details @ref Host::Context uses this to copy only as much of the heap as it needs.
void *MEMiFrmHeapHead::calcUsedEnd() {
    return m_tailAllocator == getHeapEnd() ? m_headAllocator : getHeapEnd();
}

/// @brief Allocates a block after the blocks allocated from the head
/// @param size The block's size in bytes
/// @param alignment The block's alignment
/// @return The block, or `nullptr` if there isn't enough space
void *MEMiFrmHeapHead::allocFromHead(size_t size, s32 alignment) {
    void *start = RoundUp(m_headAllocator, alignment);
    void *end = AddOffset(start, size);

    if (end > m_tailAllocator) {
        return nullptr;
    }

    fillAllocMemory(start, size);
    m_headAllocator = end;
    return start;
}

/// @brief Allocates a block before the blocks allocated from the tail
/// @param size The block's size in bytes
/// @param alignment The block's alignment
/// @return The block, or `nullptr` if there isn't enough space
void *MEMiFrmHeapHead::allocFromTail(size_t size, s32 alignment) {
    void *start = RoundDown(SubOffset(m_tailAllocator, size), alignment);

    if (start < m_headAllocator) {
        return nullptr;
    }

    fillAllocMemory(start, size);
    m_tailAllocator = start;
    return start;
}

} // namespace Kinoko::Abstract::Memory
