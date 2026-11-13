#pragma once
#include "interactable.h"
#include "timeline.h"
#include <godot_cpp/classes/polygon2d.hpp>

namespace godot {

// First puzzle object. Only usable in PAST; hints at this in PRESENT/FUTURE.
// Visual color reflects timeline state so the player gets immediate feedback.
class AccessPanel : public Interactable {
    GDCLASS(AccessPanel, Interactable)

private:
    Timeline current_timeline = TIMELINE_PRESENT;
    bool is_solved = false;
    StringName puzzle_id = "room01_lockdown";
    Art *panel_visual = nullptr;

    void _update_visual();
    void _finish_work() override;

protected:
    static void _bind_methods();

public:
    AccessPanel();
    ~AccessPanel();

    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_timeline_changed(int timeline);
    bool get_is_solved() const;
    void set_puzzle_id(const StringName &p_id);
    StringName get_puzzle_id() const;
};

} // namespace godot
