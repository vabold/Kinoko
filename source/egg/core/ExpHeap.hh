#pragma once

#include "egg/core/Heap.hh"

#include <abstract/memory/ExpHeap.hh>

namespace Kinoko::EGG {

/// @brief An expanded heap, which can allocate and free blocks anywhere in the memory it manages
/// @details Because blocks are carved out of the heap's memory exactly, there is no internal
/// fragmentation, but external fragmentation is still possible. Allocating temporary blocks from
/// the tail and long-lived blocks from the head is recommended. Each allocation has an overhead of
/// `sizeof(Abstract::Memory::MEMiExpBlockHead)`.
class ExpHeap final : public Heap {
public:
    /// @brief The total size of the allocated blocks in each group, for memory profiling
    /// @details Every block is tagged with a group ID (0 by default). Filled in by
    /// @ref ExpHeap::calcGroupSize().
    class GroupSizeRecord {
    public:
        GroupSizeRecord();
        void reset();
        void addSize(u16 groupID, size_t size);

        /// @beginGetters

        [[nodiscard]] size_t getGroupSize(u16 groupID) const;

        /// @brief Gets the number of groups
        /// @return The number of groups
        [[nodiscard]] constexpr size_t size() const {
            return m_entries.size();
        }

        /// @endGetters

    private:
        std::array<size_t, 256> m_entries; ///< The total size of the blocks in each group
    };

    void destroy() override;
    [[nodiscard]] Kind getHeapKind() const override;
    [[nodiscard]] void *alloc(size_t size, s32 align) override;
    void free(void *block) override;
    [[nodiscard]] u32 getAllocatableSize(s32 align = 4) const override;

    void calcGroupSize(GroupSizeRecord *record);

    void setGroupID(u16 groupID);
    [[nodiscard]] u16 getGroupID() const;

    [[nodiscard]] Abstract::Memory::MEMiExpHeapHead *dynamicCastHandleToExp();
    [[nodiscard]] const Abstract::Memory::MEMiExpHeapHead *dynamicCastHandleToExp() const;

    static void AddGroupSize(void *block, Abstract::Memory::MEMiHeapHead *heap, uintptr_t param);

    [[nodiscard]] static ExpHeap *Create(void *startAddress, size_t size, u16 opt);
    [[nodiscard]] static ExpHeap *Create(size_t size, Heap *heap, u16 opt);

private:
    ExpHeap(Abstract::Memory::MEMiHeapHead *handle);
    ~ExpHeap() override;
};

} // namespace Kinoko::EGG
