#include "door.h"
#include <godot_cpp/classes/interval_tweener.hpp>
#include <godot_cpp/classes/property_tweener.hpp>
#include <godot_cpp/classes/tween.hpp>
#include "game_state.h"
#include "log_display.h"
#include "room_manager.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void Door::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_flag_set", "flag"), &Door::_on_flag_set);
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &Door::_on_timeline_changed);

    ClassDB::bind_method(D_METHOD("set_required_flag", "flag"), &Door::set_required_flag);
    ClassDB::bind_method(D_METHOD("get_required_flag"), &Door::get_required_flag);
    ClassDB::bind_method(D_METHOD("set_target_room", "path"), &Door::set_target_room);
    ClassDB::bind_method(D_METHOD("get_target_room"), &Door::get_target_room);
    ClassDB::bind_method(D_METHOD("set_spawn_point", "name"), &Door::set_spawn_point);
    ClassDB::bind_method(D_METHOD("get_spawn_point"), &Door::get_spawn_point);
    ClassDB::bind_method(D_METHOD("set_destination_name", "name"), &Door::set_destination_name);
    ClassDB::bind_method(D_METHOD("get_destination_name"), &Door::get_destination_name);

    ADD_SIGNAL(MethodInfo("unlocked"));
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "required_flag"), "set_required_flag", "get_required_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "target_room", PROPERTY_HINT_FILE, "*.tscn"),
        "set_target_room", "get_target_room");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "spawn_point"), "set_spawn_point", "get_spawn_point");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "destination_name"), "set_destination_name", "get_destination_name");

    ClassDB::bind_method(D_METHOD("set_block_flag", "flag"), &Door::set_block_flag);
    ClassDB::bind_method(D_METHOD("get_block_flag"), &Door::get_block_flag);
    ClassDB::bind_method(D_METHOD("set_block_message", "message"), &Door::set_block_message);
    ClassDB::bind_method(D_METHOD("get_block_message"), &Door::get_block_message);
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "block_flag"), "set_block_flag", "get_block_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "block_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_block_message", "get_block_message");

    ClassDB::bind_method(D_METHOD("set_locked_message", "message"), &Door::set_locked_message);
    ClassDB::bind_method(D_METHOD("get_locked_message"), &Door::get_locked_message);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "locked_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_locked_message", "get_locked_message");
}

void Door::_ready() {
    add_to_group("doors");
    door_visual = _find_art("DoorVisual");

    GameState *gs = GameState::get_singleton();
    if (gs) {
        gs->connect("flag_set", Callable(this, "_on_flag_set"));
    }
    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }
    _update_visual();
}

bool Door::_is_locked() const {
    if (required_flag.is_empty()) return false;
    GameState *gs = GameState::get_singleton();
    return !(gs && gs->has_flag(required_flag));
}

void Door::interact() {
    if (_is_locked()) {
        LogDisplay::present("DOOR", locked_message);
        return;
    }

    GameState *gs = GameState::get_singleton();
    if (gs && !block_flag.is_empty() && gs->has_flag(block_flag)) {
        LogDisplay::present("DOOR", block_message);
        return;
    }

    // A door may be placed before the room behind it exists.
    if (target_room.is_empty()) {
        LogDisplay::present("DOOR", "The way is open, but the section beyond is not accessible yet.");
        return;
    }

    RoomManager *rm = RoomManager::get_singleton();
    if (!rm) {
        UtilityFunctions::push_error("[Door] No RoomManager in scene; cannot travel to ", target_room);
        return;
    }
    rm->change_room(target_room, spawn_point);
}

String Door::get_prompt_text() const {
    if (_is_locked()) return String::utf8("Door — Locked");
    return "Enter " + destination_name;
}

void Door::_on_flag_set(const StringName &flag) {
    if (flag == required_flag) {
        _update_visual(true);
        emit_signal("unlocked");
    }
}

void Door::_on_timeline_changed(int timeline) {
    current_timeline = (Timeline)timeline;
    _update_visual();
}

void Door::_update_visual(bool animate) {
    // State is written out as well as coloured, so it never depends on colour alone.
    Label *name_label = Object::cast_to<Label>(get_node_or_null("NameLabel"));
    if (name_label) {
        name_label->set_text(destination_name.to_upper() + String(_is_locked() ? "\nLOCKED" : "\nOPEN"));
    }

    if (!door_visual) return;
    // Unlocking in front of the player slides the door open; a door that
    // is already unlocked when the room loads is simply drawn open.
    const bool open = !_is_locked();
    const float target = open ? 1.0f : 0.0f;
    if (open_tween.is_valid()) {
        open_tween->kill();
        open_tween.unref();
    }
    if (animate && target > door_visual->get_level()) {
        Ref<Tween> tween = create_tween();
        open_tween = tween;
        tween->set_trans(Tween::TRANS_SINE);
        tween->tween_interval(0.15);
        tween->tween_property(door_visual, NodePath("level"), target, 0.9);
    } else {
        door_visual->set_level(target);
    }
    if (!open) {
        door_visual->set_color(Color(0.6f, 0.15f, 0.15f, 1.0f));  // red — sealed
    } else {
        door_visual->set_color(Color(0.0f, 0.8f, 0.8f, 1.0f));    // cyan — open
    }
}

void Door::set_required_flag(const StringName &p_flag) { required_flag = p_flag; }
StringName Door::get_required_flag() const { return required_flag; }
void Door::set_target_room(const String &p_path) { target_room = p_path; }
String Door::get_target_room() const { return target_room; }
void Door::set_spawn_point(const StringName &p_name) { spawn_point = p_name; }
StringName Door::get_spawn_point() const { return spawn_point; }
void Door::set_destination_name(const String &p_name) { destination_name = p_name; }
String Door::get_destination_name() const { return destination_name; }
void Door::set_block_flag(const StringName &p_flag) { block_flag = p_flag; }
StringName Door::get_block_flag() const { return block_flag; }
void Door::set_block_message(const String &p_message) { block_message = p_message; }
String Door::get_block_message() const { return block_message; }
void Door::set_locked_message(const String &p_message) { locked_message = p_message; }
String Door::get_locked_message() const { return locked_message; }
