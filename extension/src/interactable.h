#pragma once
#include "art.h"
#include <godot_cpp/classes/area2d.hpp>

namespace godot {

// Base class for any object the player can examine or activate.
// Subclasses override interact() and get_prompt_text().
class Interactable : public Area2D {
    GDCLASS(Interactable, Area2D)

private:
    String art;  // picture name; empty keeps the one set in the object's scene

protected:
    static void _bind_methods();

    // Returns the child Art node called `node_name` (or null), after giving
    // it this object's own picture if one was chosen for it.
    Art *_find_art(const String &node_name);

    // Shows a "working" bar over this object for `seconds`, then calls
    // _finish_work(). Use it when an interaction changes the world, so the
    // change is something the player watches happen.
    void _begin_work(const String &caption, double seconds, Art *picture = nullptr);
    virtual void _finish_work();

public:
    Interactable();
    ~Interactable();

    virtual void interact();
    virtual String get_prompt_text() const;

    // Shows or hides the child node named "Highlight", if the scene has one.
    // The Player turns it on for the object it would currently interact with.
    void set_highlighted(bool p_on);

    void _work_done();

    void set_art(const String &p_art);
    String get_art() const;
};

} // namespace godot
