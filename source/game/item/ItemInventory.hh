#pragma once

#include "game/item/ItemId.hh"

namespace Kinoko::Item {

/// @brief Represents the item slot for a particular player
/// @details Tracks the current item id in the slot. For items such as triple mushrooms, it also
/// tracks the number of uses remaining.
class ItemInventory {
public:
    ItemInventory();
    ~ItemInventory();

    void setItem(ItemId id);
    void useItem(int count);
    void clear();

    /// @beginGetters

    /// @brief Gets the number of uses remaining for the current item
    /// @return The number of uses remaining for the current item, @ref m_currentCount
    [[nodiscard]] int currentCount() const {
        return m_currentCount;
    }

    /// @brief Gets the current item id in the slot
    /// @return The @ref ItemId for the current item, @ref m_currentId
    [[nodiscard]] ItemId id() const {
        return m_currentId;
    }

    /// @endGetters

private:
    ItemId m_currentId; ///< The @ref ItemId for the current item
    int m_currentCount; ///< The number of uses remaining for the current item
};

} // namespace Kinoko::Item
