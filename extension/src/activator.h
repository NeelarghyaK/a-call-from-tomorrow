#pragma once
#include "interactable.h"
#include "timeline.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/polygon2d.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// A machine that switches on once everything it needs is in place.
// "Everything it needs" is a list of GameState flags (`required_flags`),
// typically set by ItemSockets. While something is missing it says what,
// using the entry of `missing_messages` at the same index. When nothing is
// missing it sets `puzzle_id` and shows its success text.
class Activator : public Interactable {
    GDCLASS(Activator, Interactable)

private:
    String display_name;
    StringName puzzle_id;
    PackedStringArray required_flags;
    PackedStringArray missing_messages;
    String success_title;
    String success_body;
    String done_body;

    // Optional: once it is on, the machine can be used one more time. That
    // sets `followup_flag` and shows `followup_card` on the story card.
    StringName followup_flag;
    String followup_prompt;
    String followup_caption;
    String followup_card;

    bool active_in[TIMELINE_COUNT] = { false, false, false };
    String inactive_message[TIMELINE_COUNT];

    Timeline current_timeline = TIMELINE_PRESENT;
    Art *machine_visual = nullptr;
    Label *name_label = nullptr;

    bool _is_done() const;
    bool _has_followup() const;
    void _update_visual();
    void _finish_work() override;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_timeline_changed(int timeline);

    void set_display_name(const String &p_name);
    String get_display_name() const;
    void set_puzzle_id(const StringName &p_id);
    StringName get_puzzle_id() const;
    void set_required_flags(const PackedStringArray &p_flags);
    PackedStringArray get_required_flags() const;
    void set_missing_messages(const PackedStringArray &p_messages);
    PackedStringArray get_missing_messages() const;
    void set_success_title(const String &p_text);
    String get_success_title() const;
    void set_success_body(const String &p_text);
    String get_success_body() const;
    void set_done_body(const String &p_text);
    String get_done_body() const;

    void set_followup_flag(const StringName &p_value);
    StringName get_followup_flag() const;
    void set_followup_prompt(const String &p_value);
    String get_followup_prompt() const;
    void set_followup_caption(const String &p_value);
    String get_followup_caption() const;
    void set_followup_card(const String &p_value);
    String get_followup_card() const;

    void set_active_in(int timeline, bool p_active);
    bool get_active_in(int timeline) const;
    void set_inactive_message(int timeline, const String &p_message);
    String get_inactive_message(int timeline) const;
};

} // namespace godot
