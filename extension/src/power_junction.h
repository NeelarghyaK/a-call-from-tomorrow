#pragma once
#include "interactable.h"
#include "timeline.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// A route selector that can only be moved in the PAST. The chosen route is
// stored in GameState under `state_key`, so it is still set that way in the
// PRESENT and FUTURE: an explicit "past action -> later consequence" rule.
// Once `lock_flag` is set in GameState the selector refuses to move, so a
// solved puzzle cannot be un-solved by going back.
class PowerJunction : public Interactable {
    GDCLASS(PowerJunction, Interactable)

private:
    StringName state_key;
    StringName lock_flag;
    PackedStringArray options;

    Timeline current_timeline = TIMELINE_PRESENT;
    Label *state_label = nullptr;

    String _current_option() const;
    void _update_label();

protected:
    static void _bind_methods();

public:
    void _enter_tree() override;
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_timeline_changed(int timeline);

    void set_state_key(const StringName &p_key);
    StringName get_state_key() const;
    void set_lock_flag(const StringName &p_flag);
    StringName get_lock_flag() const;
    void set_options(const PackedStringArray &p_options);
    PackedStringArray get_options() const;
};

} // namespace godot
