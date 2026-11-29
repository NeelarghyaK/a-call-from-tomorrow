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
    // Rebuilds the current room from its scene file and puts the player at the spawn.
    void reload_room(const StringName &spawn_name);

    // The current room's display name: metadata "display_name" on its root node.
    String get_room_name() const;
    // The scene file the current room was loaded from.
    String get_room_path() const;
    // Any other text stored as metadata on the room's root; empty if absent.
    String get_room_meta(const StringName &key) const;

    void set_player_path(const NodePath &p_path);
    NodePath get_player_path() const;

    static RoomManager *get_singleton();
};

} // namespace godot
