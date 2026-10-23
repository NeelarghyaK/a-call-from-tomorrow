#pragma once
#include <godot_cpp/classes/area2d.hpp>

namespace godot {

// Base class for any object the player can examine or activate.
// Subclasses override interact() and get_prompt_text().
class Interactable : public Area2D {
    GDCLASS(Interactable, Area2D)

protected:
    static void _bind_methods();

public:
    Interactable();
    ~Interactable();

    virtual void interact();
    virtual String get_prompt_text() const;
};

} // namespace godot
