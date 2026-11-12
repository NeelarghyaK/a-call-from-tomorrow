#include "room_label.h"
#include "room_manager.h"
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void RoomLabel::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_room_changed", "room_name"), &RoomLabel::_on_room_changed);
}

void RoomLabel::_ready() {
    // RoomManager registers itself in _enter_tree(), so it exists by now even
    // though its own _ready() (which announces the first room) runs later.
    RoomManager *rm = RoomManager::get_singleton();
    if (rm) {
        rm->connect("room_changed", Callable(this, "_on_room_changed"));
        _on_room_changed(rm->get_room_name());
    }
}

void RoomLabel::_on_room_changed(const String &room_name) {
    set_text(room_name.to_upper());
}
