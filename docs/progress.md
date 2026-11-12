# Development Progress — Echoes of Tomorrow

Last updated: 2026-11-13

---

## Current status

**Completed through Phase 4; Phase 5 in progress.** Room 01's lockdown puzzle unseals a door
to Room 02 (Operations Hub); progress persists across room transitions.

Active branch: `feature/phase5-room-progression`  
Next goal: playtest Phase 5 by hand, then Phase 6 — Room 03 (Power and Maintenance)

---

## Completed phases

### Phase 0 — GDExtension foundation ✅
Commit: `d753c76`

- `godot-cpp` (master branch) checked in at `extension/godot-cpp/`
- `extension/SConstruct` builds the shared library
- `echoes.gdextension` loads it into Godot 4.7.2
- Build documented in `CPP_SETUP.md`

### Phase 1 — C++ player movement ✅
Commit: `d753c76`

- `extension/src/player.h / player.cpp` — `Player : CharacterBody2D`
- WASD movement via abstract input actions (`move_left/right/up/down`)
- `interact` action bound to E key
- `scenes/player/player.tscn` — Camera2D child, InteractionZone Area2D child
- `scenes/rooms/room_01.tscn` — four StaticBody2D walls + floor tile + Terminal

### Phase 2 — Interaction system ✅
Commit: `d753c76`

- `extension/src/interactable.h / interactable.cpp` — abstract `Interactable : Area2D`
  - Virtual `interact()` and `get_prompt_text()`
- `extension/src/terminal.h / terminal.cpp` — `Terminal : Interactable`
  - Prints to console on interact; placeholder for future log display
- Player's `InteractionZone` Area2D fires `area_entered/area_exited` signals
- Proximity prompt Label shown/hidden automatically
- `scenes/rooms/terminal.tscn` — Terminal scene, CollisionShape2D child

---

## Key files

| Path | Role |
|---|---|
| `extension/src/player.cpp` | Player movement + interaction detection |
| `extension/src/interactable.h` | Base class for all interactable objects |
| `extension/src/terminal.cpp` | Terminal showing per-timeline log text set in the room scene |
| `extension/src/log_display.cpp` | On-screen log / feedback reader (singleton) |
| `extension/src/register_types.cpp` | Registers all C++ classes and input actions with GDExtension |
| `extension/SConstruct` | Build script — run `scons` from `extension/` |
| `echoes.gdextension` | Tells Godot where to find the compiled library |
| `scenes/rooms/room_01.tscn` | Only room so far: walls, floor, one Terminal |
| `scenes/player/player.tscn` | Player scene with Camera2D and InteractionZone |
| `scenes/main/main.tscn` | Entry point, loads room_01 and player |
| `CPP_SETUP.md` | Build instructions, toolchain requirements |

---

## Architecture decisions

- **Interactable is Area2D, not Node2D.** The collision shape is on the object itself;
  the player's `InteractionZone` detects it with a separate Area2D. No raycast needed.
- **Input uses abstract actions, not key codes.** `InputMap` actions decouple gameplay
  from physical keys, required for Android support later.
- **No GDScript gameplay.** All gameplay logic is C++; `.tscn` files are layout/config only.
- **godot-cpp master pinned to Godot 4.7.2 API.** Do not change the `godot-cpp` branch
  without regenerating bindings against the installed Godot version.

---

## Phase 3 — Timeline Controller ✅
Commits: `37b8e0b`, `20b3145`

- `extension/src/timeline.h` — `Timeline` enum (PAST=0, PRESENT=1, FUTURE=2)
- `extension/src/timeline_controller.h/cpp` — `TimelineController : CanvasLayer`
  - Registers as Engine singleton in `_enter_tree()` (before room nodes are ready)
  - Unregisters cleanly in `_exit_tree()`
  - Handles `cycle_timeline` input (T key) in `_process()`
  - Emits `timeline_changed(int)` signal on every state change
  - Updates `TimelineLabel` child Label with current state name
  - Static `get_singleton()` for cross-class access
- `extension/src/temporal_object.h/cpp` — `TemporalObject : Node2D` abstract base
  - Auto-connects to `timeline_changed` in `_ready()`
  - Virtual `_on_timeline_changed(int)` for subclasses
- Terminal updated: different prompt text and log output per timeline state
- Player updated: refreshes prompt label immediately when timeline changes while near an interactable
- `cycle_timeline` input action added (T key)
- `main.tscn`: TimelineController as first child (CanvasLayer) + TimelineLabel

---

## Phase 4 — First Complete Temporal Puzzle ✅
Commits: `2a4a740`, `c60312d`

- `AccessPanel : Interactable` — solvable only in PAST, hints in PRESENT/FUTURE, color per state.

---

## Phase 5 — Room Progression (IN PROGRESS)
Branch: `feature/phase5-room-progression`

Done (step 1 — door + room transition):
- `GameState : Node` — Engine singleton holding progression flags (`set_flag`, `has_flag`,
  `clear_flags`, signal `flag_set`). Lives in main.tscn so flags survive room unloads.
- `RoomManager : Node2D` — Engine singleton; its single child is the current room.
  `change_room(scene_path, spawn_name)` is deferred, frees the old room, instances the new one,
  moves the Player to the named Marker2D.
- `Door : Interactable` — properties `required_flag`, `target_room`, `spawn_point`,
  `destination_name`. Sealed (red) until GameState has `required_flag`, then cyan.
- `AccessPanel` now has `puzzle_id` (default `room01_lockdown`), sets it in GameState on solve,
  restores `is_solved` from GameState on `_ready()`.
- `Player::clear_interaction()` — called by RoomManager before freeing a room.
- `scenes/rooms/door.tscn`, `scenes/rooms/room_02.tscn` (Operations Hub greybox).
- Fixed: C++ prompt strings containing "—" must use `String::utf8()` (const char* is Latin-1).

Done (step 2 — narrative log display):
- `LogDisplay : CanvasLayer` — Engine singleton in main.tscn (`scenes/ui/log_display.tscn`).
  `show_log(title, body)`, `close_log()`, `is_open()`, signals `log_opened` / `log_closed`.
  Static `LogDisplay::present(title, body)` falls back to the console if no display exists.
  Closes itself on `timeline_changed` (the text on screen belongs to the old state).
- `Terminal` is now data-driven: `past_/present_/future_` `log_title` + `log_body` properties
  set per instance in the room `.tscn` (indexed properties, one setter/getter pair each).
  Room 01's terminal text moved out of C++ into `room_01.tscn`.
- `Player`: while a log is open, `interact` closes it and movement is paused; the prompt is
  hidden while reading. Prompt handling centralised in `_refresh_prompt()`, which also runs
  after every interaction (fixes the panel prompt staying "Disable Lockdown" after solving).
- `AccessPanel` and `Door` feedback now appears on screen instead of only in the console.
- Verified 2026-11-13 with a scripted run of main.tscn (open/close, movement lock, all three
  timeline texts, sealed door, panel solve, transition to Room 02): 20/20 checks passed.

Done (step 3 — Room 02 puzzle and first mystery clues):
- `SequencePuzzle : Node` — rule-only node: steps must be submitted in the order listed in
  `sequence`. Wrong step resets progress. Sets `puzzle_id` in GameState when solved and
  restores from it in `_enter_tree()` (so siblings can query it in their `_ready()`).
- `RelaySwitch : Interactable` — one step of a SequencePuzzle (`step_id`, `display_name`,
  `puzzle_path`). Usable only in PRESENT; "Locked" in PAST, "No Power" in FUTURE. Holds no
  puzzle state. Scene: `scenes/rooms/relay_switch.tscn` (name label under the relay).
- Room 02 "Bulkhead release" puzzle (`room02_bulkhead`): order is ARCHIVE, COMMS, BEACON.
  Clues: Duty Console PAST ("ARCHIVE first"), PRESENT ("BEACON last"), FUTURE (confirms ends).
- Room 02 Operations Log terminal carries the first mystery clues (PAST: crew caught a
  distress call dated 30 years + 3 days ahead; PRESENT: record ends Day 43, 0 of 34 crew;
  FUTURE: the call is sent from this console under Rin's credential). **Story text is a
  first draft written by Claude — edit freely in `room_02.tscn`.**
- `Terminal`: optional per-timeline `*_prompt` property. `Door`: `locked_message` property;
  an unlocked door with no `target_room` shows a message instead of erroring (the door to
  Room 03 is in place but Room 03 does not exist yet).
- Fixed: prompt showed the previous timeline's text after a room change (Player received
  `timeline_changed` before objects in the newly loaded room). Player now refreshes deferred.
- Verified 2026-11-13 with scripted runs of main.tscn: Room 02 flow 30/30, earlier log
  display flow 20/20.

Remaining for Phase 5: manual playtest of both rooms; decide whether the story draft stands.
Known greybox gaps: the two Room 02 terminals look identical until approached; no touch
control for closing logs.

---

## Phase 4 plan (historical)

**Goal:** Implement the central PAST / PRESENT / FUTURE mechanic.

### What to build
1. `TimelineController` singleton (C++) — holds the authoritative `Timeline` enum value,
   exposes `get_timeline()`, `set_timeline()`, emits `timeline_changed(Timeline)` signal.
2. `Timeline` enum — `PAST = 0, PRESENT = 1, FUTURE = 2` — defined once, used everywhere.
3. `TemporalObject` interface or mixin — objects that care about timeline changes connect
   to the signal and update their visible/active state.
4. Input action `cycle_timeline` → T key (desktop); UI button for Android later.
5. HUD label showing current timeline state.
6. Wire up at least one object in Room 01 that visually changes between states (e.g.
   the Terminal shows different text, or a wall segment appears/disappears).

### Acceptance criteria
- Timeline cycles PRESENT → PAST → FUTURE → PRESENT deterministically.
- One authoritative value; no room duplicates it.
- Switching timeline does not reset puzzle progress.
- Timeline label updates immediately on switch.
- Build still compiles and Godot loads the extension cleanly.

---

## Deferred / not started

- Phase 4: First complete temporal puzzle
- Phase 5: Room 2, narrative logs, room transitions
- Phase 6–9: Remaining rooms, save/load, polish, Android export

---

## How to build

```
cd EchoesOfTomorrow/extension
scons
```

Requires: MSVC (Visual Studio 2022), Python 3, SCons, Godot 4.7.2.  
See `CPP_SETUP.md` for the full setup walkthrough.
