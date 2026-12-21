// source/game/item -> kinoko.item

#include "Bindings.hh"

#include <game/item/ItemDirector.hh>
#include <game/item/KartItem.hh>

namespace Kinoko::Bindings {

void BindItem(nb::module_ &item) {
    using namespace Item;
    using eFlags = KartItem::eFlags;

    auto DirectorKartItem = [](size_t idx) {
        CheckPlayerIdx(idx);
        const auto &itemDirector = Singleton<ItemDirector>();
        return &itemDirector.kartItem(idx);
    };

    auto DirectorItemInventory = [](size_t idx) {
        CheckPlayerIdx(idx);
        return &Singleton<ItemDirector>().itemInventory(idx);
    };

    // Kinoko only models the items time trials use
    KINOKO_ENUM(item, ItemId,
            "Maps between items and their unique identifier. Only Triple Mushrooms are included "
            "for Kinoko.")
            .KINOKO_VALUE(ItemId, TripleMushroom)
            .value("NoItem", ItemId::None);

    KINOKO_CLASS(item, ItemInventory, "The state of a player's item slot")
            .KINOKO_PROP(ItemInventory, "current_count", currentCount,
                    "The number of remaining items")
            .KINOKO_PROP(ItemInventory, "id", id, "The `ItemId` of the player's current item");

    auto kartItem = KINOKO_CLASS(item, KartItem,
            "Manages the state of a kart's item inventory and flags that control whether the "
            "player can currently use an item");

    KINOKO_ENUM(kartItem, eFlags,
            "Flags pertaining to the ability to use an item and the controller input state")
            .KINOKO_VALUE(eFlags, Lockout,
                    "Set during respawns, cannons, and certain collision reactions, which block "
                    "item usage")
            .KINOKO_VALUE(eFlags, ItemButtonHold, "The item button is currently being pressed")
            .KINOKO_VALUE(eFlags, ItemButtonActivation,
                    "The item button started being pressed this frame");

    kartItem.KINOKO_REF_PROP(KartItem, "inventory", inventory, "The item inventory of this player")
            .KINOKO_FLAGS_PROP(KartItem, "flags", flags, eFlags,
                    "The item flags that are currently on");

    KINOKO_CLASS(item, ItemDirector,
            "Singleton that manages item state for all players in the race")
            .def_static("kart_item", DirectorKartItem, nb::arg("idx") = 0, nb::rv_policy::reference,
                    "Gets a player's item state, where `idx` is the player index")
            .def_static("item_inventory", DirectorItemInventory, nb::arg("idx") = 0,
                    nb::rv_policy::reference,
                    "Gets a player's item inventory, where `idx` is the player index");
}

} // namespace Kinoko::Bindings
