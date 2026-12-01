# Development Progress — A Call from Tomorrow

Last updated: 2026-11-29

---

## Current status

**Phases 0–8 built; Phase 9 (export) is prepared but blocked.** All five rooms are
playable from the title page to the ending, with a fixed camera, a HUD bar, labelled
objects and sound. Verified by scripted playthroughs; a first hand playtest reached Room 02.

Active branch: `feature/phase5-room-progression`  
Next goal: full hand playtest and review; then install export templates and export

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
  from physical keys. Actions are registered from C++ (`register_types.cpp`) using `Key`
  enum constants, and mirrored in `project.godot`.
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
  FUTURE: the call is sent from this console by the investigator). **Story text is a
  first draft written by Claude — edit freely in `room_02.tscn`.**
- `Terminal`: optional per-timeline `*_prompt` property. `Door`: `locked_message` property;
  an unlocked door with no `target_room` shows a message instead of erroring (the door to
  Room 03 is in place but Room 03 does not exist yet).
- Fixed: prompt showed the previous timeline's text after a room change (Player received
  `timeline_changed` before objects in the newly loaded room). Player now refreshes deferred.
- Verified 2026-11-13 with scripted runs of main.tscn: Room 02 flow 30/30, earlier log
  display flow 20/20.

Remaining for Phase 5: manual playtest of both rooms; decide whether the story draft stands.
Known greybox gap: the two Room 02 terminals look identical until approached.

---

## Phase 6 — Complete gameplay (IN PROGRESS)
Branch: `feature/phase5-room-progression` (not yet split off)

Done (Room 03 — Power and Maintenance, puzzle 3 of 5):
- `GameState` now also stores named values: `set_value`, `get_value(key, fallback)`,
  `has_value`, signal `value_changed`. `clear_flags()` clears both.
- `TemporalVisual : TemporalObject` — shows/hides itself per timeline
  (`visible_in_past/present/future`). Visual only. Used for intact vs ruptured conduits.
- `PowerJunction : Interactable` — route selector, movable only in PAST; the route is kept
  in GameState (`state_key`), so the PAST choice persists into PRESENT/FUTURE. Refuses to
  move once `lock_flag` is set.
- `Generator : Interactable` — starts only in PRESENT and only if the GameState value at
  `state_key` equals `required_value`; otherwise shows the matching `fail_messages` entry.
- `scenes/rooms/inspectable.tscn` — a Terminal with a small radius and no art, for
  examinable props (the conduits).
- Room 03 "Restore power" puzzle (`room03_power`, route value `room03_route`): answer is
  CONDUIT B. A is visibly ruptured in PRESENT; C looks intact in PRESENT but carries a
  "seam flagged" tag in PAST and is burst in FUTURE. Each wrong route fails differently.
- Maintenance Log continues the mystery (director shut the generator down "so that it
  the call can never be sent"; FUTURE log records the investigator restarting it). **Draft text, edit freely.**
- Room 02's bulkhead now leads to Room 03; Room 03's lab door is in place, Room 04 is not.
- Verified 2026-11-13 with a scripted playthrough of rooms 01 → 02 → 03: 35/35 checks.

Done (shift as the game's verb):
- Input action `cycle_timeline` renamed to `shift`, bound to the Shift key and Space.
  (Two keys on purpose: five quick Shift presses open Sticky Keys on Windows.)
- `TimelineController::shift()` replaces `cycle_timeline()`. Player shifts are limited by
  `shift_cooldown` (0.25 s); `set_timeline()` itself is not, and now rejects invalid values.
- `ShiftTint : CanvasModulate` in main.tscn tints the world per time (amber Past, neutral
  Present, violet Future) with a short fade. HUD label takes the matching colour, and a
  hint line under it shows the keys.
- `Player` nudges its camera sideways on every shift and lets it settle back.
- Prompts and feedback say "shift" for changing time, and for nothing else.
- Fixed: arrow keys were bound with Godot 3 key codes and never worked. Now `KEY_LEFT` etc.
- Verified 2026-11-13 with scripted runs of main.tscn: shift behaviour 20/20 (including a
  real Shift key event, the cooldown, tint and camera), Room 02 29/29, Room 03 35/35.

Done (Room 04 — Research Laboratory, puzzle 4 of 5, rule: shift to carry):
- `carry.h/.cpp` — the carry rule as free functions over GameState (`hold`, `release`,
  `held_item`, `item_state`). The player holds at most one item; item state is `home`,
  `held` or `used`. Nothing about carrying lives in a room object, so a held item survives
  shifts and room changes.
- `Pickup : Interactable` — a spot where an item exists in some times only
  (`past_/present_/future_available`), with a description for the other times. Can require
  a flag first (`required_flag`). The item can be put back, at its spot, in its own time.
- `ItemSocket : Interactable` — takes one specific item in the times marked active, uses
  it up and sets `fill_flag`.
- `Activator : Interactable` — switches on when all `required_flags` are set; until then
  lists what is missing. Sets `puzzle_id`.
- `CarrySlot : Control` — the inventory: a framed slot on the HUD, left of the room, always
  visible. Shows the carried item's picture and name, or "NOTHING".
- Room 04 "Rebuild the array" puzzle (`room04_array`): keycard (Past desk) → card reader
  (Future) → power cell (Future locker) → cell bay (Present); lens (Past case) → lens mount
  (Present); then activate the array in the Present. Three carries across all three times.
- The array's replay is the story's reveal: the call exists in all three times at once, so
  only someone who has stood in all three could have sent it. **Draft text, edit freely.**
- Room 03's lab door now leads to Room 04; Room 04's Core Chamber door is in place, Room 05
  is not.
- Verified 2026-11-13 with a scripted playthrough of rooms 01 → 04: 46/46 checks. Earlier
  scripts still pass (shift 20/20, Room 02 29/29, Room 03 33/33).

Done (Room 05 — Core Chamber, puzzle 5 of 5, rule: shift under a limit; both endings):
- `TimelineController` shift budget: `set_shift_budget(n, zero_hint)` (negative = no
  limit), HUD line "Shifts left: N", signal `shift_refused` when the player shifts at 0.
  Also counts `total_shifts` for the ending card.
- `ShiftLimit : Node` — placed in a room to impose a budget. Entering always starts the
  room fresh in the Present. Shifting at 0 clears the room's flags and items
  (`reset_flags`, `reset_items`), reloads the room and restores the budget. Once
  `final_flag` is set nothing resets, and the next shift attempt shows the ending.
- `GameState::clear_flag`, `erase_value`; `carry::reset_item`; `RoomManager::reload_room`.
- `ItemSocket` can require a flag before it accepts anything (`required_flag`,
  `unpowered_message`).
- `StoryCard : CanvasLayer` — full-screen text card (singleton, `scenes/ui/story_card.tscn`).
  Blocks movement and shifting; `interact` dismisses it; an ending card restarts the game
  by reloading the scene. Shows the opening card at start (`intro_title`, `intro_body`).
- `EndingTrigger : Interactable` — shows an ending card once its flag is set.
- Room 05 "Light the beacon" puzzle (`room05_core`), budget 6, which is exactly the
  minimum. Solution: Future, take fuse → Past, close breaker → Present, take badge →
  Future, badge into cradle reader, take key → Past → Present, key into beacon, activate.
  The trap: taking the badge first fills your hands, so you cannot take the fuse.
- Endings: with the transmitter on, shifting gives "The Call Is Sent"; pulling the main
  switch gives "The Station Stays Silent". Both show the number of shifts taken.
- Opening card: controls, then the premise and the three times, shown before Room 01.
- Verified 2026-11-13 with a scripted run that plays the whole game twice, once to each
  ending, including the trap, a reset and leaving mid-puzzle: 58/58 checks. Earlier scripts
  still pass (shift 20/20, Room 02 29/29, Room 03 33/33, Room 04 45/45).

Done (wording and HUD):
- Text rule: every line either moves the story or is a clue; nothing else is kept. The
  people who ran the station are "the crew", the player is "the investigator", and
  "shift" only ever means changing time. Notes are called "Crew Note". The second
  ending is reached at the Main Switch. Verified 2026-11-14: 203/203 checks.
- HUD time label now includes the date: `PAST · 2089`, `PRESENT · 2119`,
  `FUTURE · 2119, three days on` (`past_date/present_date/future_date` on
  TimelineController, set in main.tscn).
- `RoomLabel : Label` shows the current room name top-right. The name is metadata
  `display_name` on each room scene's root; `RoomManager` emits `room_changed(name)` and
  exposes `get_room_name()`.
- Verified 2026-11-13: full playthrough to both endings 63/63, shift 20/20, Room 02 29/29,
  Room 03 33/33.

Done (plain names, after the first hand playtest found the object names unclear):
- All player-facing names and messages reworded in everyday words. Only text changed:
  class names, node names, item ids, flags and puzzle ids are as before, so the entries
  above still use the old words for the code.

  | Room | Was | Now |
  |---|---|---|
  | 02 | COMMS / ARCHIVE / BEACON relay | COMMS / ARCHIVE / ALARM switch |
  | 02 | Bulkhead | Door (to Power and Maintenance) |
  | 02 | Duty Console | Door Instructions |
  | 02 | Beacon Console (Future) | Transmitter |
  | 03 | Conduit A / B / C | Cable A / B / C |
  | 03 | Power Junction, Route Selector | Cable Selector |
  | 04 | Array | Receiver |
  | 04 | Lens, Lens Case, Lens Mount | Crystal, Crystal Case, Crystal Slot |
  | 04 | Power Cell, Cell Locker, Cell Bay | Battery, Battery Locker, Battery Slot |
  | 05 | Beacon | Transmitter |
  | 05 | Breaker | Fuse Box |
  | 05 | Wall Bracket | Wall Hook |
  | 05 | Sign-on Desk | Badge Desk |
  | 05 | Cradle Reader, Key Cradle | Badge Scanner, Key Box |

- Verified 2026-11-13: full playthrough 63/63, shift 20/20, Room 02 29/29, Room 03 33/33,
  Room 04 45/45.

Playtest notes still open:
- Room 02 does not make its goal obvious on entry, and its two terminals look identical.

---

## Phase 7 — Title, opening and ending screens ✅

- `StoryCard` shows several pages: `intro_body` is split on lines containing only `---`.
  Page 1 is the title with the controls; page 2 is the premise. `interact` turns the page.
- Ending cards and restart were built with Room 05 (see Phase 6).

## Phase 8 — UI, visuals and audio ✅ (simple vector look, no image files)

Playtest fixes:
- Every room states its goal on the HUD (`GoalLabel`, reading `goal`, `goal_flag` and
  `goal_done` metadata from the room scene) and changes the line once it is met.
- Terminals have a name under them (`display_name`), so Room 02's "Station Log" and
  "Door Instructions" can be told apart. Doors are labelled with their destination and
  LOCKED / OPEN. Switches read "COMMS: OFF / ON / IN USE / NO POWER".
- The object the player can currently use is outlined (`Interactable::set_highlighted`
  toggles a child named `Highlight`; every interactable scene has one).

Screen:
- Camera is fixed on the room (the player's Camera2D is `top_level`), so the whole room is
  always visible. All rooms are the same size and centred on the origin.
- HUD is a bar across the top: time and date and key hints on the left, carried item and
  shifts left in the middle, room name and goal on the right.
- Every shift flashes the screen in the colour of the time entered (`ShiftFlash`), on top
  of the world tint and camera nudge.
- `FloorGrid : Node2D` draws faint floor tiles in each room. Darker backdrop colour.
- Interaction prompt is centred over the player with an outline. Player has an outline.

Audio:
- `SoundBoard : Node` in main.tscn plays every sound by listening to existing signals
  (shift, refused shift, log opened, flag set, item picked up or put down, room changed).
  No gameplay class refers to audio. A low hum loops throughout. Music is kept for the
  end: it fades in when `music_flag` (`call_sent`) is set. Their volumes, the
  effects and the voice signal are set separately on the SoundBoard node.
- A sound can be an `.ogg`, `.mp3` or `.wav`, used in that order if there are several. To
  replace one, add a file with the same name, such as `music.ogg`.
- `page_turned` (StoryCard and LogDisplay) plays a soft tap, lower for Back. `crate_pushed`
  (CrateRoom) plays a rubbing sound, only when a crate really moves.
- **Recordings.** The originals are never changed. The recordings (`.m4a`) are in
  `assets/audio/recorded_audio/`, and `tools/prepare_recordings.py` makes the versions the
  game plays, in `ready/` inside it: trimmed, faded, and set to about the same loudness as
  the original. Peaks limit this, so `deny`, `pickup` and `solve` are quieter. Several takes
  (`step_1` to `step_4`) are played in a random order.
- `assets/audio/sound_choices.cfg` says which version of each sound the game uses. A sound it
  does not list uses the original. It is also exported with the game.
- To choose, press F2 for the test menu, then S (`SoundTest : VBoxContainer`). It plays both
  versions, at the game's volume, and saves each choice at once.
- New sounds, with only a recording: `step` (PlayerFigure `stepped`, as each foot lands),
  `switch` and `insert` (Player `work_started`), and `unlock` (Door `unlocked`). `keypad`
  (also `work_started`) has both: the original is typing, made by `make_music.py`.
  `crate_pushed` now says what the crate is made of, so steel and wood sound different.
- Once the choices are final, delete the versions that are not used, so they are not exported.
- **Notes and computer logs.** A `Terminal` is read on what it is drawn as (`story_text::Look`):
  a note on a `NotePaper`, and a terminal (the Station Log and Maintenance Log) on a
  `ComputerScreen`, both in the middle of the screen. Anything else, like the cables, uses
  the text box. `note_moved` plays `page`, higher when a note is picked up than
  when it is put down, and `open` is not played. All other text plays `tap`, the original tap.
- **Handwriting.** `tools/make_handwriting.py` turns the photos in `assets/handwriting/` into
  fonts (`assets/fonts/hale.ttf`, `ito.ttf` and `rin.ttf`). It levels the letters, leaves out
  crossings-out, and adds one stroke to Ito's 8, which looked like a 3. The photos are not
  imported or exported, because that folder has a `.gdignore`. A `Terminal` has `past_writers`,
  `present_writers` and `future_writers`: the writer of each line, separated by commas, such
  as `print,rin`. The last is used for the rest. A missing font falls back to print.
- No other node may be called "Player": rooms find the player by that name.
- `tools/make_music.py` (needs numpy) makes `music`, `shift`, `radio`, `door`, `page`, `push` and `keypad`.
  Give it names to make only those, so that it does not replace the others.
- The other sounds are `.wav` files in `assets/audio/`, synthesised by `tools/make_sounds.py` (sine waves and
  noise; no third-party assets). They load as imported resources, or straight from the
  `.wav` if the editor has not imported them yet. A missing file is skipped silently.

Pictures (all drawn in code, no image files):
- `art.h/.cpp` — `art::draw(canvas, kind, accent, on)` draws every object and item by name
  (terminal, note, logbook, panel, door, switch, selector, generator, receiver, transmitter,
  desk, case, locker, hook, box, reader, socket, fusebox, keyslot; keycard, crystal, battery,
  fuse, badge, key). `Art : Node2D` is the node that shows one picture; objects set its
  `color` and `on` to show state (a door draws open or shut, a lamp turns green).
- `Interactable.art` — per-instance picture name, so two Pickups can be a desk and a locker.
  Items are drawn from their item id on the spot, in the slot, in the inventory and in the
  player's hand.
- `PlayerFigure : Node2D` — the player as a person: faces the way they walk, arms and legs
  swing, carried item held out to one side. Reads the body's velocity only.
- Reveals are animated. `WorkBar : Node2D` is a caption and a filling bar over an object
  (`Interactable::_begin_work` starts it, `_finish_work` runs when it is full). While one
  is up the player cannot move, use things or shift. Used for: entering the code at the access
  panel (keys light up), throwing a switch, starting the generator (success or failure is only
  shown after it has turned over), inserting an item, powering up the receiver and transmitter.
  `Art.level` (0 to 1) drives the moving part of a picture; a door slides open when its flag
  is set in front of the player.
- Verified 2026-11-14: same playthroughs, 203/203 checks, and pictures checked by eye in
  every room and time.

Room look and character (verified 2026-11-14, 203/203 checks, pictures checked by eye):
- `pen.h` holds the shared palette and drawing helpers used by every drawing file.
- `person.cpp` draws the player: silver hair with a cyan streak, goggles on the forehead, a
  red scarf that trails and waves, a dark coat. Front, back and side views; walks, breathes
  and blinks when idle, and raises an arm while a working bar is up.
- `Backdrop : Node2D` (one per room, `seed` differs per room) draws worn tiles, wall panels,
  shadows and ceiling lamps, and what each time adds: Past is lit and clean; Present is dark,
  cracked and littered; Future has the same cracks glowing, drifting shards and ripples.
- `Decor : Node2D` is furniture that is only looked at (plant, crates, machines, shelf,
  barrel, chair, lamp, desk). It changes with the time, has no label and no collision, and
  sits under each room's `Decor` node. No puzzle depends on any of it.
- The Present now has a cold tint, so the three times are amber, cold blue and violet.

Storage Bay (`scenes/rooms/room_storage.tscn`, between the laboratory and the core):
- `CrateRoom : Node2D` lays a room out on a 12 x 7 grid from `layout` strings and owns the
  rules. `Crate : Interactable` is pushed one square with E, straight away from the player.
  A push at one time also moves the crate in every later time, never an earlier one, and
  is refused if the square is taken in a later time. Positions live in GameState
  (`storage_X`, `storage_Y`), so they survive leaving the room. `CrateReset` is the lever.
- `TimelineController::set_shift_guard`: a room can refuse a shift. The Storage Bay refuses
  one when the player stands where something solid is in the time being entered.
- Layout: a wall splits the room, with one corridor. The first plate is in the corridor,
  and that square has fallen in by the Future. A gate closes the corridor in the Past.
  The steel crate moves only in the Past; the wooden crate (east side) only in the Present.
- Solution: Past, push the steel crate east along the top, down, and east onto the first
  plate. In the Present it now blocks the corridor; in the Future it has dropped into the
  gap and is a bridge. Cross it in the Future, shift round to the Present on the east
  side, push the wooden crate east then south onto the second plate.
- `tools/crate_solver.py` checks a layout with the game's rules (this one: 17 moves, 6
  shifts, and no solution that avoids the bridge was shorter).
- Fixed in `Player`: when the object in reach moved away, anything else still in reach
  (a door beside a crate) lost its prompt until the player stepped out and back.
- Verified 2026-11-14: Storage Bay 37/37; full game to both endings 73/73 through the new
  room; shift 20/20, Room 02 32/32, Room 03 33/33, Room 04 45/45.

Two rules applied to every room (game-design 4.4, rules 14 and 15):
- `Door` is the one exception: it opens in whichever time it was unlocked in, and once
  open it is open in all three times.
- Effects only run forward. `RelaySwitch` in the Past is unchanged by a Present solve.
  `Pickup` works out the item's own time: earlier times keep their original text, later
  times show the spot empty ("You took the X from here, and you are carrying it" while
  held). A locker unlocked in one time is not drawn open in the others.
- Verified 2026-11-14: new rules check 15/15; Research Laboratory 46/46 (the emptied case
  added); the other scripts unchanged and passing, full game to both
  endings included.

Softer, more solid artwork (still drawn in code, no image files):
- `pen.h`: a `box` now has rounded corners, is lit from above (lighter at the top, darker
  at the bottom, a highlight on the top edge) and has a soft outline tinted with its own
  colour. `ball` is shaded with a highlight. New `shade` (rounded, top-to-bottom colour),
  `shadow` (soft floor shadow) and `block` (a solid seen from slightly above: a lit top
  face over a darker front face). Every picture uses these, so all of them changed at once.
- Redrawn with a top face and a floor shadow: desk, crystal case, battery locker, key box,
  both crates, the cargo stacks and wall blocks in the Storage Bay, and the decorative
  crates, drums and desks.
- Verified 2026-11-14: all seven scripts pass on this build; pictures checked by eye.

Still plain: the three cables in Room 03 are bars.

- Verified 2026-11-13: full playthrough to both endings 73/73 (also with un-imported
  audio), shift 20/20, Room 02 32/32, Room 03 33/33, Room 04 45/45.

Story of Rin and his mother, with one ending (2026-11-29). See game-design 3.1 to 3.4.
It replaces both earlier endings, and the main switch is gone.
- `story_text.h`: the text format shared by the story card and the log display. A line
  with only "---" starts a new page, and "# Name" at the top of a page is its title.
- `StoryMoment : Node`: story shown automatically, once, when the room loads, a flag is set
  or a time is entered. It waits for any message already on screen.
- `LogDisplay::show_story` / `advance`: text with pages. Shifting is held until it is read.
- `StoryCard::show_pages`: words written [[like this]] start hidden and appear one by one.
- `Activator` has a `followup_*` action ("Send the Call"), used once it is on.
- `TimelineController::set_next_shift`: sends the next shift to one particular time, once.
- `Reunion : Interactable`: the last shift, Mom, the conversation and the photo. Progress is
  in the flags `call_sent`, `said_goodbye` and `photo_taken`.
- `EndingTrigger` is now the Way Out door. `Door` has a `block_flag`, used to stop the player
  leaving the Core Chamber once the call is sent. `goal_steps` gives a room several goals.
- `art::draw_young_rin`: Rin at six, for the photo at the end. In Hale's saved message, the
  call she repeats is now a page of its own, with the UNKNOWN portrait.
- `art::draw_mother`, the "photo" picture and `radio.wav`, which plays on "RADIO" pages.
- `ShiftLimit` no longer holds an ending. Going back into the finished Core Chamber now
  returns the player to the Present. Before the last step, they could have been stranded
  in another time with no shifts left.
- Room 03: the Past log says "Only one of the three cables is correct". The hint is only
  in that log, by choice.
- Verified: story script 98/98 (opening to the restart after the ending), Core Chamber reset
  and six-shift solution 8/8, and pictures checked by eye. The older full playthrough
  scripts were not run. They expect the old endings, and need updating.

Years, Back and the test menu (2026-11-29):
- Years shown to the player are written "Year 2089" and "Year 2119".
- Q (input action "back") goes back a page in `LogDisplay` and `StoryCard`. Both now keep
  their pages. A page seen before makes no sound again and keeps its gold words.
- `TestMenu : CanvasLayer` (`scenes/ui/test_menu.tscn`), for testing only. F2 opens it and
  pauses the game. P passes the current level: its solved-puzzle story is shown, then the
  game moves on. 1 to 6 clear all progress, solve the earlier levels and start that level.
  Its `levels()` table lists what each level saves: update it when a puzzle's flags change.
- The password is the first line of `test_password.txt`, which is ignored by Git and left
  out of exports. With no such file, or in a release build, F2 does nothing.
- Verified: new script 66/66 (Back, wrong and right password, pause, passing all six levels,
  jumping to each level, leaving in the middle of the talk with Mom). Story 98/98 and Core
  Chamber 8/8 still pass. F2 checked with no password file. Not tested in a release build.

Title, story and ending design (2026-11-29). See game-design 3.3.
- `story_text.h` now parses each page into a `Page`. As well as "# Title", a page can begin
  with `@scene name`, `@wave 0.6` and `@face name`. The file lists what they do.
- `StoryScene : Control`: the animated pictures. The scene names are listed in its header.
  All of each picture fits in any window shape, and the background fills the extra space.
- `VoiceWave : Control` and `art::draw_wave`: the sound wave, used on both the story card and
  the log display. `story_text::gaps` works out where it breaks from the text itself.
- `Portrait : Control`: rin, mom, hale (Mom, under her crew name) and unknown.
- `StoryCard`: new layout, typed text, waits for the white flash to fade, and scales with the
  window. On the title, the shift key only changes the picture. It does not shift the game
  or count as a shift.
- `LogDisplay`: has a portrait and a wave. A page with no title keeps the ones before it.
  Ordinary logs are never parsed.
- The radio sound now plays for any voice message with a glitch above 0. It is a heartbeat.
- `space_art.h/.cpp`: the station (the "Time Engine" design), the rockets and the lost ship. They
  are drawn as round shapes with light and shadow, and `StoryScene` draws everything else.
  The station and ships from before this are kept in `extension/old_designs/`, which is not
  built or exported. Its `README.txt` says how to go back.
- Verified: design 34/34, story 101/101, test menu and Back 66/66, Core Chamber 8/8.
  Every picture checked by eye at 1152 x 648, and some also in narrow and wide windows.
- Only the story pages scale with the window. The rooms, top bar and room text box do not.

- The release DLL has not been rebuilt. Rebuild it before exporting.

## Phase 9 — QA and release (PREPARED, BLOCKED)

- `export_presets.cfg` has a "Windows Desktop" preset writing to `build/ACallFromTomorrow.exe`
  (`build/` is git-ignored). Source, docs and data folders are excluded from the export.
- The release build of the extension is `bin/echoes.windows.template_release.x86_64.dll`
  (build with `target=template_release`).
- **Blocked:** Godot's export templates for 4.7.2 are not installed on this machine, so
  the export itself has not been run. Install them from the editor (Editor → Manage Export
  Templates → Download and Install), then Project → Export → Windows Desktop → Export
  Project.
- Not done: testing the exported build on a machine without the editor.

---

## Open items

- Full hand playtest of rooms 01–05 and the ending, and a review of names, text,
  difficulty (Room 05 allows exactly six shifts), look and sound.
- Install export templates and run the export (see Phase 9).
- The game's title is still open.
- Art, if more is wanted: floors, walls and the Room 03 cables are still plain shapes.

Out of scope: save/load, settings menus, touch controls.

---

## How to build

```
cd ACallFromTomorrow/extension
scons
```

Requires: MSVC (Visual Studio 2022), Python 3, SCons, Godot 4.7.2.  
See `CPP_SETUP.md` for the full setup walkthrough.
