#pragma once
#include "temporal_object.h"

namespace godot {

// Shows or hides itself (and therefore its children) depending on the active
// timeline. Put the "intact" art under one TemporalVisual and the "ruined"
// art under another to make an object look different across timelines.
// Purely visual: it never affects gameplay state.
class TemporalVisual : public TemporalObject {
    GDCLASS(TemporalVisual, TemporalObject)

private:
    bool visible_in[TIMELINE_COUNT] = { true, true, true };

protected:
    static void _bind_methods();

public:
    void _on_timeline_changed(int timeline) override;

    void set_visible_in(int timeline, bool p_visible);
    bool get_visible_in(int timeline) const;
};

} // namespace godot
