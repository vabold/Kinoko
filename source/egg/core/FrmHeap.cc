#include "FrmHeap.hh"

namespace Kinoko::EGG {

using namespace Abstract::Memory;

/// @copydoc Heap::destroy()
void FrmHeap::destroy() {
    Heap *pParent = getParentHeap();
    this->~FrmHeap();
    if (pParent) {
        pParent->free(this);
    }
}

/// @copybrief Heap::getHeapKind()
/// @return @ref Kind::Frame
Heap::Kind FrmHeap::getHeapKind() const {
    return Kind::Frame;
}

/// @copydoc Heap::alloc()
/// @details Kinoko panics if allocations from the heap are disabled.
void *FrmHeap::alloc(size_t size, s32 align) {
    if (tstDisableAllocation()) {
        PANIC("HEAP ALLOC FAIL (%p, %s): Heap is locked", this, m_name);
    }

    return dynamicCastHandleToFrm()->alloc(size, align);
}

/// @brief Does nothing
/// @param block Unused
/// @details A frame heap can only free everything after a point at its head or tail, not a single
/// block, so freeing by block isn't supported.
void FrmHeap::free(void * /* block */) {}

/// @copydoc Heap::getAllocatableSize()
u32 FrmHeap::getAllocatableSize(s32 align) const {
    return dynamicCastHandleToFrm()->getAllocatableSize(align);
}

/// @brief Gets the low-level heap as a frame heap
/// @return @ref m_handle as a @ref Abstract::Memory::MEMiFrmHeapHead
MEMiFrmHeapHead *FrmHeap::dynamicCastHandleToFrm() {
    return reinterpret_cast<MEMiFrmHeapHead *>(m_handle);
}

/// @brief Gets the low-level heap as a frame heap
/// @return @ref m_handle as a @ref Abstract::Memory::MEMiFrmHeapHead
const MEMiFrmHeapHead *FrmHeap::dynamicCastHandleToFrm() const {
    return reinterpret_cast<MEMiFrmHeapHead *>(m_handle);
}

/// @brief Creates a frame heap in a block of memory
/// @param startAddress The start of the memory
/// @param size The size of the memory in bytes
/// @param opt The low-level heap's option flags
/// @return The heap, or `nullptr` if the memory is too small
/// @details The heap object is placed at the start of the memory, and the rest is managed by the
/// heap.
FrmHeap *FrmHeap::Create(void *startAddress, size_t size, u16 opt) {
    FrmHeap *heap = nullptr;

    void *endAddress = RoundDown(AddOffset(startAddress, size), 4);
    startAddress = RoundUp(startAddress, 4);

    size_t addrRange = GetAddrNum(endAddress) - GetAddrNum(startAddress);
    if (startAddress > endAddress || addrRange < sizeof(FrmHeap) + 4) {
        return nullptr;
    }

    void *handleStart = AddOffset(startAddress, sizeof(FrmHeap));
    MEMiFrmHeapHead *handle =
            MEMiFrmHeapHead::create(handleStart, addrRange - sizeof(FrmHeap), opt);
    if (handle) {
        heap = new (startAddress) FrmHeap(handle);
    }

    return heap;
}

/// @brief Creates a frame heap inside another heap
/// @param size The size of the heap in bytes, or `std::numeric_limits<size_t>::max()` to use all
/// of the parent heap's free memory
/// @param pHeap The parent heap, or `nullptr` to use the current heap
/// @param opt The low-level heap's option flags
/// @return The heap, or `nullptr` if it couldn't be created
FrmHeap *FrmHeap::Create(size_t size, Heap *pHeap, u16 opt) {
    FrmHeap *heap = nullptr;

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
FrmHeap::FrmHeap(MEMiHeapHead *handle) : Heap(handle) {}

/// @brief Destructor
/// @details Destroys every @ref Disposer in the heap, then the low-level heap.
FrmHeap::~FrmHeap() {
    dispose();
    dynamicCastHandleToFrm()->destroy();
}

} // namespace Kinoko::EGG
