#include "carry.h"
#include "game_state.h"

namespace godot {
namespace carry {

const char *const STATE_HOME = "home";
const char *const STATE_HELD = "held";
const char *const STATE_USED = "used";

static const char *const KEY_HELD_ITEM = "carried_item";
static const char *const KEY_HELD_NAME = "carried_name";

static StringName item_key(const String &item_id) {
    return StringName(String("item_") + item_id);
}

String held_item() {
    GameState *gs = GameState::get_singleton();
    return gs ? String(gs->get_value(KEY_HELD_ITEM, String())) : String();
}

String held_name() {
    GameState *gs = GameState::get_singleton();
    return gs ? String(gs->get_value(KEY_HELD_NAME, String())) : String();
}

bool is_holding() {
    return !held_item().is_empty();
}

void hold(const String &item_id, const String &display_name) {
    GameState *gs = GameState::get_singleton();
    if (!gs) return;
    // Name first: listeners react to the item key and then read the name.
    gs->set_value(KEY_HELD_NAME, display_name);
    gs->set_value(item_key(item_id), String(STATE_HELD));
    gs->set_value(KEY_HELD_ITEM, item_id);
}

void release() {
    GameState *gs = GameState::get_singleton();
    if (!gs) return;
    gs->set_value(KEY_HELD_NAME, String());
    gs->set_value(KEY_HELD_ITEM, String());
}

String item_state(const String &item_id) {
    GameState *gs = GameState::get_singleton();
    return gs ? String(gs->get_value(item_key(item_id), String(STATE_HOME))) : String(STATE_HOME);
}

void set_item_state(const String &item_id, const String &state) {
    GameState *gs = GameState::get_singleton();
    if (gs) gs->set_value(item_key(item_id), state);
}

void reset_item(const String &item_id) {
    GameState *gs = GameState::get_singleton();
    if (!gs) return;
    if (held_item() == item_id) release();
    gs->erase_value(item_key(item_id));
}

} // namespace carry
} // namespace godot
