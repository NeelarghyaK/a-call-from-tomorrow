#pragma once
#include "interactable.h"
#include "timeline.h"

namespace godot {

// A readable terminal. Its text is content, not logic: each instance sets a
// title and body per timeline state in the Inspector (stored in the room's
// .tscn), and the terminal shows whichever matches the active timeline.
class Terminal : public Interactable {
    GDCLASS(Terminal, Interactable)

private:
    Timeline current_timeline = TIMELINE_PRESENT;
    String log_titles[TIMELINE_COUNT];
    String log_bodies[TIMELINE_COUNT];
    String prompts[TIMELINE_COUNT];  // empty = use the default prompt
    String display_name;             // shown on the NameLabel child, if any

protected:
    static void _bind_methods();

public:
    Terminal();
    ~Terminal();

    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_timeline_changed(int timeline);

    // Indexed by Timeline; one setter/getter pair backs three properties each.
    void set_log_title(int timeline, const String &text);
    String get_log_title(int timeline) const;
    void set_log_body(int timeline, const String &text);
    String get_log_body(int timeline) const;
    void set_display_name(const String &p_name);
    String get_display_name() const;
    void set_prompt(int timeline, const String &text);
    String get_prompt(int timeline) const;
};

} // namespace godot
