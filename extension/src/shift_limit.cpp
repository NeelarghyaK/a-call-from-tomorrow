#include "shift_limit.h"
#include "carry.h"
#include "game_state.h"
#include "log_display.h"
#include "room_manager.h"
#include "story_card.h"
#include "timeline.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

// TimelineController::get_singleton() assumes the controller exists, which is
// not true while the whole game is being torn down.
static TimelineController *controller_or_null() {
    if (!Engine::get_singleton()->has_singleton("TimelineController")) return nullptr;
    return TimelineController::get_singleton();
}

void ShiftLimit::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_begin"), &ShiftLimit::_begin);
    ClassDB::bind_method(D_METHOD("_on_flag_set", "flag"), &ShiftLimit::_on_flag_set);
    ClassDB::bind_method(D_METHOD("_on_shift_refused"), &ShiftLimit::_on_shift_refused);

    ClassDB::bind_method(D_METHOD("set_budget", "budget"), &ShiftLimit::set_budget);
    ClassDB::bind_method(D_METHOD("get_budget"), &ShiftLimit::get_budget);
    ClassDB::bind_method(D_METHOD("set_final_flag", "flag"), &ShiftLimit::set_final_flag);
    ClassDB::bind_method(D_METHOD("get_final_flag"), &ShiftLimit::get_final_flag);
    ClassDB::bind_method(D_METHOD("set_reset_spawn", "spawn"), &ShiftLimit::set_reset_spawn);
    ClassDB::bind_method(D_METHOD("get_reset_spawn"), &ShiftLimit::get_reset_spawn);
    ClassDB::bind_method(D_METHOD("set_reset_flags", "flags"), &ShiftLimit::set_reset_flags);
    ClassDB::bind_method(D_METHOD("get_reset_flags"), &ShiftLimit::get_reset_flags);
    ClassDB::bind_method(D_METHOD("set_reset_items", "items"), &ShiftLimit::set_reset_items);
    ClassDB::bind_method(D_METHOD("get_reset_items"), &ShiftLimit::get_reset_items);
    ClassDB::bind_method(D_METHOD("set_zero_hint", "text"), &ShiftLimit::set_zero_hint);
    ClassDB::bind_method(D_METHOD("get_zero_hint"), &ShiftLimit::get_zero_hint);
    ClassDB::bind_method(D_METHOD("set_final_hint", "text"), &ShiftLimit::set_final_hint);
    ClassDB::bind_method(D_METHOD("get_final_hint"), &ShiftLimit::get_final_hint);
    ClassDB::bind_method(D_METHOD("set_reset_title", "text"), &ShiftLimit::set_reset_title);
    ClassDB::bind_method(D_METHOD("get_reset_title"), &ShiftLimit::get_reset_title);
    ClassDB::bind_method(D_METHOD("set_reset_message", "text"), &ShiftLimit::set_reset_message);
    ClassDB::bind_method(D_METHOD("get_reset_message"), &ShiftLimit::get_reset_message);
    ClassDB::bind_method(D_METHOD("set_ending_title", "text"), &ShiftLimit::set_ending_title);
    ClassDB::bind_method(D_METHOD("get_ending_title"), &ShiftLimit::get_ending_title);
    ClassDB::bind_method(D_METHOD("set_ending_body", "text"), &ShiftLimit::set_ending_body);
    ClassDB::bind_method(D_METHOD("get_ending_body"), &ShiftLimit::get_ending_body);

    ADD_PROPERTY(PropertyInfo(Variant::INT, "budget"), "set_budget", "get_budget");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "final_flag"), "set_final_flag", "get_final_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "reset_spawn"), "set_reset_spawn", "get_reset_spawn");
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "reset_flags"), "set_reset_flags", "get_reset_flags");
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "reset_items"), "set_reset_items", "get_reset_items");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "zero_hint"), "set_zero_hint", "get_zero_hint");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "final_hint"), "set_final_hint", "get_final_hint");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "reset_title"), "set_reset_title", "get_reset_title");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "reset_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_reset_message", "get_reset_message");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ending_title"), "set_ending_title", "get_ending_title");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ending_body", PROPERTY_HINT_MULTILINE_TEXT),
        "set_ending_body", "get_ending_body");
}

void ShiftLimit::_ready() {
    if (TimelineController *tc = controller_or_null()) {
        tc->connect("shift_refused", Callable(this, "_on_shift_refused"));
    }
    if (GameState *gs = GameState::get_singleton()) {
        gs->connect("flag_set", Callable(this, "_on_flag_set"));
    }
    // Deferred so every object in the room has finished its own _ready()
    // (and connected to timeline_changed) before we move the timeline.
    call_deferred("_begin");
}

void ShiftLimit::_exit_tree() {
    // Leaving the room lifts the limit for the rest of the station.
    if (TimelineController *tc = controller_or_null()) {
        tc->set_shift_budget(-1, String());
    }
}

void ShiftLimit::_begin() {
    TimelineController *tc = controller_or_null();
    GameState *gs = GameState::get_singleton();
    if (!tc || !gs) return;

    if (!final_flag.is_empty() && gs->has_flag(final_flag)) {
        _arm();
        return;
    }
    // Always start fresh, so walking out and back in cannot refill the
    // budget while keeping half-finished progress.
    _clear_state();
    tc->set_timeline(TIMELINE_PRESENT);
    tc->set_shift_budget(budget, zero_hint);
}

void ShiftLimit::_clear_state() {
    GameState *gs = GameState::get_singleton();
    if (!gs) return;
    for (int64_t i = 0; i < reset_flags.size(); i++) {
        gs->clear_flag(StringName(reset_flags[i]));
    }
    for (int64_t i = 0; i < reset_items.size(); i++) {
        carry::reset_item(reset_items[i]);
    }
}

void ShiftLimit::_arm() {
    armed = true;
    if (TimelineController *tc = controller_or_null()) {
        tc->set_shift_budget(0, final_hint);
    }
}

void ShiftLimit::_on_flag_set(const StringName &flag) {
    if (!final_flag.is_empty() && flag == final_flag) {
        _arm();
    }
}

void ShiftLimit::_on_shift_refused() {
    if (armed) {
        if (StoryCard *card = StoryCard::get_singleton()) {
            card->show_ending(ending_title, ending_body);
        }
        return;
    }

    // Out of shifts: snap the room back to how it was on entry.
    _clear_state();
    if (TimelineController *tc = controller_or_null()) {
        tc->set_timeline(TIMELINE_PRESENT);
    }
    if (RoomManager *rm = RoomManager::get_singleton()) {
        rm->reload_room(reset_spawn);
    }
    LogDisplay::present(reset_title, reset_message);
}

void ShiftLimit::set_budget(int p_budget) { budget = p_budget; }
int ShiftLimit::get_budget() const { return budget; }
void ShiftLimit::set_final_flag(const StringName &p_flag) { final_flag = p_flag; }
StringName ShiftLimit::get_final_flag() const { return final_flag; }
void ShiftLimit::set_reset_spawn(const StringName &p_spawn) { reset_spawn = p_spawn; }
StringName ShiftLimit::get_reset_spawn() const { return reset_spawn; }
void ShiftLimit::set_reset_flags(const PackedStringArray &p_flags) { reset_flags = p_flags; }
PackedStringArray ShiftLimit::get_reset_flags() const { return reset_flags; }
void ShiftLimit::set_reset_items(const PackedStringArray &p_items) { reset_items = p_items; }
PackedStringArray ShiftLimit::get_reset_items() const { return reset_items; }
void ShiftLimit::set_zero_hint(const String &p_text) { zero_hint = p_text; }
String ShiftLimit::get_zero_hint() const { return zero_hint; }
void ShiftLimit::set_final_hint(const String &p_text) { final_hint = p_text; }
String ShiftLimit::get_final_hint() const { return final_hint; }
void ShiftLimit::set_reset_title(const String &p_text) { reset_title = p_text; }
String ShiftLimit::get_reset_title() const { return reset_title; }
void ShiftLimit::set_reset_message(const String &p_text) { reset_message = p_text; }
String ShiftLimit::get_reset_message() const { return reset_message; }
void ShiftLimit::set_ending_title(const String &p_text) { ending_title = p_text; }
String ShiftLimit::get_ending_title() const { return ending_title; }
void ShiftLimit::set_ending_body(const String &p_text) { ending_body = p_text; }
String ShiftLimit::get_ending_body() const { return ending_body; }
