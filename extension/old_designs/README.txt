The station, rockets and lost ship as they were before the "Time Engine"
design. Nothing here is built or exported.

To go back to them:
  1. Close Godot.
  2. If story_scene.cpp or story_scene.h in ../src has changed since, keep a
     copy, because the next step replaces those changes.
  3. Copy story_scene.cpp and story_scene.h from here into ../src.
  4. Delete space_art.cpp and space_art.h from ../src, unless something else
     now uses them.
  5. Build the extension again.

The heartbeat sound is separate. To turn it off, delete radio.wav and
radio.wav.import from assets/audio. There is no need to build anything.
