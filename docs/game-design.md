# Game Design
# A CALL FROM TOMORROW
## High-Level Design Document (HLD)

**Document version:** 1.1  
**Project type:** Small, single-player, narrative-driven sci-fi puzzle game about shifting time  
**Engine:** Godot 4.x  
**Gameplay language:** C++ using Godot GDExtension (`godot-cpp`)  
**Target platform:** Windows desktop  
**Development approach:** AI-assisted, incremental, test-driven where practical  
**Primary implementation assistant:** Claude Code / Claude

---

# 1. Project Overview

## 1.1 Vision

*A Call from Tomorrow* is a compact science-fiction mystery in which the player explores an abandoned research station whose rooms exist in different temporal states.

The player must investigate environmental clues, solve logical puzzles, and find out what happened to the station, to its crew, and to the main character's mother.

The game's defining feature, and its only special verb, is the **shift**: the same physical location exists in the Past, the Present and the Future, and the player shifts between them. Shifting reveals different objects, clues and puzzle conditions.

The word carries two meanings that reinforce each other, and no more:

1. **The verb.** Changing time is called *shifting* everywhere the player can read it, and it is done with the Shift key.
2. **The colour shift.** The Past is red-shifted (amber), the Future blue-shifted (violet), and every shift visibly slides and tints the room.

"Shift" is never used for anything else in the game. In particular it is never used for a crew's working hours, so the word always means one thing to the player.

The experience should prioritize:
- An intriguing mystery with a coherent, layered storyline.
- Novel, logical puzzles that reward observation and experimentation.
- Meaningful exploration with minimal unnecessary backtracking.
- One ending that changes the meaning of the opening.
- An atmosphere of isolation, uncertainty, and discovery.
- A polished, achievable scope suitable for a first indie game.

The game should feel intellectually engaging rather than mechanically complicated.

## 1.2 Design principles

1. **Clarity before complexity:** Every puzzle must have a logical solution that can be inferred from available evidence.
2. **One central mechanic:** Shifting drives all gameplay. Each room teaches one new thing a shift can do; nothing else is added.
3. **Small, polished experience:** Prefer five memorable rooms over a large, empty station.
4. **Data and logic separated:** Story content, puzzle conditions, and visual presentation should not be tangled into a single script.
5. **Deterministic gameplay:** The same puzzle state and player actions should produce predictable results.
6. **Keyboard-first usability:** The whole game is playable with movement keys, one interact key and one shift key.
7. **Understandable implementation:** AI-generated code must remain modular, documented, testable, and understandable to the developer.

---

# 2. Scope and Deliverables

## 2.1 Target scope

| Feature | Target |
|---|---|
| Playtime | Approximately 20–40 minutes, in one sitting |
| Main locations | 5 short rooms |
| Core puzzles | 5, one per room, each adding one rule |
| Temporal states | Past, Present, Future |
| Endings | 1 |
| Player mode | Single-player |
| Combat | None |
| Inventory | None. The player can carry one object at a time (Room 4 onward) |
| Online features | None |
| Platform | Windows desktop |

These are scope targets, not reasons to add unnecessary systems. A smaller complete game is preferable to an unfinished larger game.

## 2.2 Explicit exclusions

Do not implement the following unless the developer explicitly approves a scope change:

- Save/load. The game is played in one sitting; progress lives in memory.
- Settings menus and key rebinding.
- Touch controls and mobile export.
- Open-world exploration.
- Combat, enemies, weapons, or elaborate stealth.
- Multiplayer, networking, or online services.
- Procedural level generation.
- Crafting, equipment progression, or inventory management.
- A general-purpose physics simulation.
- A complex NPC relationship system.
- A full voice-acting pipeline.
- A custom game engine or unnecessary low-level optimization.
- A general-purpose scripting framework for hypothetical future games.

Keep the architecture extensible where inexpensive, but implement only what the current game requires.

---

# 3. Story and Narrative Design

## 3.1 Premise

The story below is the full version. Players are shown only part of it (see 3.4).

**2089.** Captain Hale leaves her six-year-old son, Rin, on Earth to run Meridian Station. There are 34 people on the station, including her. Her last message to him is "We will see each other again." The crew builds a receiver that can hear the future. It picks up a man's voice from thirty years ahead, full of static. Hale plays it until she can hear it all: it is Rin, grown up, warning her that the core is failing. She gets the other 33 people to the escape ship and stays to hold the core steady by hand. The ship gets away but is damaged, and its crew drifts in a long sleep. She turns off the power and locks the doors because, to send the call, Rin would have to come to the station. She dies there. **The game never says or shows this.**

**2119.** Rin, now 36 and an investigator, comes to find her. He gets lost, hears a broken message, and thinks it is telling him to go to the core. He opens every door she locked. In the Core Chamber he learns that the voice was his and that the doors were there to protect him. He sends the call. It opens one last shift to 2089, where he meets his mother. They are the same age. She opens the way out for him, and leaves a photo. His call also wakes the 33 people on the lost ship.

The call has no beginning: Rin sends it because he heard it. There is only one Rin.

## 3.2 Narrative objectives

The story should answer these questions through play:

- Whose voice is on the radio?
- Why did Captain Hale lock the doors?
- What was the message really saying?
- Does Rin find his mother?

The story leads from "Whose voice is it?" to "Why did Mom lock the doors?", and the Core Chamber answers both. Nothing before that may say that the voice is Rin's.

## 3.3 Narrative delivery

**No filler.** Every line the player can read does one of two jobs: it moves the story forward, or it is a clue to the puzzle in that room. A line that does neither is cut. Atmosphere comes from how a room looks in each time, not from extra sentences.

The story is told in two ways:

- **Story moments** are shown automatically, once each, and cannot be skipped by a shift. They carry the main story, so that nobody can miss it.
- **Notes and logs** are optional. They read differently in each time, and hold puzzle clues and extra story.

Objects also have their own one-line responses.

Wherever text has more than one page, Q goes back a page, so nobody loses the story by pressing E too fast.

The game opens on full-screen pages: the title and controls, Year 2089, Year 2119, Rin waking up lost, the broken message on the radio, and Rin's first thought. The call and the ending use the same kind of page.

**Pictures.** Every full-screen page has an animated picture, drawn in code. The title shows the station changing between the Past, the Present and the Future, and the shift key changes it too, so players try the main control before they start. Text types itself out. E shows all of it first, and then moves on. Text is warm white, with gold titles.

**The station.** It is built round its core, like a machine for bending time. Two rings rock round the core, and one has twelve marks, like a clock, that light up in turn. In the Present the core is dark and cracked, and part of the outer ring is gone. In the Future sparks jump from the core. The Core Chamber is right below the core. The lost ship is the crew's escape rocket, seen close up.

**Voices.** A voice message is shown as a glowing sound wave. A message that is breaking up is heard as a slow heartbeat, as if someone is alive on the other end. It breaks up exactly where words are missing, and glitches more the worse the signal is. When Rin sends the call, each gap in the wave turns gold as its words appear.

**Notes.** A note pops up on a sheet of paper, with the sound of paper as it is picked up and put down. In the Past the paper is new; in the Present and the Future it is old and stained, and its ink has faded. Hale, Ito and Rin each have their own real handwriting, made from photos. Signed notes are in that person's, and other crew notes are in Ito's. Rin's ink is always fresh. The Door Instructions are printed, because they are official. Anything else, like a conversation or a short message, stays in the text box, with a soft tap for each key press.

**Computer logs.** A log opens on a monitor that switches on and quickly types out its words. In the Past the monitor is clean; in the Present and the Future it is rusty and cracked. Nothing on it flashes quickly.

**Portraits.** Whoever is speaking has a portrait and a name. When Rin meets his mother, her name is shown as HALE, but he still calls her "Mom". The voice on the radio is UNKNOWN, a dark outline with a question mark, until Rin sends the call. Notes and signs have no portrait.

**Quiet clues in the pictures.** As Rin leaves, one window is lit on the dark station: the Core Chamber's. The lost ship has exactly 33 windows. Nothing explains either of them.

Use a combination of:

- Crew notes and logs that differ in each time.
- Changes in a room's appearance across times.
- Puzzle feedback that reveals something.
- One conversation, at the end.

A note should fit on screen without scrolling, and is usually two lines.

**Wording.** The people who ran the station are "the crew". The player is Rin, who is an investigator. Pages and story moments say "Rin" and "he"; messages from objects may say "you". The three times are always "the Past", "the Present" and "the Future", with dates where a date helps. A year is always written "Year 2089" or "Year 2119", never as a number alone.

**Plain names.** Every object is named with a word a player already knows, and its name says what it does: switch, cable, battery, key box, fuse box, receiver, transmitter. Do not use technical or nautical terms (relay, conduit, bulkhead, beacon, array, breaker, cradle). A player should never have to work out what a thing is before working out the puzzle. The same rule applies to feedback: "Wrong order. All three switches have turned off." and not "Sequence fault."

## 3.4 Ending design

There is one ending. All of it takes place in the Core Chamber.

1. Turning on the transmitter plays Hale's saved message. When she repeats the call, it has its own page, with the UNKNOWN portrait, so it is clear that she is not the one saying it. Rin understands that the voice was his and that she turned off the power and locked the doors to protect him.
2. Rin uses the transmitter to send the call. The message from the opening is shown again, and its missing words appear one by one:
   "**Mom,** can you hear me? **It's Rin.** Don't be afraid. The core **is failing. Take everyone and** go. I promise, we will see each other again."
3. The call gives the player one last shift, straight to the Past. Mom is there, and they talk.
4. Rin returns to the Present. The way out, which Hale unlocked in 2089, is now open, and her photo is on the floor.
5. Rin picks up the photo and goes home. The photo shows him at six, with a toy rocket, holding his mother's hand. "33 people are coming home." On the back of the photo: "You kept our promise." The last page shows how many times the player shifted.

**The hidden part.** The opening says 34 people disappeared, and the ending says 33 are coming home. The missing person is Rin's mother. "I can't leave the core yet" is the other hint. Nothing else may reveal it.

---

# 4. Gameplay Design

## 4.1 Core gameplay loop

The main loop is:

1. Explore the current room.
2. Inspect objects and collect information.
3. Identify a mystery or obstacle.
4. Shift to another time.
5. Compare changes and test hypotheses.
6. Activate objects or solve a logical puzzle.
7. Unlock a route or reveal new narrative information.
8. Continue to the next room.

The game should reward careful observation, not reflexes or repeated random interactions.

## 4.2 Player controls

- Movement: WASD or arrow keys.
- Interact: E.
- Shift: the Shift key, or Space.

Shift must never be the only binding for shifting. On Windows, five quick presses of the Shift key open the Sticky Keys dialog. For the same reason, and so each shift's visual feedback has time to read, a short cooldown separates consecutive shifts.

The screen always shows:

- The current time and when it is: `PAST · 2089`, `PRESENT · 2119`, `FUTURE · 2119, three days on`. The dates confirm, without comment, that the call "thirty years and three days" ahead comes from the Future the player can stand in.
- The name of the current room, and under it the room's goal in one plain line ("Goal: unlock the door on the right"), which changes once the goal is met.
- The keys for shifting.
- An inventory slot, always on screen: a picture and the name of the one item the player is carrying, or "NOTHING". The carried item is also drawn in the player's hand.
- Shifts left, in a room that limits them.

In the room itself, every object has its name written under it, doors show where they lead and whether they are locked, and the object the player can use right now is outlined. State is always written in words as well as shown in colour.

The camera does not follow the player. Each room fits on one screen and is always shown whole.

There is no clock. Nothing depends on the time of day, and a running clock would suggest a time limit that does not exist.

Gameplay logic receives abstract input actions (`move_*`, `interact`, `shift`) and never reads physical keys directly.

## 4.3 Exploration and interaction

The player should be able to:

- Move through connected rooms.
- Approach an interactive object.
- Receive a clear indication that the object can be examined or activated.
- Inspect logs, terminals, clues, and puzzle devices.
- Trigger puzzle actions.
- Receive feedback when an action succeeds or fails.
- Move between rooms without losing relevant progression.

Interactions should be contextual. Do not require the player to activate objects from across the room.

For the initial implementation, use a simple interaction range and an interaction interface. Avoid building an elaborate generic interaction framework.

## 4.4 Shifting (the temporal-state system)

The game has exactly three times:

- **PAST**
- **PRESENT**
- **FUTURE**

The initial state is PRESENT.

The player moves between them with the `shift` action, always in the same order: PRESENT, FUTURE, PAST, and back to PRESENT.

### Expected behavior

Switching timelines should update the relevant objects and environmental representation of the current room.

Examples:

- A broken bridge in the Present may be intact in the Past.
- A sealed door may have a readable access panel in the Past.
- A power cable may be whole in the Past but broken in the Present.
- A future room may reveal the consequence of an earlier action.
- A terminal may provide different information in different states.

These are examples of possible puzzle elements, not mandatory implementations for every room.

### Core rules

1. The active timeline is a single authoritative game-state value.
2. Timeline transitions are handled by one central system.
3. Room objects react to timeline changes through a defined interface or equivalent mechanism.
4. Each temporal object explicitly defines its behavior in relevant states.
5. A room must not independently maintain a conflicting copy of the active timeline.
6. Switching states must not arbitrarily reset unrelated puzzle progress.
7. Visual changes and gameplay consequences must remain consistent.
8. Invalid transitions or unavailable interactions must fail predictably.
9. Timeline switching should provide immediate visual feedback.
10. Temporal state must be represented using an enum or equivalent strongly defined type, not arbitrary strings throughout the codebase.
11. A short cooldown separates consecutive player shifts.
12. Every shift is visible: the world tint changes (amber Past, neutral Present, violet Future) and the view nudges sideways.
13. Anything the player is carrying shifts with them. Everything else stays in its own time.
14. **Time runs one way.** What is done in the Past holds in the Present and the Future. What is done in the Present holds in the Future and never reaches the Past. What is done in the Future changes nothing earlier. The only thing that travels backward is what the player carries. This covers what objects say as well as what they do: a spot emptied in the Past is empty later, and a puzzle solved in the Present leaves the Past as it was.
15. **Doors are the one exception.** A door opens in whichever time it was unlocked in, and once open it stays open in all three times, so the way through the station never closes behind a shift.

### Persistence and causality

The initial design distinguishes two concepts:

- **Active timeline:** Which temporal representation is currently displayed.
- **Puzzle progression:** Which clues have been discovered, mechanisms activated, and routes unlocked.

Switching timelines should not automatically erase puzzle progression.

Some puzzles may allow actions in one state to affect another. These effects must be explicit, deterministic rules rather than accidental consequences of node visibility or scene reloads.

The first implementation should support simple temporal differences and controlled cross-timeline dependencies. Avoid implementing a full simulation of alternate histories.

---

# 5. Puzzle Design

## 5.1 Puzzle philosophy

Every puzzle must have:

- A clearly observable problem.
- Sufficient clues to reason toward a solution.
- A meaningful use of temporal states, exploration, or information.
- Immediate and understandable feedback.
- A predictable result after successful completion.

Do not create puzzles whose solutions depend on guessing an arbitrary sequence without clues.

Puzzles should gradually introduce mechanics, then combine previously learned ideas.

## 5.2 Puzzle progression

There is one puzzle per room. Each room adds one rule about what a shift can do and keeps all the earlier ones, so difficulty rises through combination, not obscurity.

| Room | What shifting does | The puzzle |
|---|---|---|
| 1. Entry Chamber | Shift to **act**: a thing only works in one time | A dead access panel is live in the Past |
| 2. Operations Hub | Shift to **read**: the answer is split across times | The order in which to turn on three switches, pieced together from notes in three times |
| 3. Power and Maintenance | Shift to **cause**: what is set in the Past stays set | A power route chosen in the Past decides whether the generator starts in the Present |
| 4. Research Laboratory | Shift to **carry**: what you hold shifts with you | An object that exists in one time is needed in another |
| 5. Storage Bay | Shift to **place**: where a thing stands in the Past is where it stands later, and where you stand carries across a shift | Crates pushed on a grid; each crate moves in only one time; a crate left in the Past is a blockage in the Present and a bridge in the Future |
| 6. Core Chamber | Shift under a **limit**: only a few shifts, so order matters | All the earlier rules, planned within a shift budget |

**Carry (Room 4).** The player can hold one object. A held object travels across shifts; everything else stays in its own time.

**Limit (Room 5).** The room grants six shifts, which is exactly the minimum the solution needs. Because the times always come in the same order, a shift cannot be taken back: the puzzle is deciding what to do at each stop. Shifting with none left resets the room, never the game, and the player keeps what they learned.

## 5.3 Puzzle state

Puzzle logic should be separated from presentation.

A puzzle may track:

- Whether it has been discovered.
- Whether required clues have been found.
- Whether a mechanism has been activated.
- Whether the puzzle has been solved.
- Which subsequent room, clue, or narrative event it unlocks.

Use only the state required by a particular puzzle. Not every puzzle needs every field.

Important puzzle state should not live exclusively in temporary UI elements or visual nodes.

## 5.4 Feedback and accessibility

The player should receive feedback for:

- Successful interactions.
- Failed or incomplete puzzle attempts.
- Newly discovered clues.
- Unlocked routes.
- Timeline transitions.
- Important narrative choices.

Use visual indicators, concise text, and sound where appropriate. Do not rely on colour alone to communicate important puzzle information.

---

# 6. World and Level Structure

## 6.1 Room-based design

The station consists of five principal rooms connected through a controlled progression.

Each room should have:

- A recognizable visual identity.
- A clear navigable layout.
- One primary gameplay objective or narrative revelation.
- A small number of interactable objects.
- A reason to use temporal states.
- An exit or progression condition.

Avoid large empty spaces and unnecessary corridors.

## 6.2 Room progression

### Room 1 — Entry Chamber

- Introduce movement, interaction and the shift.
- First crew note: the door is locked down, and its panel only worked in 2089.
- Rule taught: shift to act.

### Room 2 — Operations Hub

- The radio plays part of the message again. In 2089, the crew heard the same voice from thirty years ahead. Nobody knew him.
- Rule taught: shift to read.

### Room 3 — Power and Maintenance

- The generator was shut down by order of Captain Hale: "Without power, no one can use the transmitter. It must never be used again." Rin asks why, and her saved message in the Core Chamber answers it. In the Future, the core is overheating.
- Rule taught: shift to cause.

### Room 4 — Research Laboratory

- Levi is named only once, in the dusty crystal case in the Future, and is never explained.
- On Hale's orders, the crew took the receiver apart. Rebuilt, it plays the call more clearly: "Mom... can you hear me?"
- Rule taught: shift to carry.

### Room 5 — Storage Bay

- The crew strapped down a crate and locked a gate so that the Core Chamber door could never be opened: "He must never reach the core."
- Rule taught: shift to place. A push in one time carries into every later time and never into an earlier one. The player's own position carries across a shift, and a shift is refused where something solid stands in the time being entered.
- A reset lever puts every crate back, so a crate pushed into a corner is never a dead end.

### Room 6 — Core Chamber

- The transmitter that sends the call. Everything the player has learned, under a shift limit.
- The truth, the call, the meeting with Mom, and the way home (see 3.4).

Build and validate one room at a time.

## 6.3 Room transitions

The player should progress through clearly defined connections between rooms.

The implementation should avoid tightly coupling one room's internal node paths to another room's internal implementation.

Room transitions should preserve the relevant global progression and restore the intended player position on entry.

---

# 7. Visual and Audio Direction

## 7.1 Visual style

The intended style is **2D isometric or 2.5D-inspired science fiction**, using a 2D-first implementation.

The world should feel like an abandoned, technologically advanced research station.

Suggested visual characteristics:

- Geometric architecture and clean silhouettes.
- Restrained sci-fi colour palettes.
- Cool blue-grey environmental surfaces.
- Cyan or teal for active technology.
- Amber for the Past: the whole room is red-shifted.
- Violet for the Future: the whole room is blue-shifted.
- Selective lighting, glow, particles, and environmental animation.
- Readable silhouettes and clear interaction indicators.

The colours are an initial art direction, not the only means of distinguishing states.

## 7.2 Art-production approach

Start with greybox geometry and placeholder assets.

Replace placeholders progressively with reusable visual assets after gameplay and room layouts are stable.

Use Krita for 2D asset creation. AI-generated images may be used for concept exploration, but production assets must be visually consistent, appropriately licensed, and suitable for use in the game.

Do not block gameplay development on final artwork.

## 7.3 Audio

Music is kept for the end. It starts when Rin sends the call, and plays through the meeting with his mother and the ending. Before that there is only the hum of the station and the sounds of what the player does. Sounds heard often must be soft.

Use audio to reinforce:

- Environmental isolation.
- Terminal activation.
- Timeline transitions.
- Puzzle completion.
- Important narrative discoveries.
- The tension surrounding the station's final events.

Audio should be layered on after the basic gameplay loop works. The first prototype can use placeholders or silence.

---

# 8. Technical Architecture

## 8.1 Engine and language constraints

Use Godot 4.x and **C++ through GDExtension with `godot-cpp` for gameplay logic**.

The project uses Godot's native scene system, resources, physics, renderer, UI, and export tools.

The existing `.tscn` scenes must be retained and improved incrementally.

### C++ policy

- Implement gameplay classes in C++.
- Register engine-facing classes through GDExtension.
- Use Godot's native APIs and `godot-cpp` bindings.
- Keep the native project configuration and scene/resource files intact.
- Do not introduce GDScript gameplay implementations as a shortcut.
- Do not replace Godot's scene system with custom C++ infrastructure.
- Avoid writing custom engine subsystems when Godot already provides the required functionality.

Some project metadata and native resource files will remain in Godot's own formats. C++-only gameplay does not mean converting `.tscn`, `.tres`, or `project.godot` into C++.

Before adding any new build dependencies, verify the installed Godot version, compiler toolchain, Python/SCons requirements, and compatible `godot-cpp` branch.

## 8.2 High-level component architecture

The game should have the following logical components.

### Main / Game Bootstrap

Responsibilities:
- Initialize the main game scene.
- Instantiate the starting room and player.
- Connect required global systems.
- Establish the starting gameplay state.

It should not contain all gameplay logic.

### Player Controller

Responsibilities:
- Process abstract movement input.
- Move the character using Godot's physics APIs.
- Respect collision boundaries.
- Expose a consistent interaction origin or range.
- Work through abstract input actions only.

Movement, input mapping, and interaction logic should remain separable.

### Interaction System

Responsibilities:
- Identify nearby interactable objects.
- Determine whether interaction is currently possible.
- Trigger the selected object's interaction behavior.
- Provide feedback to the UI.

Start with a simple nearby-object model. Avoid unnecessary global registries or complicated prioritization rules.

### Timeline Controller

Responsibilities:
- Store the authoritative active timeline.
- Expose the current timeline through a defined API.
- Validate timeline changes and enforce the cooldown between shifts.
- Notify interested systems when the timeline changes.
- Coordinate room-level temporal updates.

Other gameplay systems must not independently mutate the authoritative timeline value.

### Temporal Object Interface

Responsibilities:
- Allow objects to respond to timeline changes.
- Define how an object determines its active, visible, or interactive state.
- Keep temporal behavior local to the object or its dedicated controller.
- Avoid duplicating timeline-cycling logic across objects.

A door, terminal, bridge, or environmental device can implement different temporal behavior while sharing a common contract.

### Puzzle System

Responsibilities:
- Evaluate puzzle conditions.
- Track puzzle progression.
- Trigger puzzle completion.
- Notify the game when a route or narrative event is unlocked.

Keep puzzle rules separate from the rendering of puzzle objects and UI.

### Dialogue and Evidence System

Responsibilities:
- Present readable text logs and terminal content.
- Track important discoveries when necessary.
- Support concise narrative interactions.
- Make evidence available to later puzzle logic where required.

Do not create a complex dialogue engine until the actual story requires it.

### UI System

Responsibilities:
- Display interaction prompts.
- Display the current timeline.
- Present logs, choices, and puzzle feedback.
- Provide a title screen and an ending screen.

UI should request gameplay actions through defined interfaces rather than directly modifying unrelated internal variables.

### Progress State

Responsibilities:
- Hold solved-puzzle flags and named values for the current sitting.
- Survive room changes, so rooms can restore themselves when re-entered.
- Reset cleanly when a new game starts.

Nothing is written to disk.

## 8.3 Communication between components

Prefer explicit, well-defined APIs and Godot signals where event notification is appropriate.

Examples:

- The timeline controller announces a timeline change.
- Temporal objects respond to that change.
- The puzzle system announces puzzle completion.
- The UI displays the resulting feedback.
- The progression system records important unlocks.

Do not use arbitrary node-path lookups throughout the codebase or let unrelated components manipulate each other's internal state.

Use direct references where ownership is clear and signals where decoupling is beneficial.

Avoid building a universal event bus, dependency-injection framework, or other abstraction unless a real requirement justifies it.

## 8.4 Data-driven content

Keep content that changes frequently separate from gameplay implementation wherever practical.

Examples include:

- Dialogue and log text.
- Puzzle clues and expected answers.
- Room progression metadata.
- Timeline-specific object configuration.
- Ending text and choice consequences.

Use Godot resources or simple structured data when they make authoring easier.

Do not build a custom content editor or complex scripting language for this small project.

---

# 9. Project Organization

Use the following as the target structure, adapting existing files rather than moving everything unnecessarily.

    ACallFromTomorrow/
    ├── project.godot
    ├── scenes/
    │   ├── main/
    │   │   └── main.tscn
    │   ├── player/
    │   │   └── player.tscn
    │   ├── rooms/
    │   │   ├── room_01.tscn
    │   │   └── terminal.tscn
    │   └── ui/
    ├── src/
    │   ├── player/
    │   ├── interaction/
    │   ├── timeline/
    │   ├── puzzles/
    │   ├── dialogue/
    │   ├── game/
    │   └── ui/
    ├── include/
    ├── assets/
    │   ├── art/
    │   ├── audio/
    │   └── fonts/
    ├── data/
    │   ├── dialogue/
    │   └── puzzles/
    ├── tests/
    ├── docs/
    │   ├── HLD.md
    │   ├── development-log.md
    │   └── decisions.md
    ├── godot-cpp/
    ├── SConstruct
    └── README.md

The final native-extension layout may vary according to the selected `godot-cpp` build setup. Keep generated build outputs and third-party source management consistent with the chosen build workflow.

Do not move existing files merely to match this diagram. First inspect the repository, identify what already exists, and propose a minimal migration plan.

The existing Git repository and initial commit must be preserved.

---

# 10. C++ and GDExtension Engineering Standards

## 10.1 Build system

Establish a reproducible native-extension build.

The implementation must document:

- Supported Godot version.
- Compatible `godot-cpp` version or branch.
- Required C++ compiler and build tools.
- Build commands for the developer's operating system.
- How the compiled extension is loaded by Godot.
- How to rebuild after C++ changes.

Do not guess dependency versions. Verify compatibility before configuring the build.

## 10.2 Code quality

C++ gameplay code should:

- Use clear class and method names.
- Keep each class focused on a small set of responsibilities.
- Prefer explicit types for important gameplay state.
- Validate assumptions at boundaries.
- Handle missing nodes and resources safely.
- Avoid unnecessary raw-pointer ownership and lifetime hazards.
- Follow Godot's memory-management conventions for engine objects.
- Avoid deeply nested conditional logic.
- Avoid magic numbers for frequently tuned gameplay settings.
- Keep reusable logic separate from room-specific content.
- Include concise comments explaining non-obvious decisions.

Use Godot's provided APIs rather than reimplementing physics, scene management, or signal dispatch.

## 10.3 Error handling and observability

During development:

- Log important initialization failures.
- Report missing required resources clearly.
- Report invalid puzzle transitions where useful.
- Avoid silently swallowing errors.
- Avoid flooding the output with per-frame debug messages.
- Keep useful debug output for timeline changes and puzzle completion.

A developer should be able to diagnose a broken scene or extension without guessing which subsystem failed.

## 10.4 Testing strategy

Use a practical testing pyramid:

1. **Build validation:** The C++ extension compiles and loads.
2. **Focused logic tests:** Timeline cycling, puzzle conditions, and progression rules.
3. **Scene integration tests:** Player, room, interactions, and temporal objects work together.
4. **Manual gameplay tests:** The game remains understandable and playable.
5. **Export tests:** The exported Windows build runs on a machine that does not have the editor.

Do not introduce a large testing framework unless it provides clear value. Small focused tests and repeatable manual test procedures are sufficient initially.

---

# 11. Progression Design

The game is played in one sitting, so progress is kept in memory and never saved to disk.

Progress consists of:

- Solved puzzle identifiers.
- Named values that puzzles depend on (for example, which route a selector was left on).
- What the player is carrying, if anything.

Use stable identifiers for puzzles and values, not scene-tree paths. Rooms are rebuilt every time they are entered and must restore themselves from this state.

The active time is not part of progress. A new game always starts in the Present.

---

# 12. Performance and Platform Requirements

- The game targets Windows desktop and is played with a keyboard.
- Avoid hard-coded assumptions about screen resolution.
- Keep text readable at the default window size.
- The goal is stable, responsive gameplay, not advanced rendering. Avoid expensive per-frame work.
- Validate actual performance before optimizing. Do not sacrifice clarity for speculative gains.

---

# 13. Development Roadmap

Development should proceed through independently testable milestones.

## Phase 0 — Repository and native-extension foundation

Goals:
- Inspect the existing Godot project and Git repository.
- Confirm the Godot version and installed toolchain.
- Establish a compatible `godot-cpp` build.
- Register a minimal C++ extension class.
- Confirm that Godot can load the extension.

Acceptance criteria:
- The original project still opens.
- Existing scenes remain intact.
- The native extension builds and loads successfully.
- Build and run instructions are documented.
- A Git commit captures the working foundation.

## Phase 1 — Migrate the existing prototype to C++

Goals:
- Preserve `Main`, `Room`, `Player`, floor, wall collisions, and camera.
- Move gameplay movement into a C++ class.
- Preserve collision and camera behavior.
- Keep the player scene editable in Godot.

Acceptance criteria:
- The project runs with the C++ player implementation.
- Movement works.
- Wall collisions work.
- The camera behaves correctly.
- No unnecessary scene recreation has occurred.

## Phase 2 — Interaction foundation

Goals:
- Implement a reusable interaction contract.
- Add a terminal.
- Support proximity-based interaction.
- Display a prompt or concise feedback.
- Keep the interaction logic separate from terminal presentation.

Acceptance criteria:
- The player can approach and activate the terminal.
- The terminal cannot be activated outside its intended range.
- Interaction behavior can be reused by future puzzle objects.

## Phase 3 — Temporal-state foundation

Goals:
- Implement the central timeline controller.
- Define the three timeline states.
- Add a visible timeline indicator.
- Make selected room objects react to timeline changes.

Acceptance criteria:
- Timeline cycling is deterministic.
- There is one authoritative active timeline.
- Objects update correctly when the timeline changes.
- Switching timelines does not unintentionally erase puzzle progress.

## Phase 4 — First complete temporal puzzle

Goals:
- Create a simple puzzle using at least two timeline states.
- Introduce a clue, an interactable mechanism, and a completion condition.
- Provide understandable success and failure feedback.

Acceptance criteria:
- The puzzle can be solved from a fresh game.
- Its solution is supported by available clues.
- Completion is recorded correctly.
- Repeated interactions do not corrupt its state.
- The puzzle can be reset or replayed during testing.

## Phase 5 — Room progression and narrative prototype

Goals:
- Build the first two connected rooms.
- Add logs and narrative discoveries.
- Introduce puzzle progression and room transitions.
- Establish the narrative's central mystery.

Acceptance criteria:
- The player can progress through both rooms.
- Relevant evidence persists across transitions.
- The narrative is understandable without external explanation.
- The game has a beginning, a playable mystery, and a clear short-term objective.

## Phase 6 — Complete gameplay

Goals:
- Make shifting the game's verb: Shift key, cooldown, world tint, and text that says "shift".
- Build Room 3 (shift to cause), Room 4 (shift to carry) and Room 5 (shift under a limit).
- Implement the final scene and the ending.

Acceptance criteria:
- The complete game can be played from beginning to end.
- Each room teaches exactly one new rule.
- The ending can be reached, and its last step is a shift.
- There are no progression blockers.

## Phase 7 — Title, opening and ending screens

Goals:
- A title screen that shows the controls.
- The opening text card (see 3.3), shown before Room 1.
- Ending pages, with a way to play again.

Acceptance criteria:
- A new player can start, finish and restart without the editor.
- Restarting clears all progress.

## Phase 8 — Art, audio, and polish

Goals:
- Replace the greybox look: HUD, log panel, prompts, room art and object shapes.
- Frame each room so all of it is visible at once.
- Add a sound for the shift, for interaction and for puzzle completion.
- Improve the shift transition and puzzle feedback.
- Refine pacing and reduce confusion.

Acceptance criteria:
- Interactable objects are distinguishable.
- A shift is unmistakable, with or without colour.
- The experience feels cohesive, not like a collection of prototypes.

## Phase 9 — QA and release

Goals:
- Play the entire game repeatedly, and have someone else play it.
- Fix crashes and blockers.
- Produce and test an exported Windows build.

Acceptance criteria:
- A fresh player can complete the game.
- The ending works.
- The exported build runs on a machine without the editor.

---

# 14. Git and AI-Assisted Development Workflow

## 14.1 Source control

Use Git throughout development.

Create commits at meaningful milestones, including:

- Working native-extension setup.
- Successful C++ player migration.
- Functional interaction system.
- Functional timeline controller.
- First completed puzzle.
- Each complete room.
- Release candidates.

Do not combine unrelated features into one enormous change.

Before a risky change, confirm that the working tree is understood and the current state is recoverable.

Never delete or overwrite existing scenes, project settings, or source files without inspecting their contents and explaining why the change is necessary.

## 14.2 Claude's implementation workflow

Claude should operate as an incremental engineering partner, not as an autonomous developer that rewrites the project.

For every task:

1. Inspect the existing files and relevant scene structure.
2. Read the current project configuration and related code.
3. Explain the proposed change and the reason for it.
4. Identify the files that need to be created or modified.
5. Implement only the agreed task.
6. Build the extension or run relevant checks.
7. Explain how the developer can test the result in Godot.
8. Report what succeeded, what failed, and any remaining limitations.
9. Summarize the changed files and key design decisions.
10. Suggest a Git commit message.

If a build or test fails, diagnose the failure before moving to the next feature.

Do not claim a feature works unless the relevant checks have actually been performed. If Claude cannot run Godot or inspect the rendered game, it must explicitly identify what requires manual verification.

## 14.3 Learning requirement

The developer wants to learn game development, not merely receive a generated codebase.

For each meaningful implementation, Claude should explain:

- The responsibility of the component.
- Why it belongs in that part of the architecture.
- How it interacts with existing systems.
- Any important C++ or Godot concept introduced.
- How to inspect or debug it.
- What trade-offs the implementation makes.

Explanations should be concise and practical, tied to the current code.

Prefer implementing one coherent feature at a time over generating many unrelated systems.

## 14.4 Constraints on AI-generated architecture

Claude must not:

- Rewrite the project from scratch.
- Replace working scenes merely to match a proposed directory structure.
- introduce GDScript gameplay implementations.
- Generate the entire game in one pass.
- Add third-party dependencies without justification.
- Build abstractions for hypothetical future requirements.
- Introduce complex design patterns without a concrete benefit.
- Hide critical game logic inside giant classes.
- Modify unrelated systems while implementing a small feature.
- Treat successful compilation as proof that gameplay is correct.

If an architectural decision is unclear, Claude should explain the alternatives and ask the developer before making a costly or irreversible choice.

---

# 15. Definition of Done

The game is complete when:

- The five-room story is playable from beginning to end in one sitting.
- Each room has one puzzle, and each puzzle teaches one new use of the shift.
- The three times are meaningful to gameplay.
- The story resolves in one ending, reached with one last shift.
- Interactions, puzzle progression, and room transitions work reliably.
- A shift is always obvious on screen.
- The C++ GDExtension builds reproducibly.
- An exported Windows build runs without the editor.
- The project remains understandable and maintainable.

The objective is a **small, complete, polished game**, not a technically elaborate prototype that never reaches release.

---

# 16. Immediate Next Steps

Do not start implementing the entire HLD at once.

The immediate task is to establish the C++ GDExtension foundation while preserving the existing project.

1. Inspect the repository, Git status, `project.godot`, and existing `.tscn` files.
2. Identify the current Godot version and available C++ build tools.
3. Propose the smallest compatible GDExtension setup.
4. Build and load a minimal C++ extension.
5. Migrate player movement to C++ without recreating the working scenes.
6. Verify movement, collisions, and camera behavior.
7. Commit the working milestone before implementing interactions.

Only after this foundation is stable should development proceed to interaction, timeline switching, and the first complete temporal puzzle.

**Guiding principle:** Build the smallest working version of each system, validate it, understand it, and then extend it. Every system must serve the actual game described in this document.

