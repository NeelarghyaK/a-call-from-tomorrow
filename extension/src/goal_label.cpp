#include "goal_label.h"
#include "game_state.h"
#include "room_manager.h"
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void GoalLabel::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_room_changed", "room_name"), &GoalLabel::_on_room_changed);
    ClassDB::bind_method(D_METHOD("_on_flag_set", "flag"), &GoalLabel::_on_flag_set);
}

void GoalLabel::_ready() {
    if (RoomManager *rm = RoomManager::get_singleton()) {
        rm->connect("room_changed", Callable(this, "_on_room_changed"));
    }
    if (GameState *gs = GameState::get_singleton()) {
        gs->connect("flag_set", Callable(this, "_on_flag_set"));
    }
    _refresh();
}

void GoalLabel::_on_room_changed(const String &room_name) {
    _refresh();
}

void GoalLabel::_on_flag_set(const StringName &flag) {
    _refresh();
}

void GoalLabel::_refresh() {
    RoomManager *rm = RoomManager::get_singleton();
    GameState *gs = GameState::get_singleton();
    if (!rm || !gs) {
        set_text(String());
        return;
    }

    const String goal = rm->get_room_meta("goal");
    const String goal_flag = rm->get_room_meta("goal_flag");
    const String goal_done = rm->get_room_meta("goal_done");

    bool done = !goal_flag.is_empty() && gs->has_flag(StringName(goal_flag));
    set_text(done ? goal_done : goal);
}
