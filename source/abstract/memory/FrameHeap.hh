#pragma once

#include "abstract/memory/HeapCommon.hh"

namespace Kinoko::Abstract::Memory {

/// @brief A frame heap, which allocates blocks one after another from either end of its memory
/// @details Blocks are allocated upward from the head and downward from the tail, with no header
/// per block. Individual blocks can't be freed.
class MEMiFrmHeapHead : public MEMiHeapHead {
private:
    MEMiFrmHeapHead(void *end, u16 opt);
    ~MEMiFrmHeapHead();

public:
    static MEMiFrmHeapHead *Create(void *startAddress, size_t size, u16 flag);
    void destroy();

    void *alloc(size_t size, s32 align);
    // Freeing by block is invalid
    // Freeing by flag is not implemented in Kinoko
    // void free(u32 flag);
    [[nodiscard]] u32 getAllocatableSize(s32 align) const;

    [[nodiscard]] void *calcUsedEnd();

private:
    [[nodiscard]] void *allocFromHead(size_t size, s32 alignment);
    [[nodiscard]] void *allocFromTail(size_t size, s32 alignment);

    void *m_headAllocator; ///< The end of the blocks allocated from the head
    void *m_tailAllocator; ///< The start of the blocks allocated from the tail

    static constexpr u32 FRM_HEAP_SIGNATURE = 0x46524d48; ///< "FRMH"
};

} // namespace Kinoko::Abstract::Memory
