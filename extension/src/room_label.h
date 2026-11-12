#pragma once
#include <godot_cpp/classes/label.hpp>

namespace godot {

// HUD line that shows the name of the room the player is in.
// The name is data on the room scene itself (metadata "display_name" on the
// room's root node); RoomManager announces it whenever the room changes.
class RoomLabel : public Label {
    GDCLASS(RoomLabel, Label)

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _on_room_changed(const String &room_name);
};

} // namespace godot
