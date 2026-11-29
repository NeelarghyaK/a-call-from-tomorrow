#pragma once
#include "interactable.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// The door that ends the game when used, by showing the ending pages.
// It is shut until `open_flag` is set, and shows `sealed_message`. Once open,
// it shows `locked_message` until `required_flag` is set as well, for when
// something is still left to do first.
class EndingTrigger : public Interactable {
    GDCLASS(EndingTrigger, Interactable)

private:
    String spot_name;
    String action_prompt;
    StringName required_flag;
    String locked_message;
    StringName open_flag;
    String sealed_message;
    String ending_text;

    Label *name_label = nullptr;
    Art *visual = nullptr;

    bool _is_ready() const;
    bool _is_open() const;
    void _update_visual(bool animate);

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_flag_set(const StringName &flag);

    void set_spot_name(const String &p_name);
    String get_spot_name() const;
    void set_action_prompt(const String &p_text);
    String get_action_prompt() const;
    void set_required_flag(const StringName &p_flag);
    StringName get_required_flag() const;
    void set_locked_message(const String &p_text);
    String get_locked_message() const;
    void set_open_flag(const StringName &p_flag);
    StringName get_open_flag() const;
    void set_sealed_message(const String &p_text);
    String get_sealed_message() const;
    void set_ending_text(const String &p_text);
    String get_ending_text() const;
};

} // namespace godot
