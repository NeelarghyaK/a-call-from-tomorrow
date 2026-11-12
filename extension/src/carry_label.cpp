#include "carry_label.h"
#include "carry.h"
#include "game_state.h"
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void CarryLabel::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_value_changed", "key"), &CarryLabel::_on_value_changed);
}

void CarryLabel::_ready() {
    GameState *gs = GameState::get_singleton();
    if (gs) {
        gs->connect("value_changed", Callable(this, "_on_value_changed"));
    }
    _refresh();
}

void CarryLabel::_on_value_changed(const StringName &key) {
    _refresh();
}

void CarryLabel::_refresh() {
    if (!carry::is_holding()) {
        hide();
        return;
    }
    set_text(String("Carrying: ") + carry::held_name().to_upper());
    show();
}
