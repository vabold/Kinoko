#include "ItemInventory.hh"

namespace Kinoko::Item {

/// @brief Default constructor
ItemInventory::ItemInventory() = default;

/// @brief Default destructor
ItemInventory::~ItemInventory() = default;

/// @addr{0x807BC940}
/// @brief Adds the specified @ref ItemId to the player's inventory
/// @param id The @ref ItemId to add to the player's inventory
/// @details For the purposes of Kinoko, we simplify logic in this function to just assign a
/// count of 3 for the triple mushroom item.
void ItemInventory::setItem(ItemId id) {
    constexpr int MUSHROOM_COUNT = 3;

    m_currentId = id;
    m_currentCount = MUSHROOM_COUNT;
}

/// @addr{0x807BC97C}
/// @brief Updates the count to reflect using an item, clearing the id if @ref m_currentCount
/// reaches 0
/// @param count The number of uses of the item to consume
void ItemInventory::useItem(int count) {
    m_currentCount -= count;
    if (m_currentCount > 0) {
        return;
    }

    clear();
}

/// @addr{0x807BC9C0}
/// @brief Clears the item slot and resets the count to 0
/// @details This is called when the player either uses up the item in their slot, falls
/// out-of-bounds, or hits an object whose reaction causes the player to lose their
/// item.
void ItemInventory::clear() {
    m_currentId = ItemId::None;
    m_currentCount = 0;
}

} // namespace Kinoko::Item
