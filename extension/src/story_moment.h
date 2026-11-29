#pragma once
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

// A piece of story that is shown by itself, once per game, so it cannot be
// missed. It is shown as soon as everything it waits for is true: the room is
// loaded, `required_flag` (if any) is set, and `timeline` (if not -1) is the
// current time. With neither set, it is shown on entering the room.
class StoryMoment : public Node {
    GDCLASS(StoryMoment, Node)

private:
    StringName moment_id;
    StringName required_flag;
    int timeline = -1;
    String text;

    void _queue_check();

protected:
    static void _bind_methods();

public:
    void _ready() override;

    void _check();
    void _on_flag_set(const StringName &flag);
    void _on_timeline_changed(int p_timeline);

    void set_moment_id(const StringName &p_id);
    StringName get_moment_id() const;
    void set_required_flag(const StringName &p_flag);
    StringName get_required_flag() const;
    void set_timeline(int p_timeline);
    int get_timeline() const;
    void set_text(const String &p_text);
    String get_text() const;
};

} // namespace godot
