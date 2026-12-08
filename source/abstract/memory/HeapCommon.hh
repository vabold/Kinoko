#pragma once

#include "abstract/memory/List.hh"

#include <egg/core/BitFlag.hh>

#include <array>

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

namespace Abstract::Memory {

/// @brief The header shared by every MEM heap: its bounds, its options and its place in the heap
/// tree
/// @details The header sits at the start of the heap's memory, just before the region it manages.
/// Heaps form a tree: a heap created inside another heap's memory is in that heap's
/// @ref m_childList, and a heap that isn't inside any other heap is in @ref s_rootList.
class MEMiHeapHead {
    /// @brief Saves and restores @ref s_rootList when switching contexts
    friend class Host::Context;

public:
    /// @brief The kinds of memory filled with a debug pattern when @ref eOptFlag::DebugFillAlloc is
    /// set
    enum class FillType {
        NoUse = 0, ///< Memory that has never been allocated, such as a new heap's region
        Alloc = 1, ///< A newly allocated block
        Free = 2,  ///< A newly freed block
    };

    /// @brief The options for filling memory when it's allocated
    enum class eOptFlag {
        ZeroFillAlloc = 0,  ///< Fills newly allocated blocks with zeroes
        DebugFillAlloc = 1, ///< Fills memory with a debug pattern for its @ref FillType
    };

    /// @brief A set of @ref eOptFlag options
    typedef EGG::TBitFlag<u16, eOptFlag> OptFlag;

    /// @beginGetters

    /// @brief Gets the heaps created inside this heap's memory
    /// @return The list of child heaps
    [[nodiscard]] MEMList &getChildList() {
        return m_childList;
    }

    /// @brief Gets the start of the memory this heap manages
    /// @return The first address after the heap's header
    [[nodiscard]] void *getHeapStart() {
        return m_heapStart;
    }

    /// @brief Gets the end of the memory this heap manages
    /// @return The address just past the heap's last byte
    [[nodiscard]] void *getHeapEnd() {
        return m_heapEnd;
    }

    /// @brief Gets the heaps that aren't inside any other heap
    /// @return The list of root heaps
    [[nodiscard]] static MEMList &GetRootList() {
        return s_rootList;
    }

    /// @endGetters

    [[nodiscard]] static u32 GetFillVal(FillType type);
    [[nodiscard]] static MEMiHeapHead *FindContainHeap(const void *block);

    /// @brief Gets the offset of a heap's @ref MEMLink, for heap lists
    /// @return The offset of @ref m_link within @ref MEMiHeapHead, in bytes
    [[nodiscard]] static constexpr u16 GetLinkOffset() {
        return offsetof(MEMiHeapHead, m_link);
    }

protected:
    MEMiHeapHead(u32 signature, void *heapStart, void *heapEnd, const OptFlag &opt);
    ~MEMiHeapHead();

    void fillNoUseMemory(void *address, u32 size);
    void fillAllocMemory(void *address, u32 size);
    void fillFreeMemory(void *address, u32 size);

private:
    [[nodiscard]] static MEMiHeapHead *FindContainHeap(MEMList *list, const void *block);
    [[nodiscard]] MEMList &findListContainHeap() const;

    u32 m_signature;         ///< Identifies the kind of heap, or 0 once the heap is destroyed
    const OptFlag m_optFlag; ///< The heap's options for filling memory
    MEMLink m_link;          ///< This heap's link in its parent's child list or the root list
    MEMList m_childList;     ///< The heaps created inside this heap's memory
    void *const m_heapStart; ///< The first address after the heap's header
    void *const m_heapEnd;   ///< The address just past the heap's last byte

    static MEMList s_rootList; ///< The heaps that aren't inside any other heap

    /// @brief The debug fill patterns, indexed by @ref FillType
    static constexpr std::array<u32, 3> s_fillVals = {{
            0xC3C3C3C3,
            0xF3F3F3F3,
            0xD3D3D3D3,
    }};
};

} // namespace Abstract::Memory

} // namespace Kinoko
