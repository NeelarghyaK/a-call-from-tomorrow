#pragma once
#include "interactable.h"
#include "timeline.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/polygon2d.hpp>
#include <godot_cpp/variant/node_path.hpp>

namespace godot {

class SequencePuzzle;

// One step of a SequencePuzzle, as a physical object in the room.
// It only works in PRESENT: in PAST the crew still control it, in FUTURE it
// has no power. It owns no puzzle state; it submits its step_id to the puzzle
// and draws whatever the puzzle reports back.
class RelaySwitch : public Interactable {
    GDCLASS(RelaySwitch, Interactable)

private:
    String step_id;
    String display_name;
    NodePath puzzle_path;

    SequencePuzzle *puzzle = nullptr;
    Timeline current_timeline = TIMELINE_PRESENT;
    Art *relay_visual = nullptr;
    Label *name_label = nullptr;

    bool _is_active() const;
    void _update_visual();
    void _finish_work() override;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_timeline_changed(int timeline);
    void _on_puzzle_state_changed();

    void set_step_id(const String &p_id);
    String get_step_id() const;
    void set_display_name(const String &p_name);
    String get_display_name() const;
    void set_puzzle_path(const NodePath &p_path);
    NodePath get_puzzle_path() const;
};

} // namespace godot
