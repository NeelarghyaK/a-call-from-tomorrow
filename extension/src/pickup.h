#pragma once
#include "interactable.h"
#include "timeline.h"
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// A place where one carryable item can be found (a desk, a case, a locker).
// The item only exists here in the times marked "available"; in the other
// times the spot just describes what is there instead. Taking the item makes
// the player carry it (see carry.h). It can be put back, but only here and
// only in a time where it belongs.
// Taking it empties the spot from that time onward, never earlier: a time
// before the item's own keeps describing the spot as it always was.
class Pickup : public Interactable {
    GDCLASS(Pickup, Interactable)

private:
    String item_id;
    String display_name;   // the item, e.g. "Keycard"
    String spot_name;      // the place, e.g. "Desk"
    StringName required_flag;  // if set, the item cannot be taken until GameState has it
    String locked_message;
    String taken_message;  // shown at the empty spot once the item has been used up

    bool available_in[TIMELINE_COUNT] = { false, false, false };
    String absent_message[TIMELINE_COUNT];

    Timeline current_timeline = TIMELINE_PRESENT;
    Art *spot_visual = nullptr;
    CanvasItem *item_visual = nullptr;
    Label *name_label = nullptr;

    bool _is_here() const;    // item belongs to the current time
    int _home_time() const;   // the time the item is found in
    bool _is_locked() const;
    void _update_visual();

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_timeline_changed(int timeline);
    void _on_state_changed(const StringName &key);

    void set_item_id(const String &p_id);
    String get_item_id() const;
    void set_display_name(const String &p_name);
    String get_display_name() const;
    void set_spot_name(const String &p_name);
    String get_spot_name() const;
    void set_required_flag(const StringName &p_flag);
    StringName get_required_flag() const;
    void set_locked_message(const String &p_message);
    String get_locked_message() const;
    void set_taken_message(const String &p_message);
    String get_taken_message() const;

    void set_available_in(int timeline, bool p_available);
    bool get_available_in(int timeline) const;
    void set_absent_message(int timeline, const String &p_message);
    String get_absent_message(int timeline) const;
};

} // namespace godot
