#pragma once
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

// Global puzzle/progression flags. Lives in main.tscn (outside any room) so
// progress survives room unloads. Rooms query it on _ready() to restore state.
class GameState : public Node {
    GDCLASS(GameState, Node)

private:
    Dictionary flags;
    Dictionary values;

protected:
    static void _bind_methods();

public:
    void _enter_tree() override;
    void _exit_tree() override;

    void set_flag(const StringName &flag);
    bool has_flag(const StringName &flag) const;
    void clear_flag(const StringName &flag);
    void clear_flags();

    // Named values, for progression that is more than yes/no
    // (e.g. which route a selector was left on).
    void set_value(const StringName &key, const Variant &value);
    Variant get_value(const StringName &key, const Variant &fallback) const;
    bool has_value(const StringName &key) const;
    void erase_value(const StringName &key);

    static GameState *get_singleton();
};

} // namespace godot
