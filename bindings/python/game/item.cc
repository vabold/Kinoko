// source/game/item -> kinoko.item

#include "Bindings.hh"

#include <game/item/ItemDirector.hh>
#include <game/item/KartItem.hh>

namespace Kinoko::Bindings {

void BindItem(nb::module_ &item) {
    auto DirectorKartItem = [](size_t idx) {
        CheckPlayerIdx(idx);
        const auto &itemDirector = Singleton<Item::ItemDirector>();
        return &itemDirector.kartItem(idx);
    };

    auto DirectorItemInventory = [](size_t idx) {
        CheckPlayerIdx(idx);
        return &Singleton<Item::ItemDirector>().itemInventory(idx);
    };

    // Kinoko only models the items time trials use
    nb::enum_<Item::ItemId>(item, "ItemId")
            .value("TripleMushroom", Item::ItemId::TripleMushroom)
            .value("NoItem", Item::ItemId::None);

    nb::class_<Item::ItemInventory>(item, "ItemInventory")
            .KINOKO_PROP(Item::ItemInventory, "current_count", currentCount)
            .KINOKO_PROP(Item::ItemInventory, "id", id);

    nb::class_<Item::KartItem> kartItem(item, "KartItem");

    nb::enum_<Item::KartItem::eFlags>(kartItem, "eFlags")
            .value("Lockout", Item::KartItem::eFlags::Lockout)
            .value("ItemButtonHold", Item::KartItem::eFlags::ItemButtonHold)
            .value("ItemButtonActivation", Item::KartItem::eFlags::ItemButtonActivation);

    kartItem.KINOKO_REF_PROP(Item::KartItem, "inventory", inventory)
            .KINOKO_FLAGS_PROP(Item::KartItem, "flags", flags, Item::KartItem::eFlags);

    nb::class_<Item::ItemDirector>(item, "ItemDirector")
            .def_static("kart_item", DirectorKartItem, nb::arg("idx") = 0, nb::rv_policy::reference,
                    "Gets a player's item state")
            .def_static("item_inventory", DirectorItemInventory, nb::arg("idx") = 0,
                    nb::rv_policy::reference, "Gets a player's item inventory");
}

} // namespace Kinoko::Bindings
