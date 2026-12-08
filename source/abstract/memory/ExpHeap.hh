#pragma once

#include "abstract/memory/HeapCommon.hh"

#include <functional>

namespace Kinoko::Abstract::Memory {

/// @brief A region of memory
struct Region {
    Region(void *start, void *end);
    [[nodiscard]] uintptr_t getRange() const;

    void *start; ///< The start of the region
    void *end;   ///< The end of the region, exclusive
};

struct MEMiExpBlockHead;

/// @brief The links that a block in a @ref MEMiExpBlockList holds to its neighbors
struct MEMiExpBlockLink {
    MEMiExpBlockHead *m_prev; ///< The previous block in the list, or `nullptr` if this is the head
    MEMiExpBlockHead *m_next; ///< The next block in the list, or `nullptr` if this is the tail
};

/// @brief A doubly-linked list of blocks, linked through each block's @ref MEMiExpBlockHead::m_link
struct MEMiExpBlockList {
    MEMiExpBlockHead *insert(MEMiExpBlockHead *block, MEMiExpBlockHead *prev);
    MEMiExpBlockHead *append(MEMiExpBlockHead *block);
    MEMiExpBlockHead *remove(MEMiExpBlockHead *block);

    MEMiExpBlockHead *m_head; ///< The first block in the list, or `nullptr` if the list is empty
    MEMiExpBlockHead *m_tail; ///< The last block in the list, or `nullptr` if the list is empty
};

/// @brief The header before every free or used block in an expanded heap
/// @details The block's memory starts directly after the header, and the block is in either the
/// heap's free list or its used list.
struct MEMiExpBlockHead {
private:
    MEMiExpBlockHead(const Region &region, u16 signature);

public:
    [[nodiscard]] static MEMiExpBlockHead *createFree(const Region &region);
    [[nodiscard]] static MEMiExpBlockHead *createUsed(const Region &region);

    [[nodiscard]] Region getRegion() const;
    [[nodiscard]] void *getMemoryStart() const;
    [[nodiscard]] void *getMemoryEnd() const;

    u16 m_signature; ///< "FR" for a free block or "UD" for a used block

    union {
        u16 val; ///< All of the fields as one value

        /// @brief The individual fields
        struct {
            u16 direction : 1; ///< 0 if the block was allocated from the head, 1 from the tail
            /// @brief The number of unused bytes before the header, which belong to the block
            /// @details These bytes are left over from aligning the block, too few to make a free
            /// block from.
            u16 alignment : 7;
            u16 groupId : 8; ///< The heap's group ID when the block was allocated
        } fields;
    } m_attribute; ///< The allocation details of a used block

    u32 m_size; ///< The size of the block's memory after the header, in bytes
#ifdef BUILD_DEBUG
    u32 m_tag; ///< The block's allocation number in its heap, for finding leaks
#endif
    MEMiExpBlockLink m_link; ///< The block's links in the free list or the used list
};

/// @brief An expanded heap, which can allocate and free blocks anywhere in its memory
/// @details Each block has a @ref MEMiExpBlockHead before it, so the overhead per allocation is
/// `sizeof(MEMiExpBlockHead)`, plus any bytes lost to alignment. Freed blocks are merged with free
/// neighbors, but the heap can still fragment, so blocks that live for a whole scene should be
/// allocated from the head and temporary blocks from the tail.
class MEMiExpHeapHead : public MEMiHeapHead {
private:
    MEMiExpHeapHead(void *end, u16 opt);
    ~MEMiExpHeapHead();

public:
    /// @brief A function called for each used block in @ref visitAllocated()
    /// @details It's passed the block's memory, the heap and the parameter passed to
    /// @ref visitAllocated().
    typedef std::function<void(void *block, MEMiHeapHead *heap, uintptr_t param)> Visitor;

    static MEMiExpHeapHead *Create(void *startAddress, size_t size, u16 flag);
    void destroy();

    void *alloc(size_t size, s32 align);
    void free(void *block);
    [[nodiscard]] u32 getAllocatableSize(s32 align) const;
    void visitAllocated(Visitor visitor, uintptr_t param);

    /// @beginSetters

    /// @addr{0x80199258}
    /// @brief Sets the group ID given to newly allocated blocks
    /// @param groupID The group ID
    void setGroupID(u16 groupID) {
        m_groupId = groupID;
    }

    /// @endSetters

    /// @beginGetters

    /// @addr{0x8019934C}
    /// @brief Gets the group ID given to newly allocated blocks
    /// @return The group ID
    [[nodiscard]] u16 getGroupID() const {
        return m_groupId;
    }

    /// @endGetters

    [[nodiscard]] void *calcUsedEnd();

private:
    /// @brief The options for choosing a free block to allocate from
    enum class eAttribute {
        /// @brief Allocates from the smallest free block that fits, instead of the first one
        BestFitAlloc = 0,
    };

    /// @brief A set of @ref eAttribute options
    typedef EGG::TBitFlag<u16, eAttribute> Attribute;

    [[nodiscard]] void *allocFromHead(size_t size, s32 alignment);
    [[nodiscard]] void *allocFromTail(size_t size, s32 alignment);
    [[nodiscard]] void *allocUsedBlockFromFreeBlock(MEMiExpBlockHead *block, void *address,
            u32 size, s32 direction);
    bool recycleRegion(const Region &initialRegion);

    MEMiExpBlockList m_freeBlocks; ///< The free blocks, in address order
    MEMiExpBlockList m_usedBlocks; ///< The used blocks, in allocation order
    u16 m_groupId;                 ///< The group ID given to newly allocated blocks
#ifdef BUILD_DEBUG
    u32 m_tag; ///< The allocation number given to the most recently allocated block
#endif
    Attribute m_attribute; ///< The options for choosing a free block to allocate from

    static constexpr u32 EXP_HEAP_SIGNATURE = 0x45585048; ///< "EXPH"
};

} // namespace Kinoko::Abstract::Memory
