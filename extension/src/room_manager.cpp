#include "room_manager.h"
#include "player.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void RoomManager::_bind_methods() {
    ClassDB::bind_method(D_METHOD("change_room", "scene_path", "spawn_name"), &RoomManager::change_room);
    ClassDB::bind_method(D_METHOD("reload_room", "spawn_name"), &RoomManager::reload_room);
    ClassDB::bind_method(D_METHOD("get_room_name"), &RoomManager::get_room_name);
    ClassDB::bind_method(D_METHOD("get_room_path"), &RoomManager::get_room_path);
    ClassDB::bind_method(D_METHOD("get_room_meta", "key"), &RoomManager::get_room_meta);
    ADD_SIGNAL(MethodInfo("room_changed", PropertyInfo(Variant::STRING, "room_name")));
    ClassDB::bind_method(D_METHOD("_perform_room_change", "scene_path", "spawn_name"),
        &RoomManager::_perform_room_change);

    ClassDB::bind_method(D_METHOD("set_player_path", "path"), &RoomManager::set_player_path);
    ClassDB::bind_method(D_METHOD("get_player_path"), &RoomManager::get_player_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "player_path"), "set_player_path", "get_player_path");
}

void RoomManager::_enter_tree() {
    Engine::get_singleton()->register_singleton("RoomManager", this);
}

void RoomManager::_exit_tree() {
    if (Engine::get_singleton()->has_singleton("RoomManager")) {
        Engine::get_singleton()->unregister_singleton("RoomManager");
    }
}

void RoomManager::_ready() {
    player = Object::cast_to<Player>(get_node_or_null(player_path));
    if (!player) {
        UtilityFunctions::push_error("[RoomManager] player_path does not point to a Player.");
    }
    if (get_child_count() > 0) {
        current_room = get_child(0);
    }
    emit_signal("room_changed", get_room_name());
}

void RoomManager::change_room(const String &scene_path, const StringName &spawn_name) {
    if (transition_pending) return;
    transition_pending = true;
    // Deferred: this is usually called from inside an interact() on a node
    // that belongs to the room we are about to free.
    call_deferred("_perform_room_change", scene_path, spawn_name);
}

String RoomManager::get_room_name() const {
    if (!current_room) return String();
    return current_room->get_meta("display_name", String());
}

String RoomManager::get_room_path() const {
    return current_room ? current_room->get_scene_file_path() : String();
}

String RoomManager::get_room_meta(const StringName &key) const {
    if (!current_room) return String();
    return current_room->get_meta(key, String());
}

void RoomManager::reload_room(const StringName &spawn_name) {
    if (!current_room) return;
    change_room(current_room->get_scene_file_path(), spawn_name);
}

void RoomManager::_perform_room_change(const String &scene_path, const StringName &spawn_name) {
    transition_pending = false;

    Ref<PackedScene> scene = ResourceLoader::get_singleton()->load(scene_path);
    if (scene.is_null()) {
        UtilityFunctions::push_error("[RoomManager] Could not load room scene: ", scene_path);
        return;
    }
    Node *new_room = scene->instantiate();
    if (!new_room) {
        UtilityFunctions::push_error("[RoomManager] Could not instantiate room: ", scene_path);
        return;
    }

    if (player) {
        player->clear_interaction();
    }
    if (current_room) {
        remove_child(current_room);
        current_room->queue_free();
    }
    add_child(new_room);
    current_room = new_room;

    Node2D *spawn = Object::cast_to<Node2D>(new_room->get_node_or_null(NodePath(String(spawn_name))));
    if (!spawn) {
        UtilityFunctions::push_error("[RoomManager] Spawn point '", spawn_name, "' not found in ", scene_path);
    } else if (player) {
        player->set_global_position(spawn->get_global_position());
    }

    emit_signal("room_changed", get_room_name());
    UtilityFunctions::print("[RoomManager] Entered ", scene_path);
}

void RoomManager::set_player_path(const NodePath &p_path) {
    player_path = p_path;
}

NodePath RoomManager::get_player_path() const {
    return player_path;
}

RoomManager *RoomManager::get_singleton() {
    Engine *engine = Engine::get_singleton();
    if (!engine->has_singleton("RoomManager")) return nullptr;
    return Object::cast_to<RoomManager>(engine->get_singleton("RoomManager"));
}
