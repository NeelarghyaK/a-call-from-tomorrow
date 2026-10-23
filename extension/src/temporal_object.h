#pragma once
#include <godot_cpp/classes/node2d.hpp>
#include "timeline.h"

namespace godot {

// Base class for scene objects that change appearance or state when the
// timeline switches. Subclasses override _on_timeline_changed.
// Examples: a wall that only exists in the Past, a door sealed in the Future.
class TemporalObject : public Node2D {
    GDCLASS(TemporalObject, Node2D)

protected:
    static void _bind_methods();

public:
    TemporalObject();
    ~TemporalObject();

    void _ready() override;
    virtual void _on_timeline_changed(int timeline);
};

} // namespace godot
