# Game Design
# ECHOES OF TOMORROW
## High-Level Design Document (HLD)

**Document version:** 1.0  
**Project type:** Small, single-player, narrative-driven sci-fi puzzle adventure  
**Engine:** Godot 4.x  
**Gameplay language:** C++ using Godot GDExtension (`godot-cpp`)  
**Initial target:** Android  
**Secondary target:** Windows/Linux desktop, with a potential Steam release  
**Development approach:** AI-assisted, incremental, test-driven where practical  
**Primary implementation assistant:** Claude Code / Claude

---

# 1. Project Overview

## 1.1 Vision

*Echoes of Tomorrow* is a compact science-fiction mystery in which the player explores an abandoned research station whose rooms exist in different temporal states.

The player must investigate environmental clues, solve logical puzzles, reconstruct what happened to the station, and make a final decision that determines the outcome of the story.

The game's defining feature is its **temporal-state mechanic**: the same physical location can exist in the Past, Present, or Future, and changing the timeline reveals different objects, clues, and puzzle conditions.

The experience should prioritize:
- An intriguing mystery with a coherent, layered storyline.
- Novel, logical puzzles that reward observation and experimentation.
- Meaningful exploration with minimal unnecessary backtracking.
- A small number of consequential narrative choices.
- An atmosphere of isolation, uncertainty, and discovery.
- A polished, achievable scope suitable for a first indie game.

The game should feel intellectually engaging rather than mechanically complicated.

## 1.2 Design principles

1. **Clarity before complexity:** Every puzzle must have a logical solution that can be inferred from available evidence.
2. **One central mechanic:** Temporal manipulation should drive most gameplay rather than becoming one feature among dozens.
3. **Small, polished experience:** Prefer five memorable rooms over a large, empty station.
4. **Data and logic separated:** Story content, puzzle conditions, and visual presentation should not be tangled into a single script.
5. **Deterministic gameplay:** The same puzzle state and player actions should produce predictable results.
6. **Mobile-first usability:** Interactions must be comfortable on a touchscreen without compromising desktop controls.
7. **Understandable implementation:** AI-generated code must remain modular, documented, testable, and understandable to the developer.

---

# 2. Scope and Deliverables

## 2.1 Minimum viable game

The first complete release should target the following scope:

| Feature | Target |
|---|---|
| Playtime | Approximately 30–60 minutes |
| Main locations | 5 distinct rooms |
| Core puzzles | 6–8 |
| Temporal states | Past, Present, Future |
| Endings | 2 |
| Player mode | Single-player |
| Combat | None |
| Inventory | No complex inventory; lightweight evidence tracking only if needed |
| Online features | None |
| Initial platform | Android |
| Later platform | Desktop / potential Steam release |

These are scope targets, not reasons to add unnecessary systems. A smaller complete game is preferable to an unfinished larger game.

## 2.2 Explicit exclusions for the first release

Do not implement the following unless the developer explicitly approves a scope change:

- Open-world exploration.
- Combat, enemies, weapons, or elaborate stealth.
- Multiplayer, networking, or online services.
- Procedural level generation.
- Crafting, equipment progression, or complex inventory management.
- A general-purpose physics simulation.
- A complex NPC relationship system.
- A full voice-acting pipeline.
- A custom game engine or unnecessary low-level optimization.
- A general-purpose scripting framework for hypothetical future games.

Keep the architecture extensible where inexpensive, but implement only what the current game requires.

---

# 3. Story and Narrative Design

## 3.1 Premise

In 2089, Meridian, an experimental research station studying temporal phenomena, disappears from official records.

Thirty years later, a reconnaissance drone discovers the station apparently intact. It also detects a distress signal timestamped three days in the future.

The player assumes the role of **Rin**, an investigator sent to investigate the anomaly and reconstruct the station's final events.

Upon entering Meridian, Rin discovers that its rooms do not share a consistent temporal state. Some appear preserved from the past, others reflect the station's abandoned present, and others reveal possible or actual future conditions.

Logs, environmental changes, contradictory records, and puzzle outcomes gradually reveal that the station's disappearance is connected to its temporal experiments.

The central mystery is not merely what destroyed or erased Meridian. It is whether the station's apparent disaster was an accident, an intentional intervention, or a consequence of an event that has not yet occurred.

## 3.2 Narrative objectives

The story should answer the following questions through gameplay:

- What was Meridian researching?
- Why did it disappear from the historical record?
- Why is its distress signal dated in the future?
- What relationship exists between the three temporal states?
- What caused the station's final crisis?
- What decision must Rin make to determine the outcome?

Do not reveal all answers in exposition. Let players infer important facts by comparing clues across timelines.

## 3.3 Narrative delivery

Use a combination of:

- Environmental storytelling.
- Short text logs and research notes.
- Terminal interactions.
- Changes in room appearance across timelines.
- Puzzle solutions that reveal new information.
- A small number of explicit choices.

Dialogue and documents should be concise. Avoid long text dumps that interrupt exploration.

## 3.4 Ending design

The game has two endings determined by a final consequential decision.

The endings should represent different interpretations or responses to the station's discovery, rather than a simplistic good-versus-evil choice.

Both endings should be supported by evidence encountered during the game. The player should understand the stakes before choosing.

The precise ending scenes and their implications can be finalized during narrative implementation, but the two-ending requirement must remain part of the release scope.

---

# 4. Gameplay Design

## 4.1 Core gameplay loop

The main loop is:

1. Explore the current room.
2. Inspect objects and collect information.
3. Identify a mystery or obstacle.
4. Switch temporal states.
5. Compare changes and test hypotheses.
6. Activate objects or solve a logical puzzle.
7. Unlock a route or reveal new narrative information.
8. Continue to the next room.

The game should reward careful observation, not reflexes or repeated random interactions.

## 4.2 Player controls

### Desktop

- Movement: WASD or arrow keys.
- Interact: E or an equivalent configurable action.
- Switch temporal state: dedicated key or cycling action.
- Pause/menu: Escape.
- UI navigation: mouse and keyboard.

### Android

- Movement: a suitable touch control, such as a virtual joystick or contextual directional control.
- Interaction: contextual on-screen button.
- Temporal switching: dedicated visible UI control.
- Menus and choices: touch-friendly buttons.

The implementation must not assume keyboard availability. Gameplay logic should receive abstract actions rather than directly depend on physical keys.

Exact key bindings and touch-control layout can be refined after the first playable build.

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

## 4.4 Temporal-state system

The game has exactly three primary timeline states:

- **PAST**
- **PRESENT**
- **FUTURE**

The initial state is PRESENT.

The player can switch between these states using a dedicated action or UI control.

### Expected behavior

Switching timelines should update the relevant objects and environmental representation of the current room.

Examples:

- A broken bridge in the Present may be intact in the Past.
- A sealed door may have a readable access panel in the Past.
- A power conduit may be functional in the Past but destroyed in the Present.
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

## 5.2 Candidate puzzle patterns

The game may use combinations of the following patterns:

**A. Temporal access**

A door or passage can be accessed only in one state. The player discovers information in another state that explains how to proceed.

**B. Information reconstruction**

Different timelines contain fragments of a sequence, code, or event. Comparing evidence reveals the correct solution.

**C. Power restoration**

A power source, conduit, or mechanism differs across temporal states. The player must determine which state permits the required action.

**D. Cause and consequence**

A clue in one timeline reveals the consequence of an event in another. The player uses this information to infer a required action.

**E. Environmental transformation**

A physical obstacle changes between states, revealing a path, mechanism, or previously inaccessible area.

**F. Contradictory records**

Two logs disagree about an event. Other evidence across the station reveals which interpretation is consistent.

**G. Multi-room deduction**

Information discovered in one room is required to solve a later puzzle, encouraging players to connect narrative clues.

These are puzzle design patterns. Select approximately 6–8 actual puzzles, ensure they differ meaningfully, and avoid making every puzzle a simple sequence of timeline switches.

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

## 6.2 Proposed room progression

The following is an initial structural proposal. Room names and puzzle details can be refined as the story develops.

### Room 1 — Arrival / Entry Chamber

Purpose:
- Introduce movement and interaction.
- Establish the atmosphere of the abandoned station.
- Teach timeline switching safely.
- Present the first simple temporal puzzle.

### Room 2 — Operations Hub

Purpose:
- Introduce terminals and research logs.
- Establish the first major narrative clues.
- Require the player to compare information across timelines.

### Room 3 — Power and Maintenance

Purpose:
- Introduce more complex environmental dependencies.
- Require the player to reason about mechanisms that differ between states.
- Unlock access to deeper sections of the station.

### Room 4 — Temporal Research Laboratory

Purpose:
- Reveal the most important discoveries about Meridian's experiments.
- Combine multiple temporal mechanics.
- Present evidence that changes the player's understanding of the mystery.

### Room 5 — Core Chamber

Purpose:
- Bring together the narrative and gameplay threads.
- Present the final puzzle and consequential decision.
- Lead to one of the two endings.

This structure is a starting point, not a requirement to implement all five rooms immediately. Build and validate one room at a time.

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
- Amber for historical or past-state clues.
- Violet for future-state anomalies.
- Selective lighting, glow, particles, and environmental animation.
- Readable silhouettes and clear interaction indicators.

The colours are an initial art direction, not the only means of distinguishing states.

## 7.2 Art-production approach

Start with greybox geometry and placeholder assets.

Replace placeholders progressively with reusable visual assets after gameplay and room layouts are stable.

Use Krita for 2D asset creation. AI-generated images may be used for concept exploration, but production assets must be visually consistent, appropriately licensed, and suitable for use in the game.

Do not block gameplay development on final artwork.

## 7.3 Audio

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
- Work with keyboard and touch-based controls.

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
- Validate timeline changes.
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
- Provide pause and settings menus.
- Support mobile and desktop layouts.

UI should request gameplay actions through defined interfaces rather than directly modifying unrelated internal variables.

### Save / Progress System

Responsibilities:
- Save relevant progression and settings.
- Restore the player's current progression.
- Preserve puzzle completion and important narrative choices.
- Handle versioning or missing save fields gracefully.

Implement this after the core gameplay loop is validated, not before.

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

    EchoesOfTomorrow/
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
5. **Platform tests:** Android input, performance, and export behavior are validated before release.

Do not introduce a large testing framework unless it provides clear value. Small focused tests and repeatable manual test procedures are sufficient initially.

---

# 11. Save and Progression Design

Save data should represent meaningful game progress rather than duplicate every runtime variable.

Potential saved information:

- Current room identifier.
- Player position or checkpoint.
- Solved puzzle identifiers.
- Discovered evidence identifiers.
- Important narrative choices.
- Ending state, if appropriate.
- Relevant gameplay settings.

The active timeline should only be persisted if the chosen save/checkpoint design requires it.

Use stable identifiers for puzzles, evidence, and progression flags rather than depending on fragile scene-tree paths.

Define a simple recovery behavior if the save file is missing, invalid, or from an older version.

Save/load is not part of the initial room prototype. Implement it after the room progression and puzzle-state model are stable.

---

# 12. Performance and Platform Requirements

## 12.1 Android-first requirements

- Support touch-based movement and interaction.
- Keep text readable on small screens.
- Ensure controls do not obscure puzzle-critical objects.
- Avoid unnecessary high-resolution textures.
- Avoid expensive per-frame operations and unnecessary scene processing.
- Test on a real Android device before release.
- Ensure pausing and resuming the app do not corrupt gameplay state.

## 12.2 Desktop compatibility

Maintain a clean separation between input, gameplay, and presentation so that keyboard/mouse controls can coexist with mobile controls.

Avoid hard-coded assumptions about screen resolution or orientation.

Keep desktop play functional throughout development where practical.

## 12.3 Performance targets

The initial goal is stable, responsive gameplay rather than advanced rendering.

Avoid adding complex 3D rendering, elaborate post-processing, or heavy simulation unless it materially improves the experience.

Validate actual performance before optimizing. Do not sacrifice code clarity for speculative performance gains.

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
- Build the remaining rooms.
- Implement approximately 6–8 puzzles.
- Complete the main story.
- Implement the final choice and two endings.

Acceptance criteria:
- The complete game can be played from beginning to end.
- No required puzzle is impossible to solve.
- Both endings can be reached through intended choices.
- There are no major progression blockers.

## Phase 7 — Save/load, UI, and accessibility

Goals:
- Implement saving and restoring progression.
- Add pause, settings, and necessary menus.
- Improve control feedback.
- Support mobile and desktop layouts.

Acceptance criteria:
- Progress survives a restart.
- UI remains readable at target resolutions.
- Keyboard and touch input use the same gameplay actions.
- Invalid saves fail gracefully.

## Phase 8 — Art, audio, and polish

Goals:
- Replace essential placeholders.
- Add animation, environmental details, and audio.
- Improve transitions and puzzle feedback.
- Refine pacing and reduce confusion.

Acceptance criteria:
- The game has a consistent visual identity.
- Interactable objects are distinguishable.
- Timeline transitions are clear.
- The experience feels cohesive rather than like a collection of prototypes.

## Phase 9 — QA and release

Goals:
- Test the entire game repeatedly.
- Fix crashes, blockers, and save issues.
- Test Android exports and physical devices.
- Prepare the store assets and release builds.
- Produce a desktop build for later distribution.

Acceptance criteria:
- A fresh player can complete the game.
- Both endings work.
- Critical bugs are resolved.
- Android controls and app lifecycle are tested.
- Release and build instructions are documented.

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
- Save/load implementation.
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

- The five-room story is playable from beginning to end.
- Approximately 6–8 logical puzzles are implemented.
- The three timeline states are meaningful to gameplay.
- The story resolves through two distinct endings.
- Interactions, puzzle progression, and room transitions work reliably.
- Save/load preserves the intended progression.
- Android controls and UI are usable.
- The game has a consistent visual and audio identity.
- Critical gameplay and save bugs have been resolved.
- The C++ GDExtension builds reproducibly.
- The project remains understandable and maintainable.
- A new developer can follow the documented build and run instructions.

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
