# Development Progress — Echoes of Tomorrow

Last updated: 2026-10-23

---

## Current status

**Completed through Phase 2.** The GDExtension foundation is built, the C++ player moves
through Room 01, and the interaction system is wired up with a Terminal object.

Active branch: `feature/phase3-timeline-controller`  
Next goal: Phase 3 — Timeline Controller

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
| `extension/src/terminal.cpp` | Stub terminal (prints on interact) |
| `extension/src/register_types.cpp` | Registers Player, Interactable, Terminal with GDExtension |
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

## Phase 4 — First Complete Temporal Puzzle (NEXT)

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
