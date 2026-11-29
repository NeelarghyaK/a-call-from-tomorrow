#pragma once
#include "pen.h"
#include <godot_cpp/classes/texture2d.hpp>

// The station and the ships in the story pictures. They are drawn as round,
// solid shapes lit from the upper left, with light from the planet below.
namespace godot {
namespace space_art {

static const Color AMBER(1.0f, 0.72f, 0.3f, 1.0f);
static const Color COLD(0.5f, 0.68f, 0.85f, 1.0f);
static const Color VIOLET(0.72f, 0.55f, 1.0f, 1.0f);
static const Color WARM_WHITE(1.0f, 0.96f, 0.88f, 1.0f);

const int LOST_CREW = 33;  // one window each on the lost ship

// A repeatable random number from 0 to 1.
float noise(int a, int b = 0);

// The colour of the light in each time.
Color era_color(int era);

// The soft round light used by glow(). It is only lent, for the length of one
// _draw(): call again with null at the end. Not a Ref: one that outlived the
// engine would crash the game as it closes.
void set_glow(Texture2D *texture);
void glow(const pen::Pen &p, float x, float y, float radius, const Color &col, float strength);

// The station, about 450 across and centred near its core. Two rings rock
// round the core. One has twelve marks, like a clock, that light up in turn.
// The Core Chamber is the room right below the core; `mom_window` lights only
// its window.
void draw_station(const pen::Pen &p, int era, float time, bool mom_window = false);

// A rocket flying to the right, about 75 long, with its engine on.
void draw_rocket(const pen::Pen &p, float time, const Color &hull, const Color &trim, const Color &window,
    const Color &rim, int windows);

// The lost ship, drifting with its engines off: the escape rocket, seen close
// up. `age` is seconds since it appeared; its windows light up one by one.
void draw_lost_ship(const pen::Pen &p, float time, float age);

} // namespace space_art
} // namespace godot
