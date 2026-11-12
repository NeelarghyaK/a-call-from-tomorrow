#pragma once
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/variant/node_path.hpp>

namespace godot {

class Player;

// Owns the currently loaded room (its single child) and swaps it on request.
// Rooms never reference each other's nodes: a door only names a scene path
// and a spawn marker inside that scene.
class RoomManager : public Node2D {
    GDCLASS(RoomManager, Node2D)

private:
    NodePath player_path;
    Player *player = nullptr;
    Node *current_room = nullptr;
    bool transition_pending = false;

    void _perform_room_change(const String &scene_path, const StringName &spawn_name);

protected:
    static void _bind_methods();

public:
    void _enter_tree() override;
    void _exit_tree() override;
    void _ready() override;

    void change_room(const String &scene_path, const StringName &spawn_name);

    void set_player_path(const NodePath &p_path);
    NodePath get_player_path() const;

    static RoomManager *get_singleton();
};

} // namespace godot
