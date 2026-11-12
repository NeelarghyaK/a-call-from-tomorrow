#pragma once
#include "interactable.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// An object that ends the game when used, by showing an ending card.
// Until `required_flag` is set in GameState it only shows `locked_message`.
class EndingTrigger : public Interactable {
    GDCLASS(EndingTrigger, Interactable)

private:
    String spot_name;
    String action_prompt;
    StringName required_flag;
    String locked_message;
    String ending_title;
    String ending_body;

    Label *name_label = nullptr;

    bool _is_ready() const;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void set_spot_name(const String &p_name);
    String get_spot_name() const;
    void set_action_prompt(const String &p_text);
    String get_action_prompt() const;
    void set_required_flag(const StringName &p_flag);
    StringName get_required_flag() const;
    void set_locked_message(const String &p_text);
    String get_locked_message() const;
    void set_ending_title(const String &p_text);
    String get_ending_title() const;
    void set_ending_body(const String &p_text);
    String get_ending_body() const;
};

} // namespace godot
