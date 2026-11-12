#pragma once
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// Put one of these in a room to limit how many times the player may shift
// there. Entering the room always starts it fresh, in the Present, with a
// full budget. Trying to shift with none left snaps the room back to that
// fresh state (the room resets, never the game).
//
// Once `final_flag` is set in GameState the room is finished: nothing resets
// any more, and the next shift the player attempts is the ending instead.
class ShiftLimit : public Node {
    GDCLASS(ShiftLimit, Node)

private:
    int budget = 6;
    StringName final_flag;
    StringName reset_spawn;
    // Everything this room's puzzle writes to GameState, so a reset can undo it.
    PackedStringArray reset_flags;
    PackedStringArray reset_items;

    String zero_hint = "No shifts left. Shift again to snap the room back.";
    String final_hint;
    String reset_title;
    String reset_message;
    String ending_title;
    String ending_body;

    bool armed = false;  // final_flag is set: the next shift is the ending

    void _clear_state();
    void _arm();

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _exit_tree() override;

    void _begin();
    void _on_flag_set(const StringName &flag);
    void _on_shift_refused();

    void set_budget(int p_budget);
    int get_budget() const;
    void set_final_flag(const StringName &p_flag);
    StringName get_final_flag() const;
    void set_reset_spawn(const StringName &p_spawn);
    StringName get_reset_spawn() const;
    void set_reset_flags(const PackedStringArray &p_flags);
    PackedStringArray get_reset_flags() const;
    void set_reset_items(const PackedStringArray &p_items);
    PackedStringArray get_reset_items() const;
    void set_zero_hint(const String &p_text);
    String get_zero_hint() const;
    void set_final_hint(const String &p_text);
    String get_final_hint() const;
    void set_reset_title(const String &p_text);
    String get_reset_title() const;
    void set_reset_message(const String &p_text);
    String get_reset_message() const;
    void set_ending_title(const String &p_text);
    String get_ending_title() const;
    void set_ending_body(const String &p_text);
    String get_ending_body() const;
};

} // namespace godot
