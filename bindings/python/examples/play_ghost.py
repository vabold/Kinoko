"""Example script which replays a ghost replay via the Python package and checks that the race times match the ghost.

Usage: python play_ghost.py <ghost.rkg> [--root <directory containing Race/>]

The kinoko package must be importable: put a CMake build directory configured with
KINOKO_BUILD_PYTHON=ON on PYTHONPATH (see bindings/python/README.md).
"""

import argparse
import os
import sys

import kinoko

MAX_FRAMES = 10 * 60 * 60 + 172 + 240  # 10 minutes, plus the intro and countdown
LAP_COUNT = 3


def play(system: kinoko.KHostSystem, ghost: kinoko.system.GhostFile) -> int:
    """Runs the race with the ghost's inputs and returns the number of frames calculated"""

    inputs = ghost.inputs
    next_input = 0
    frame = 0

    while frame < MAX_FRAMES and not system.race_finished():
        # Ghost input frame 0 belongs to the first frame of the countdown
        if system.countdown_started() and next_input < len(inputs):
            frame_input = inputs[next_input]
            system.set_inputs_raw_stick(
                frame_input.buttons,
                frame_input.stick_x_raw,
                frame_input.stick_y_raw,
                frame_input.trick,
            )
            next_input += 1
        else:
            system.set_inputs_raw_stick(0, 7, 7)

        system.calc()
        frame += 1

    return frame


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("ghost", help="Path to the .rkg file")
    parser.add_argument("--root", default=".", help="Directory containing the game's Race folder")
    args = parser.parse_args()

    with open(args.ghost, "rb") as f:
        ghost = kinoko.system.GhostFile(f.read())

    lap_times = [ghost.lap_timer(i) for i in range(LAP_COUNT)]
    laps = ", ".join(map(repr, lap_times))
    print(f"ghost: {ghost.race_timer} ({laps}), {len(ghost.inputs)} input frames")

    # Kinoko aborts the whole process if it can't load a file, so check before starting
    if not os.path.isfile(os.path.join(args.root, "Race", "Common.szs")):
        print(f"error: {args.root} does not contain Race/Common.szs", file=sys.stderr)
        return 2
    os.chdir(args.root)

    kinoko.host.init()
    system = kinoko.KHostSystem.create_instance()

    config = kinoko.KHostSystem.Config()
    config.course = ghost.course
    config.character = ghost.character
    config.vehicle = ghost.vehicle
    config.drift_is_auto = ghost.drift_is_auto
    system.configure(config)
    system.init()

    all_synced = True

    # Replays the ghost twice to demonstrate how to restart a race
    for attempt in ("first run", "after reset()"):
        if attempt != "first run":
            system.reset()

        frames = play(system, ghost)

        RaceManager = kinoko.system.RaceManager
        finished = system.race_finished()

        race_time = RaceManager.race_timer()
        splits = [RaceManager.lap_split(lap) for lap in range(1, LAP_COUNT + 1)]

        synced = finished and race_time == ghost.race_timer and splits == lap_times
        all_synced &= synced

        result = f"{race_time} ({', '.join(map(repr, splits))})" if finished else "did not finish"
        print(f"{attempt}: {'SYNC' if synced else 'DESYNC'} after {frames} frames, got {result}")

    kinoko.KHostSystem.destroy_instance()

    return 0 if all_synced else 1


if __name__ == "__main__":
    sys.exit(main())
