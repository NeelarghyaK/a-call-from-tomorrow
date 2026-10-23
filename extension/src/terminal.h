#pragma once
#include "interactable.h"

namespace godot {

class Terminal : public Interactable {
    GDCLASS(Terminal, Interactable)

protected:
    static void _bind_methods();

public:
    Terminal();
    ~Terminal();

    void interact() override;
    String get_prompt_text() const override;
};

} // namespace godot
