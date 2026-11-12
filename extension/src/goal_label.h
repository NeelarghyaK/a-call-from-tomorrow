#pragma once
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// HUD line that tells the player what the current room wants from them, and
// changes once they have done it. The text is data on the room scene
// (metadata on its root node):
//   goal       - shown until the room is finished
//   goal_flag  - the GameState flag that means "finished"
//   goal_done  - shown afterwards
class GoalLabel : public Label {
    GDCLASS(GoalLabel, Label)

private:
    void _refresh();

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _on_room_changed(const String &room_name);
    void _on_flag_set(const StringName &flag);
};

} // namespace godot
