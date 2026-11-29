#pragma once
#include "interactable.h"
#include "timeline.h"
#include <godot_cpp/classes/polygon2d.hpp>
#include <godot_cpp/classes/tween.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// Leads to another room. If required_flag is set, the door stays sealed
// until GameState has that flag (e.g. a puzzle in this room was solved).
// Once unlocked, a door is open in every time: it opens in whichever time
// it was unlocked in, and stays open in the other two.
class Door : public Interactable {
    GDCLASS(Door, Interactable)

private:
    StringName required_flag;
    String target_room;
    StringName spawn_point;
    String destination_name;
    String locked_message = "Sealed. Emergency lockdown is still active.";
    // Once this flag is set, the player may not leave this way any more.
    StringName block_flag;
    String block_message;
    Art *door_visual = nullptr;
    Timeline current_timeline = TIMELINE_PRESENT;
    Ref<Tween> open_tween;

    bool _is_locked() const;
    void _update_visual(bool animate = false);

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_flag_set(const StringName &flag);
    void _on_timeline_changed(int timeline);

    void set_required_flag(const StringName &p_flag);
    StringName get_required_flag() const;
    void set_target_room(const String &p_path);
    String get_target_room() const;
    void set_spawn_point(const StringName &p_name);
    StringName get_spawn_point() const;
    void set_destination_name(const String &p_name);
    String get_destination_name() const;
    void set_block_flag(const StringName &p_flag);
    StringName get_block_flag() const;
    void set_block_message(const String &p_message);
    String get_block_message() const;
    void set_locked_message(const String &p_message);
    String get_locked_message() const;
};

} // namespace godot
