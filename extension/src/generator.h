#pragma once
#include "interactable.h"
#include "timeline.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/polygon2d.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// Can be started only in the PRESENT, and only if the GameState value at
// `state_key` equals `required_value` (e.g. power is routed through a conduit
// that still exists). Success sets `puzzle_id` in GameState. A wrong value
// shows the matching entry from `fail_messages`, so each failure tells the
// player something specific rather than just "no".
class Generator : public Interactable {
    GDCLASS(Generator, Interactable)

private:
    StringName state_key;
    String required_value;
    StringName puzzle_id;
    Dictionary fail_messages;  // state value (String) -> message (String)

    Timeline current_timeline = TIMELINE_PRESENT;
    Art *generator_visual = nullptr;
    Label *state_label = nullptr;

    bool _is_running() const;
    void _update_visual();
    void _finish_work() override;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_timeline_changed(int timeline);

    void set_state_key(const StringName &p_key);
    StringName get_state_key() const;
    void set_required_value(const String &p_value);
    String get_required_value() const;
    void set_puzzle_id(const StringName &p_id);
    StringName get_puzzle_id() const;
    void set_fail_messages(const Dictionary &p_messages);
    Dictionary get_fail_messages() const;
};

} // namespace godot
