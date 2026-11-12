#include "temporal_visual.h"
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

static bool is_valid_timeline(int timeline) {
    return timeline >= 0 && timeline < (int)TIMELINE_COUNT;
}

void TemporalVisual::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_visible_in", "timeline", "visible"), &TemporalVisual::set_visible_in);
    ClassDB::bind_method(D_METHOD("get_visible_in", "timeline"), &TemporalVisual::get_visible_in);

    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "visible_in_past"),
        "set_visible_in", "get_visible_in", TIMELINE_PAST);
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "visible_in_present"),
        "set_visible_in", "get_visible_in", TIMELINE_PRESENT);
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "visible_in_future"),
        "set_visible_in", "get_visible_in", TIMELINE_FUTURE);
}

void TemporalVisual::_on_timeline_changed(int timeline) {
    if (is_valid_timeline(timeline)) {
        set_visible(visible_in[timeline]);
    }
}

void TemporalVisual::set_visible_in(int timeline, bool p_visible) {
    if (is_valid_timeline(timeline)) visible_in[timeline] = p_visible;
}

bool TemporalVisual::get_visible_in(int timeline) const {
    return is_valid_timeline(timeline) ? visible_in[timeline] : false;
}
