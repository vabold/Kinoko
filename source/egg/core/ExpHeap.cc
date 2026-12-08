#include "ExpHeap.hh"

#include <limits>

namespace Kinoko::EGG {

using namespace Abstract::Memory;

/// @addr{0x80226DD0}
/// @brief Constructor
/// @details Sets every group's size to zero.
ExpHeap::GroupSizeRecord::GroupSizeRecord() {
    reset();
}

/// @addr{0x80226E00}
/// @brief Sets every group's size to zero
void ExpHeap::GroupSizeRecord::reset() {
    m_entries.fill(0);
}

/// @addr{0x80226E98}
/// @brief Adds a block's size to its group's total
/// @param groupID The block's group ID
/// @param size The block's size in bytes
void ExpHeap::GroupSizeRecord::addSize(u16 groupID, size_t size) {
    m_entries[groupID] += size;
}

/// @brief Gets the total size of the allocated blocks in a group
/// @param groupID The group ID
/// @return The total size in bytes
size_t ExpHeap::GroupSizeRecord::getGroupSize(u16 groupID) const {
    return m_entries[groupID];
}

/// @addr{0x80226B94}
/// @copydoc Heap::destroy()
void ExpHeap::destroy() {
    Heap *pParent = getParentHeap();
    this->~ExpHeap();
    if (pParent) {
        pParent->free(this);
    }
}

/// @addr{0x80226EFC}
/// @copybrief Heap::getHeapKind()
/// @return @ref Kind::Expanded
Heap::Kind ExpHeap::getHeapKind() const {
    return Kind::Expanded;
}

/// @addr{0x80226C04}
/// @copydoc Heap::alloc()
/// @details Kinoko panics if allocations from the heap are disabled.
void *ExpHeap::alloc(size_t size, s32 align) {
    if (tstDisableAllocation()) {
        PANIC("HEAP ALLOC FAIL (%p, %s): Heap is locked", this, m_name);
    }

    return dynamicCastHandleToExp()->alloc(size, align);
}

/// @addr{0x80226C78}
/// @copydoc Heap::free()
void ExpHeap::free(void *block) {
    dynamicCastHandleToExp()->free(block);
}

/// @addr{0x80226C90}
/// @copydoc Heap::getAllocatableSize()
u32 ExpHeap::getAllocatableSize(s32 align) const {
    return dynamicCastHandleToExp()->getAllocatableSize(align);
}

/// @addr{0x80226CFC}
/// @brief Totals the size of the allocated blocks in each group
/// @param record The record to fill in. Its previous contents are cleared
void ExpHeap::calcGroupSize(GroupSizeRecord *record) {
    record->reset();
    dynamicCastHandleToExp()->visitAllocated(AddGroupSize, GetAddrNum(record));
}

/// @addr{0x80226C98}
/// @brief Sets the group ID that new blocks are tagged with
/// @param groupID The group ID
void ExpHeap::setGroupID(u16 groupID) {
    dynamicCastHandleToExp()->setGroupID(groupID);
}

/// @brief Gets the group ID that new blocks are tagged with
/// @return The group ID
u16 ExpHeap::getGroupID() const {
    return dynamicCastHandleToExp()->getGroupID();
}

/// @brief Gets the low-level heap as an expanded heap
/// @return @ref m_handle as a @ref Abstract::Memory::MEMiExpHeapHead
MEMiExpHeapHead *ExpHeap::dynamicCastHandleToExp() {
    return reinterpret_cast<MEMiExpHeapHead *>(m_handle);
}

/// @brief Gets the low-level heap as an expanded heap
/// @return @ref m_handle as a @ref Abstract::Memory::MEMiExpHeapHead
const MEMiExpHeapHead *ExpHeap::dynamicCastHandleToExp() const {
    return reinterpret_cast<MEMiExpHeapHead *>(m_handle);
}

/// @addr{0x80226CA0}
/// @brief Adds an allocated block's size to its group's total
/// @param block A pointer to the block
/// @param heap Unused
/// @param param A pointer to the @ref GroupSizeRecord, as an integer
/// @details Used as the visitor callback in @ref calcGroupSize().
void ExpHeap::AddGroupSize(void *block, MEMiHeapHead * /* heap */, uintptr_t param) {
    MEMiExpBlockHead *blockHead =
            static_cast<MEMiExpBlockHead *>(SubOffset(block, sizeof(MEMiExpBlockHead)));
    u16 groupID = blockHead->m_attribute.fields.groupId;

    GroupSizeRecord *record = reinterpret_cast<GroupSizeRecord *>(param);
    record->addSize(groupID, blockHead->m_size);
}

/// @addr{0x80226A1C}
/// @brief Creates an expanded heap in a block of memory
/// @param startAddress The start of the memory
/// @param size The size of the memory in bytes
/// @param opt The low-level heap's option flags
/// @return The heap, or `nullptr` if the memory is too small
/// @details The heap object is placed at the start of the memory, and the rest is managed by the
/// heap.
ExpHeap *ExpHeap::Create(void *startAddress, size_t size, u16 opt) {
    ExpHeap *heap = nullptr;

    void *endAddress = RoundDown(AddOffset(startAddress, size), 4);
    startAddress = RoundUp(startAddress, 4);

    size_t addrRange = GetAddrNum(endAddress) - GetAddrNum(startAddress);
    if (startAddress > endAddress || addrRange < sizeof(ExpHeap) + 4) {
        return nullptr;
    }

    void *handleStart = AddOffset(startAddress, sizeof(ExpHeap));
    MEMiExpHeapHead *handle =
            MEMiExpHeapHead::Create(handleStart, addrRange - sizeof(ExpHeap), opt);
    if (handle) {
        heap = new (startAddress) ExpHeap(handle);
    }

    return heap;
}

/// @addr{0x80226AC8}
/// @brief Creates an expanded heap inside another heap
/// @param size The size of the heap in bytes, or `std::numeric_limits<size_t>::max()` to use all
/// of the parent heap's free memory
/// @param pHeap The parent heap, or `nullptr` to use the current heap
/// @param opt The low-level heap's option flags
/// @return The heap, or `nullptr` if it couldn't be created
ExpHeap *ExpHeap::Create(size_t size, Heap *pHeap, u16 opt) {
    ExpHeap *heap = nullptr;

    if (!pHeap) {
        pHeap = Heap::GetCurrentHeap();
    }

    if (size == std::numeric_limits<size_t>::max()) {
        size = pHeap->getAllocatableSize();
    }

    void *block = pHeap->alloc(size, 4);
    if (block) {
        heap = Create(block, size, opt);
        if (heap) {
            heap->setParentHeap(pHeap);
        } else {
            pHeap->free(block);
        }
    }

    return heap;
}

/// @brief Constructor
/// @param handle The low-level heap to wrap
ExpHeap::ExpHeap(MEMiHeapHead *handle) : Heap(handle) {}

/// @addr{0x802269A8}
/// @brief Destructor
/// @details Destroys every @ref Disposer in the heap, then the low-level heap.
ExpHeap::~ExpHeap() {
    dispose();
    dynamicCastHandleToExp()->destroy();
}

} // namespace Kinoko::EGG
