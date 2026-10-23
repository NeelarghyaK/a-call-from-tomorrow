#include "temporal_object.h"
#include "timeline_controller.h"
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

TemporalObject::TemporalObject() {}
TemporalObject::~TemporalObject() {}

void TemporalObject::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"),
        &TemporalObject::_on_timeline_changed);
}

void TemporalObject::_ready() {
    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        _on_timeline_changed(tc->get_timeline());
    }
}

void TemporalObject::_on_timeline_changed(int timeline) {
    // Base does nothing. Subclasses override to react.
}
