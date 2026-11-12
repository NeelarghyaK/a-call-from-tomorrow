#pragma once
#include <godot_cpp/variant/string.hpp>

namespace godot {

// The carry rule: the player can hold one item, and a held item shifts with
// them while everything else stays in its own time.
//
// All of it is stored in GameState, never in a room object, so it survives
// shifts and room changes for free. These helpers are the only code that
// knows which GameState keys are used.
namespace carry {

// Where an item is. Every item starts at HOME (its pickup spot).
extern const char *const STATE_HOME;
extern const char *const STATE_HELD;
extern const char *const STATE_USED;  // placed in a socket; gone for good

bool is_holding();
String held_item();  // item id, or empty
String held_name();  // display name, or empty

void hold(const String &item_id, const String &display_name);
void release();

String item_state(const String &item_id);
void set_item_state(const String &item_id, const String &state);

// Puts an item back at its home spot, taking it out of the player's hands
// if they hold it. Used when a room resets.
void reset_item(const String &item_id);

} // namespace carry
} // namespace godot
