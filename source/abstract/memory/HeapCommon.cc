#include "HeapCommon.hh"

#include <Logger.hh>

#include <cstring>
#include <type_traits>

namespace Kinoko::Abstract::Memory {

/// @brief Gets the debug fill pattern for a kind of memory
/// @param type The kind of memory
/// @return The fill pattern
u32 MEMiHeapHead::GetFillVal(FillType type) {
    size_t t = static_cast<std::underlying_type_t<FillType>>(type);
    ASSERT(t < s_fillVals.size());
    return s_fillVals[t];
}

/// @addr{0x80198658}
/// @brief Finds the innermost heap that contains a block of memory
/// @param block The address to look for
/// @return The innermost heap whose region contains `block`, or `nullptr` if there is none
MEMiHeapHead *MEMiHeapHead::FindContainHeap(const void *block) {
    return FindContainHeap(&s_rootList, block);
}

/// @addr{0x8019832C}
/// @brief Constructor
/// @param signature Identifies the kind of heap
/// @param heapStart The start of the memory the heap manages
/// @param heapEnd The end of the memory the heap manages, exclusive
/// @param opt The heap's options for filling memory
/// @details Fills the heap's memory with the @ref FillType::NoUse pattern if
/// @ref eOptFlag::DebugFillAlloc is set. Then adds the heap to the child list of the heap that
/// contains it, or to @ref s_rootList if no heap does.
MEMiHeapHead::MEMiHeapHead(u32 signature, void *heapStart, void *heapEnd, const OptFlag &opt)
    : m_signature(signature),
      m_optFlag(opt),
      m_childList(MEMList(GetLinkOffset())),
      m_heapStart(heapStart),
      m_heapEnd(heapEnd) {
    fillNoUseMemory(heapStart, GetAddrNum(heapEnd) - GetAddrNum(heapStart));

    findListContainHeap().append(this);
}

/// @addr{0x801984EC}
/// @brief Destructor
/// @details Removes the heap from its parent's child list or from @ref s_rootList, and clears
/// @ref m_signature.
MEMiHeapHead::~MEMiHeapHead() {
    findListContainHeap().remove(this);
    m_signature = 0;
}

/// @brief Fills memory that has never been allocated with a debug pattern
/// @param address The start of the memory
/// @param size The size of the memory in bytes
/// @details Only fills the memory if @ref eOptFlag::DebugFillAlloc is set.
void MEMiHeapHead::fillNoUseMemory(void *address, u32 size) {
    if (m_optFlag.onBit(eOptFlag::DebugFillAlloc)) {
        memset(address, GetFillVal(FillType::NoUse), size);
    }
}

/// @brief Fills a newly allocated block
/// @param address The start of the block
/// @param size The size of the block in bytes
/// @details Fills the block with the @ref FillType::Alloc pattern if @ref eOptFlag::DebugFillAlloc
/// is set, or else with zeroes if @ref eOptFlag::ZeroFillAlloc is set.
void MEMiHeapHead::fillAllocMemory(void *address, u32 size) {
    if (m_optFlag.onBit(eOptFlag::DebugFillAlloc)) {
        memset(address, GetFillVal(FillType::Alloc), size);
    } else if (m_optFlag.onBit(eOptFlag::ZeroFillAlloc)) {
        memset(address, 0, size);
    }
}

/// @brief Fills a newly freed block with a debug pattern
/// @param address The start of the block
/// @param size The size of the block in bytes
/// @details Only fills the block if @ref eOptFlag::DebugFillAlloc is set.
void MEMiHeapHead::fillFreeMemory(void *address, u32 size) {
    if (m_optFlag.onBit(eOptFlag::DebugFillAlloc)) {
        memset(address, GetFillVal(FillType::Free), size);
    }
}

/// @addr{0x801981EC}
/// @brief Finds the innermost heap in a list, or in its descendants, that contains a block
/// @param list The heaps to search
/// @param block The address to look for
/// @return The innermost heap whose region contains `block`, or `nullptr` if there is none
MEMiHeapHead *MEMiHeapHead::FindContainHeap(MEMList *list, const void *block) {
    MEMiHeapHead *heap = nullptr;

    while ((heap = reinterpret_cast<MEMiHeapHead *>(list->getNext(heap)))) {
        if (GetAddrNum(heap->m_heapStart) > GetAddrNum(block) ||
                GetAddrNum(block) >= GetAddrNum(heap->m_heapEnd)) {
            continue;
        }

        MEMiHeapHead *search = FindContainHeap(&heap->m_childList, block);
        if (search) {
            return search;
        }

        return heap;
    }

    return nullptr;
}

/// @brief Finds the list this heap belongs in
/// @return The child list of the heap that contains this heap, or @ref s_rootList if no heap does
MEMList &MEMiHeapHead::findListContainHeap() const {
    MEMiHeapHead *containHeap = FindContainHeap(this);
    return containHeap ? containHeap->getChildList() : GetRootList();
}

MEMList MEMiHeapHead::s_rootList = MEMList(MEMiHeapHead::GetLinkOffset());

} // namespace Kinoko::Abstract::Memory
