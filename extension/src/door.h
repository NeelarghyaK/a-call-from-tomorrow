#pragma once
#include "interactable.h"
#include <godot_cpp/classes/polygon2d.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// Leads to another room. If required_flag is set, the door stays sealed
// until GameState has that flag (e.g. a puzzle in this room was solved).
class Door : public Interactable {
    GDCLASS(Door, Interactable)

private:
    StringName required_flag;
    String target_room;
    StringName spawn_point;
    String destination_name;
    String locked_message = "Sealed. Emergency lockdown is still active.";
    Art *door_visual = nullptr;

    bool _is_locked() const;
    void _update_visual(bool animate = false);

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_flag_set(const StringName &flag);

    void set_required_flag(const StringName &p_flag);
    StringName get_required_flag() const;
    void set_target_room(const String &p_path);
    String get_target_room() const;
    void set_spawn_point(const StringName &p_name);
    StringName get_spawn_point() const;
    void set_destination_name(const String &p_name);
    String get_destination_name() const;
    void set_locked_message(const String &p_message);
    String get_locked_message() const;
};

} // namespace godot
