#include "game_state.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void GameState::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_flag", "flag"), &GameState::set_flag);
    ClassDB::bind_method(D_METHOD("has_flag", "flag"), &GameState::has_flag);
    ClassDB::bind_method(D_METHOD("clear_flags"), &GameState::clear_flags);

    ClassDB::bind_method(D_METHOD("set_value", "key", "value"), &GameState::set_value);
    ClassDB::bind_method(D_METHOD("get_value", "key", "fallback"), &GameState::get_value);
    ClassDB::bind_method(D_METHOD("has_value", "key"), &GameState::has_value);
    ClassDB::bind_method(D_METHOD("erase_value", "key"), &GameState::erase_value);
    ClassDB::bind_method(D_METHOD("clear_flag", "flag"), &GameState::clear_flag);

    ADD_SIGNAL(MethodInfo("flag_set", PropertyInfo(Variant::STRING_NAME, "flag")));
    ADD_SIGNAL(MethodInfo("value_changed", PropertyInfo(Variant::STRING_NAME, "key")));
}

void GameState::_enter_tree() {
    Engine::get_singleton()->register_singleton("GameState", this);
}

void GameState::_exit_tree() {
    if (Engine::get_singleton()->has_singleton("GameState")) {
        Engine::get_singleton()->unregister_singleton("GameState");
    }
}

void GameState::set_flag(const StringName &flag) {
    if (flags.has(flag)) return;
    flags[flag] = true;
    UtilityFunctions::print("[GameState] Flag set: ", flag);
    emit_signal("flag_set", flag);
}

bool GameState::has_flag(const StringName &flag) const {
    return flags.has(flag);
}

void GameState::set_value(const StringName &key, const Variant &value) {
    if (values.has(key) && values[key] == value) return;
    values[key] = value;
    UtilityFunctions::print("[GameState] ", key, " = ", value);
    emit_signal("value_changed", key);
}

Variant GameState::get_value(const StringName &key, const Variant &fallback) const {
    return values.get(key, fallback);
}

bool GameState::has_value(const StringName &key) const {
    return values.has(key);
}

void GameState::erase_value(const StringName &key) {
    if (!values.has(key)) return;
    values.erase(key);
    emit_signal("value_changed", key);
}

// Only for a room that resets itself. Normal progress is never un-set.
void GameState::clear_flag(const StringName &flag) {
    if (!flags.has(flag)) return;
    flags.erase(flag);
    UtilityFunctions::print("[GameState] Flag cleared: ", flag);
}

void GameState::clear_flags() {
    values.clear();
    flags.clear();
    UtilityFunctions::print("[GameState] All flags cleared.");
}

GameState *GameState::get_singleton() {
    Engine *engine = Engine::get_singleton();
    if (!engine->has_singleton("GameState")) return nullptr;
    return Object::cast_to<GameState>(engine->get_singleton("GameState"));
}
