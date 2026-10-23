#pragma once
#include "interactable.h"
#include "timeline.h"

namespace godot {

class Terminal : public Interactable {
    GDCLASS(Terminal, Interactable)

private:
    Timeline current_timeline = TIMELINE_PRESENT;

protected:
    static void _bind_methods();

public:
    Terminal();
    ~Terminal();

    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;

    void _on_timeline_changed(int timeline);
};

} // namespace godot
