#include "Bindings.hh"

NB_MODULE(_kinoko, m) {
    m.doc() =
            "Python bindings for Kinoko\n"
            "\n"
            "Objects that refer to game memory, such as singletons and the objects their getters "
            "return, are only valid until `KHostSystem.reset()`, `KHostSystem.destroy_instance()` "
            "or a state is loaded. Using a stale object may read freed or replaced memory.";

    // One submodule per C++ namespace
    auto system = m.def_submodule("system",
            "Race setup, controllers, ghost files, timing, and course data\n"
            "\n"
            "Stores how the race was configured, what buttons the controller is pressing, how far "
            "through the race the player is, and the course's KMP data.\n"
            "\n"
            "Examples:\n"
            "- `RaceConfig`: the race scenario (course, players, characters and vehicles)\n"
            "- `KPadDirector`, `KPad`, `RaceInputState`: controllers and the buttons and stick for "
            "each frame\n"
            "- `GhostFile`: a parsed `.rkg` ghost, with its inputs and finish times\n"
            "- `RaceManager`: the race stage, lap and checkpoint progress, the timer and RNG\n"
            "- `CourseMap`: the KMP's checkpoints, objects, areas, cannons, and respawn points");

    auto kart = m.def_submodule("kart",
            "The player's kart and its physics state\n"
            "\n"
            "Contains information about the kart and its current state: its parameters, status "
            "flags, suspension and tires, collision with the course, and actions like drifting, "
            "boosting, tricks and wheelies.\n"
            "\n"
            "The kart object instance can be fetched from `KartObjectManager.object()`.\n"
            "\n"
            "Examples:\n"
            "- `KartParam`, `KartParam.Stats`, `BSP`: the character and vehicle's stats and "
            "hitboxes\n"
            "- `KartState`, `eStatus`: the kart's status flags for the frame\n"
            "- `KartMove`: speed, drifting, mini-turbos and wheelies\n"
            "- `KartDynamics`, `KartPhysics`: position, velocity and rotation\n"
            "- `KartCollide`, `CollisionData`: what the kart is touching and what kind of floor or "
            "wall it is\n"
            "- `KartJump`, `KartBoost`, `KartAction`: tricks, boosts, and collision reactions such "
            "as spinning out or flipping up in the air");

    auto item = m.def_submodule("item",
            "Items held by the player\n"
            "\n"
            "Tracks which item the player has and how many. Stores per-frame flags such as whether "
            "the item button is held.\n"
            "\n"
            "Examples:\n"
            "- `ItemDirector.kart_item()`, `ItemDirector.item_inventory()`: a player's item state\n"
            "- `ItemInventory`: the held `ItemId` and how many are left\n"
            "- `KartItem`: the item flags");

    auto field = m.def_submodule("field",
            "The course's collision, rails and objects\n"
            "\n"
            "Houses the course's KCL collision, the rails that moving objects follow, and every "
            "object on the course along with its collision shape.\n"
            "\n"
            "Examples:\n"
            "- `CourseColMgr.data()`, `KColData`: the course's KCL prisms and their `KColType` "
            "attributes, such as `Road`, `Wall` or `BoostPad`\n"
            "- `RailManager`, `Rail`, `RailInterpolator`: the paths that objects move along\n"
            "- `ObjectDirector.objects()`, `ObjectBase`: every course object with its `ObjectId` "
            "and position\n"
            "- `ObjectCollisionBox`, `ObjectCollisionCylinder`, `ObjectCollisionSphere`: object "
            "collision shapes");

    auto host = m.def_submodule("host",
            "Thread setup and saved states for `KHostSystem`\n"
            "\n"
            "Call `host.init()` once per thread in order to initialize floating-point behavior. "
            "Exposes `KHostSystem`, which is the main entrypoint and lives in the top-level "
            "`kinoko` module. A `Context` is a full snapshot that acts like a savestate, created "
            "from `KHostSystem.save_state()` and restored with `KHostSystem.load_state()`.");

    // Base classes must be registered before the classes derived from them, and a default argument
    // is converted when its function is bound, so its type must be registered first too
    Kinoko::Bindings::BindCommon(m);
    Kinoko::Bindings::BindField(field);
    Kinoko::Bindings::BindFieldObj(field);
    Kinoko::Bindings::BindSystem(system);
    Kinoko::Bindings::BindSystemMap(system);
    Kinoko::Bindings::BindKart(kart);
    Kinoko::Bindings::BindItem(item);
    Kinoko::Bindings::BindHost(m, host);
}
