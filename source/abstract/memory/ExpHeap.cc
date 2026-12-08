#include "ExpHeap.hh"

#include <cstdlib>
#include <limits>
#include <new> // placement new

namespace Kinoko::Abstract::Memory {

/// @brief Constructor
/// @param start The start of the region
/// @param end The end of the region, exclusive
Region::Region(void *start, void *end) : start(start), end(end) {}

/// @brief Gets the size of the region
/// @return The size in bytes
uintptr_t Region::getRange() const {
    return GetAddrNum(end) - GetAddrNum(start);
}

/// @brief Inserts a block after another block
/// @param block The block to insert
/// @param prev The block to insert it after, or `nullptr` to insert it at the head
/// @return The inserted block
MEMiExpBlockHead *MEMiExpBlockList::insert(MEMiExpBlockHead *block, MEMiExpBlockHead *prev) {
    MEMiExpBlockHead *next;

    block->m_link.m_prev = prev;
    if (prev) {
        next = prev->m_link.m_next;
        prev->m_link.m_next = block;
    } else {
        next = m_head;
        m_head = block;
    }

    block->m_link.m_next = next;
    if (next) {
        next->m_link.m_prev = block;
    } else {
        m_tail = block;
    }

    return block;
}

/// @brief Adds a block to the end of the list
/// @param block The block to add
/// @return The added block
MEMiExpBlockHead *MEMiExpBlockList::append(MEMiExpBlockHead *block) {
    return insert(block, m_tail);
}

/// @brief Removes a block from the list
/// @param block The block to remove, which must be in this list
/// @return The block that was before it, or `nullptr` if it was the head
/// @details Leaves the removed block's links unchanged.
MEMiExpBlockHead *MEMiExpBlockList::remove(MEMiExpBlockHead *block) {
    MEMiExpBlockHead *prev = block->m_link.m_prev;
    MEMiExpBlockHead *next = block->m_link.m_next;

    if (prev) {
        prev->m_link.m_next = next;
    } else {
        m_head = next;
    }

    if (next) {
        next->m_link.m_prev = prev;
    } else {
        m_tail = prev;
    }

    return prev;
}

/// @brief Constructor
/// @param region The block's region, including the header
/// @param signature "FR" for a free block or "UD" for a used block
/// @details Clears the attributes and links. The block's size is the region's size minus the
/// header.
MEMiExpBlockHead::MEMiExpBlockHead(const Region &region, u16 signature) {
    m_signature = signature;
    m_attribute.val = 0;

    m_size = region.getRange() - sizeof(MEMiExpBlockHead);

    m_link.m_prev = nullptr;
    m_link.m_next = nullptr;
}

/// @brief Creates a free block's header at the start of a region
/// @param region The block's region, including the header
/// @return The header
MEMiExpBlockHead *MEMiExpBlockHead::createFree(const Region &region) {
    constexpr u16 FREE_BLOCK_SIGNATURE = 0x4652; // FR
    return new (region.start) MEMiExpBlockHead(region, FREE_BLOCK_SIGNATURE);
}

/// @brief Creates a used block's header at the start of a region
/// @param region The block's region, including the header
/// @return The header
MEMiExpBlockHead *MEMiExpBlockHead::createUsed(const Region &region) {
    constexpr u16 USED_BLOCK_SIGNATURE = 0x5544; // UD
    return new (region.start) MEMiExpBlockHead(region, USED_BLOCK_SIGNATURE);
}

/// @brief Gets all of the memory that belongs to the block
/// @return The region from the unused alignment bytes before the header to the end of the block's
/// memory
Region MEMiExpBlockHead::getRegion() const {
    return Region(SubOffset(this, m_attribute.fields.alignment), getMemoryEnd());
}

/// @brief Gets the start of the block's memory
/// @return The address directly after the header
void *MEMiExpBlockHead::getMemoryStart() const {
    return AddOffset(this, sizeof(MEMiExpBlockHead));
}

/// @brief Gets the end of the block's memory
/// @return The address just past the block's last byte
void *MEMiExpBlockHead::getMemoryEnd() const {
    return AddOffset(getMemoryStart(), m_size);
}

/// @brief Constructor
/// @param end The end of the heap's memory, exclusive
/// @param opt The heap's options for filling memory
/// @details The heap's memory starts directly after this header, and starts out as one free block.
MEMiExpHeapHead::MEMiExpHeapHead(void *end, u16 opt)
    : MEMiHeapHead(EXP_HEAP_SIGNATURE, AddOffset(this, sizeof(MEMiExpHeapHead)), end, opt) {
    m_groupId = 0;
#ifdef BUILD_DEBUG
    m_tag = 0;
#endif // BUILD_DEBUG
    m_attribute.makeAllZero();

    Region region = Region(getHeapStart(), getHeapEnd());
    MEMiExpBlockHead *block = MEMiExpBlockHead::createFree(region);

    m_freeBlocks.m_head = block;
    m_freeBlocks.m_tail = block;
    m_usedBlocks.m_head = nullptr;
    m_usedBlocks.m_tail = nullptr;
}

/// @addr{0x80198D58}
/// @brief Destructor
MEMiExpHeapHead::~MEMiExpHeapHead() = default;

/// @addr{0x80198CA8}
/// @brief Creates an expanded heap in a region of memory
/// @param startAddress The start of the region
/// @param size The size of the region in bytes
/// @param flag The heap's options for filling memory, as @ref MEMiHeapHead::eOptFlag bits
/// @return The heap, whose header is at the start of the region, or `nullptr` if the region is too
/// small
/// @details The region is shrunk to 4-byte alignment at both ends first.
MEMiExpHeapHead *MEMiExpHeapHead::Create(void *startAddress, size_t size, u16 flag) {
    void *endAddress = AddOffset(startAddress, size);

    startAddress = RoundUp(startAddress, 4);
    endAddress = RoundDown(endAddress, 4);

    uintptr_t startAddrNum = GetAddrNum(startAddress);
    uintptr_t endAddrNum = GetAddrNum(endAddress);

    if (startAddrNum > endAddrNum) {
        return nullptr;
    }

    if (endAddrNum - startAddrNum < sizeof(MEMiExpHeapHead) + sizeof(MEMiExpBlockHead) + 4) {
        return nullptr;
    }

    return new (startAddress) MEMiExpHeapHead(endAddress, flag);
}

/// @brief Destroys the heap
/// @details Doesn't free the heap's memory, which belongs to whoever called @ref Create().
void MEMiExpHeapHead::destroy() {
    this->~MEMiExpHeapHead();
}

/// @addr{0x80198D88}
/// @brief Allocates a block
/// @param size The block's size in bytes. It's rounded up to a multiple of 4, and 0 is treated as 1
/// @param align The block's alignment. A positive value allocates from the head and a negative
/// value allocates from the tail, aligned to its absolute value
/// @return The block, or `nullptr` if there isn't enough space
void *MEMiExpHeapHead::alloc(size_t size, s32 align) {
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

/// @addr{0x80199038}
/// @brief Frees a block
/// @param block The block, or `nullptr` to do nothing
/// @details The block's memory is merged with any free blocks next to it.
void MEMiExpHeapHead::free(void *block) {
    if (!block) {
        return;
    }

    MEMiExpBlockHead *head =
            reinterpret_cast<MEMiExpBlockHead *>(SubOffset(block, sizeof(MEMiExpBlockHead)));

    Region region = head->getRegion();
    m_usedBlocks.remove(head);
    recycleRegion(region);
}

/// @addr{0x80199180}
/// @brief Gets the size of the largest block that can be allocated
/// @param align The block's alignment. Its sign is ignored
/// @return The size in bytes
u32 MEMiExpHeapHead::getAllocatableSize(s32 align) const {
    // Doesn't matter which direction it can be allocated from, take absolute value
    align = std::abs(align);

    u32 maxSize = 0;
    u32 x = std::numeric_limits<u32>::max();

    for (MEMiExpBlockHead *block = m_freeBlocks.m_head; block; block = block->m_link.m_next) {
        void *memptr = block->getMemoryStart();
        void *start = RoundUp(memptr, align);
        void *end = block->getMemoryEnd();

        if (GetAddrNum(start) < GetAddrNum(end)) {
            u32 size = GetAddrNum(end) - GetAddrNum(start);
            u32 offset = GetAddrNum(start) - GetAddrNum(memptr);

            if (maxSize < size || (maxSize == size && x > offset)) {
                maxSize = size;
                x = offset;
            }
        }
    }

    return maxSize;
}

/// @addr{0x801992A8}
/// @brief Calls a function for each used block, in allocation order
/// @param visitor The function to call
/// @param param A value to pass to `visitor`
/// @details `visitor` may free the block it's passed.
void MEMiExpHeapHead::visitAllocated(Visitor visitor, uintptr_t param) {
    for (MEMiExpBlockHead *block = m_usedBlocks.m_head; block;) {
        MEMiExpBlockHead *next = block->m_link.m_next;
        visitor(block->getMemoryStart(), this, param);
        block = next;
    }
}

/// @brief Finds the end of the heap's used memory
/// @return The end of the last free block's header if that block reaches the heap's end, or the
/// heap's end otherwise
/// @details @ref Host::Context uses this to copy only as much of the heap as it needs.
void *MEMiExpHeapHead::calcUsedEnd() {
    MEMiExpBlockHead *tail = m_freeBlocks.m_tail;
    if (tail && tail->getMemoryEnd() == getHeapEnd()) {
        return AddOffset(tail, sizeof(MEMiExpBlockHead));
    }

    return getHeapEnd();
}

/// @addr{0x8019899C}
/// @brief Allocates a block from the free block closest to the head
/// @param size The block's size in bytes
/// @param alignment The block's alignment
/// @return The block, or `nullptr` if no free block is big enough
/// @details With @ref eAttribute::BestFitAlloc, uses the smallest free block that fits instead.
void *MEMiExpHeapHead::allocFromHead(size_t size, s32 alignment) {
    MEMiExpBlockHead *found = nullptr;
    u32 blockSize = -1;
    void *bestAddress = nullptr;

    for (MEMiExpBlockHead *block = m_freeBlocks.m_head; block; block = block->m_link.m_next) {
        void *const memptr = block->getMemoryStart();
        void *const address = RoundUp(memptr, alignment);
        size_t offset = GetAddrNum(address) - GetAddrNum(memptr);

        if (block->m_size < size + offset) {
            continue;
        }

        if (blockSize <= block->m_size) {
            continue;
        }

        found = block;
        blockSize = block->m_size;
        bestAddress = address;

        // This is a valid block to allocate in, but is it the best one?
        if (m_attribute.offBit(eAttribute::BestFitAlloc) || blockSize == size) {
            break;
        }
    }

    if (!found) {
        return nullptr;
    }

    return allocUsedBlockFromFreeBlock(found, bestAddress, size, 0);
}

/// @addr{0x80198A78}
/// @brief Allocates a block from the free block closest to the tail
/// @param size The block's size in bytes
/// @param alignment The block's alignment
/// @return The block, or `nullptr` if no free block is big enough
/// @details The block is placed at the end of the free block. With @ref eAttribute::BestFitAlloc,
/// uses the smallest free block that fits instead.
void *MEMiExpHeapHead::allocFromTail(size_t size, s32 alignment) {
    MEMiExpBlockHead *found = nullptr;
    u32 blockSize = -1;
    void *bestAddress = nullptr;

    for (MEMiExpBlockHead *block = m_freeBlocks.m_tail; block; block = block->m_link.m_prev) {
        void *const start = block->getMemoryStart();
        void *const endAddr = AddOffset(start, block->m_size);
        void *const end = RoundDown(SubOffset(endAddr, size), alignment);

        if (static_cast<intptr_t>(GetAddrNum(end) - GetAddrNum(start)) < 0) {
            continue;
        }

        if (blockSize <= block->m_size) {
            continue;
        }

        found = block;
        blockSize = block->m_size;
        bestAddress = end;

        // This is a valid block to allocate in, but is it the best one?
        if (m_attribute.offBit(eAttribute::BestFitAlloc) || blockSize == size) {
            break;
        }
    }

    if (!found) {
        return nullptr;
    }

    return allocUsedBlockFromFreeBlock(found, bestAddress, size, 1);
}

/// @addr{0x80198798}
/// @brief Allocates a used block inside a free block
/// @param block The free block
/// @param address Where the used block's memory starts
/// @param size The used block's size in bytes
/// @param direction 0 if allocating from the head, 1 if from the tail
/// @return `address`
/// @details The memory before and after the used block becomes new free blocks, unless there isn't
/// room for a block's header and 4 bytes. Leftover bytes before the used block are recorded in its
/// @ref MEMiExpBlockHead::m_attribute, and leftover bytes after it are added to its size.
void *MEMiExpHeapHead::allocUsedBlockFromFreeBlock(MEMiExpBlockHead *block, void *address, u32 size,
        s32 direction) {
    // The left region represents the free block created to the left of the new memory block
    // The right region represents the free block created to the right of the new memory block
    // address -> address + size exists entirely between leftRegion.end and rightRegion.start
    Region leftRegion = block->getRegion();
    Region rightRegion = Region(AddOffset(address, size), leftRegion.end);
    leftRegion.end = SubOffset(address, sizeof(MEMiExpBlockHead));

    MEMiExpBlockHead *prev = m_freeBlocks.remove(block);

    if (leftRegion.getRange() < sizeof(MEMiExpBlockHead) + 4) {
        // Not enough room to insert a free memory block
        leftRegion.end = leftRegion.start;
    } else {
        prev = m_freeBlocks.insert(MEMiExpBlockHead::createFree(leftRegion), prev);
    }

    if (rightRegion.getRange() < sizeof(MEMiExpBlockHead) + 4) {
        // Not enough room to insert a free memory block
        rightRegion.start = rightRegion.end;
    } else {
        m_freeBlocks.insert(MEMiExpBlockHead::createFree(rightRegion), prev);
    }

    fillAllocMemory(leftRegion.end, GetAddrNum(rightRegion.start) - GetAddrNum(leftRegion.end));

    // Now that the free blocks are cleared away, create a new used block
    Region region = Region(SubOffset(address, sizeof(MEMiExpBlockHead)), rightRegion.start);
    MEMiExpBlockHead *head = MEMiExpBlockHead::createUsed(region);

    head->m_attribute.fields.direction = direction;
    head->m_attribute.fields.alignment = GetAddrNum(head) - GetAddrNum(leftRegion.end);
    head->m_attribute.fields.groupId = m_groupId;
#ifdef BUILD_DEBUG
    head->m_tag = ++m_tag;
#endif // BUILD_DEBUG

    m_usedBlocks.append(head);

    return address;
}

/// @addr{0x80198B40}
/// @brief Returns a freed block's memory to the free list
/// @param initialRegion The freed block's region, including its header
/// @return `true` if the memory was added to the free list, `false` if it was too small for a free
/// block's header
/// @details Merges the memory with the free blocks directly before and after it, if there are any.
bool MEMiExpHeapHead::recycleRegion(const Region &initialRegion) {
    MEMiExpBlockHead *block = nullptr;
    Region region = initialRegion;

    for (MEMiExpBlockHead *search = m_freeBlocks.m_head; search; search = search->m_link.m_next) {
        if (search < initialRegion.start) {
            block = search;
            continue;
        }

        if (search == initialRegion.end) {
            region.end = search->getMemoryEnd();
            m_freeBlocks.remove(search);
            fillNoUseMemory(search, sizeof(MEMiExpBlockHead));
        }

        break;
    }

    if (block && block->getMemoryEnd() == initialRegion.start) {
        region.start = block;
        block = m_freeBlocks.remove(block);
    }

    if (region.getRange() < sizeof(MEMiExpBlockHead)) {
        return false;
    }

    fillFreeMemory(initialRegion.start, initialRegion.getRange());
    m_freeBlocks.insert(MEMiExpBlockHead::createFree(region), block);
    return true;
}

} // namespace Kinoko::Abstract::Memory
