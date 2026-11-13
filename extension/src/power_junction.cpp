#include "power_junction.h"
#include "game_state.h"
#include "log_display.h"
#include "timeline_controller.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void PowerJunction::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &PowerJunction::_on_timeline_changed);

    ClassDB::bind_method(D_METHOD("set_state_key", "key"), &PowerJunction::set_state_key);
    ClassDB::bind_method(D_METHOD("get_state_key"), &PowerJunction::get_state_key);
    ClassDB::bind_method(D_METHOD("set_lock_flag", "flag"), &PowerJunction::set_lock_flag);
    ClassDB::bind_method(D_METHOD("get_lock_flag"), &PowerJunction::get_lock_flag);
    ClassDB::bind_method(D_METHOD("set_options", "options"), &PowerJunction::set_options);
    ClassDB::bind_method(D_METHOD("get_options"), &PowerJunction::get_options);

    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "state_key"), "set_state_key", "get_state_key");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "lock_flag"), "set_lock_flag", "get_lock_flag");
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "options"), "set_options", "get_options");
}

void PowerJunction::_enter_tree() {
    if (state_key.is_empty() || options.is_empty()) {
        UtilityFunctions::push_error("[PowerJunction] state_key and options must be set on ", get_name());
        return;
    }
    // Publish the starting route before any sibling's _ready() runs, so other
    // objects (the generator) never see an unset value.
    GameState *gs = GameState::get_singleton();
    if (gs && !gs->has_value(state_key)) {
        gs->set_value(state_key, options[0]);
    }
}

void PowerJunction::_ready() {
    _find_art("JunctionVisual");
    state_label = Object::cast_to<Label>(get_node_or_null("StateLabel"));

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }
    _update_label();
}

String PowerJunction::_current_option() const {
    GameState *gs = GameState::get_singleton();
    String fallback = options.is_empty() ? String() : options[0];
    return gs ? String(gs->get_value(state_key, fallback)) : fallback;
}

void PowerJunction::interact() {
    GameState *gs = GameState::get_singleton();
    if (!gs || options.is_empty()) return;

    const String title = "CABLE SELECTOR";
    const String setting = String("It points at CABLE ") + _current_option() + String(".");

    if (current_timeline == TIMELINE_PRESENT) {
        LogDisplay::present(title, String("The selector is rusted stuck. It cannot be moved.\n") + setting);
        return;
    }
    if (current_timeline == TIMELINE_FUTURE) {
        LogDisplay::present(title, String("Melted into a single lump of metal.\n") + setting);
        return;
    }
    if (!lock_flag.is_empty() && gs->has_flag(lock_flag)) {
        LogDisplay::present(title, String("Better left alone. The present depends on this setting.\n") + setting);
        return;
    }

    int64_t index = options.find(_current_option());
    String next = options[(index + 1) % options.size()];
    gs->set_value(state_key, next);
    _update_label();
    LogDisplay::present(title, String("The selector moves freely.\nThe power will now go through CABLE ")
        + next + String("."));
}

String PowerJunction::get_prompt_text() const {
    if (current_timeline == TIMELINE_PAST) return "Move Cable Selector";
    // String::utf8: the const char* constructor decodes as Latin-1 and mangles "—".
    return String::utf8("Cable Selector — Stuck");
}

void PowerJunction::_on_timeline_changed(int timeline) {
    current_timeline = (Timeline)timeline;
}

void PowerJunction::_update_label() {
    if (state_label) {
        state_label->set_text(String("CABLE: ") + _current_option());
    }
}

void PowerJunction::set_state_key(const StringName &p_key) { state_key = p_key; }
StringName PowerJunction::get_state_key() const { return state_key; }
void PowerJunction::set_lock_flag(const StringName &p_flag) { lock_flag = p_flag; }
StringName PowerJunction::get_lock_flag() const { return lock_flag; }
void PowerJunction::set_options(const PackedStringArray &p_options) { options = p_options; }
PackedStringArray PowerJunction::get_options() const { return options; }
