#include "shift_tint.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/property_tweener.hpp>
#include <godot_cpp/classes/tween.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void ShiftTint::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &ShiftTint::_on_timeline_changed);

    ClassDB::bind_method(D_METHOD("set_fade_seconds", "seconds"), &ShiftTint::set_fade_seconds);
    ClassDB::bind_method(D_METHOD("get_fade_seconds"), &ShiftTint::get_fade_seconds);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "fade_seconds"), "set_fade_seconds", "get_fade_seconds");
}

Color ShiftTint::tint_for(Timeline timeline) {
    switch (timeline) {
        case TIMELINE_PAST:   return Color(1.0f, 0.84f, 0.64f, 1.0f);  // red-shifted
        case TIMELINE_FUTURE: return Color(0.78f, 0.74f, 1.0f, 1.0f);  // blue-shifted
        default:              return Color(0.86f, 0.95f, 1.0f, 1.0f);  // cold
    }
}

void ShiftTint::_ready() {
    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        set_color(tint_for((Timeline)tc->get_timeline()));
    }
}

void ShiftTint::_on_timeline_changed(int timeline) {
    // A Tween animates a property over time without any per-frame code here.
    Ref<Tween> tween = create_tween();
    tween->tween_property(this, NodePath("color"), tint_for((Timeline)timeline), fade_seconds);
}

void ShiftTint::set_fade_seconds(double p_seconds) { fade_seconds = p_seconds; }
double ShiftTint::get_fade_seconds() const { return fade_seconds; }
