"""Example script which replays a ghost replay via the Python package and checks that the race times match the ghost.

Usage: python play_ghost.py <ghost.rkg> [--root <directory containing Race/>]

The race is played three times: from the start while saving a state at the start of lap 2, again
from that saved state, and again from the start after a reset.

The kinoko package must be importable: put a CMake build directory configured with
KINOKO_BUILD_PYTHON=ON on PYTHONPATH (see bindings/python/README.md).
"""

import argparse
import dataclasses
import os
import sys
from collections.abc import Callable

import kinoko

MAX_FRAMES = 10 * 60 * 60 + 172 + 240  # 10 minutes, plus the intro and countdown
LAP_COUNT = 3
SAVE_LAP = 2  # A state is saved when the player starts this lap


@dataclasses.dataclass
class Progress:
    """How far the script is through the ghost

    A saved state holds the game's memory, but not variables that live in Python, so these must be
    saved and restored alongside it.
    """

    frame: int = 0
    next_input: int = 0


def play_until(
    system: kinoko.KHostSystem,
    ghost: kinoko.system.GhostFile,
    progress: Progress,
    done: Callable[[], bool],
) -> None:
    """Plays the ghost's inputs until `done()` returns `True` or the frame limit is hit"""

    inputs = ghost.inputs

    while progress.frame < MAX_FRAMES and not done():
        # Ghost input frame 0 belongs to the first frame of the countdown
        if system.countdown_started() and progress.next_input < len(inputs):
            frame_input = inputs[progress.next_input]
            system.set_inputs_raw_stick(
                frame_input.buttons,
                frame_input.stick_x_raw,
                frame_input.stick_y_raw,
                frame_input.trick,
            )
            progress.next_input += 1
        else:
            system.set_inputs_raw_stick(0, 7, 7)

        system.calc()
        progress.frame += 1


def check_finish(
    system: kinoko.KHostSystem, ghost: kinoko.system.GhostFile, progress: Progress, attempt: str
) -> bool:
    """Prints whether the race finished with the ghost's times and returns whether it did"""

    lap_times = ghost.lap_timers[:LAP_COUNT]

    player = kinoko.system.RaceManager.player()
    finished = system.race_finished()

    race_time = player.race_timer
    splits = [player.lap_split(lap) for lap in range(1, LAP_COUNT + 1)]

    synced = finished and race_time == ghost.race_timer and splits == lap_times

    result = f"{race_time} ({', '.join(map(repr, splits))})" if finished else "did not finish"
    status = "SYNC" if synced else "DESYNC"
    print(f"{attempt}: {status} after {progress.frame} frames, got {result}")

    return synced


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("ghost", help="Path to the .rkg file")
    parser.add_argument("--root", default=".", help="Directory containing the game's Race folder")
    args = parser.parse_args()

    with open(args.ghost, "rb") as f:
        ghost = kinoko.system.GhostFile(f.read())

    laps = ", ".join(map(repr, ghost.lap_timers[:LAP_COUNT]))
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

    def race_finished() -> bool:
        return system.race_finished()

    def lap_reached() -> bool:
        return kinoko.system.RaceManager.player().current_lap >= SAVE_LAP

    # Play from the start of the race, saving a state partway through
    progress = Progress()
    play_until(system, ghost, progress, lap_reached)

    state = system.save_state()
    saved_progress = dataclasses.replace(progress)
    print(f"Saved state on frame {progress.frame}, at the start of lap {SAVE_LAP}")

    play_until(system, ghost, progress, race_finished)
    all_synced = check_finish(system, ghost, progress, "first run")

    # Load the savestate and play the rest of the race again
    system.load_state(state)
    progress = dataclasses.replace(saved_progress)
    play_until(system, ghost, progress, race_finished)
    all_synced &= check_finish(system, ghost, progress, "after load_state()")

    # Start a new race from the beginning
    system.reset()
    progress = Progress()
    play_until(system, ghost, progress, race_finished)
    all_synced &= check_finish(system, ghost, progress, "after reset()")

    kinoko.KHostSystem.destroy_instance()

    return 0 if all_synced else 1


if __name__ == "__main__":
    sys.exit(main())
