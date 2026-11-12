#include "timeline_controller.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const char *TIMELINE_NAMES[] = { "PAST", "PRESENT", "FUTURE" };

// HUD text colour per time. The name is always written out as well, so the
// colour reinforces the state rather than being the only way to read it.
static Color timeline_label_color(Timeline timeline) {
    switch (timeline) {
        case TIMELINE_PAST:   return Color(1.0f, 0.72f, 0.3f, 1.0f);   // amber — red-shifted
        case TIMELINE_FUTURE: return Color(0.72f, 0.62f, 1.0f, 1.0f);  // violet — blue-shifted
        default:              return Color(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

TimelineController::TimelineController() : current_timeline(TIMELINE_PRESENT), timeline_label(nullptr) {}
TimelineController::~TimelineController() {}

void TimelineController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_timeline"), &TimelineController::get_timeline);
    ClassDB::bind_method(D_METHOD("set_timeline", "timeline"), &TimelineController::set_timeline);
    ClassDB::bind_method(D_METHOD("shift"), &TimelineController::shift);

    ClassDB::bind_method(D_METHOD("set_shift_cooldown", "seconds"), &TimelineController::set_shift_cooldown);
    ClassDB::bind_method(D_METHOD("get_shift_cooldown"), &TimelineController::get_shift_cooldown);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "shift_cooldown"), "set_shift_cooldown", "get_shift_cooldown");

    ADD_SIGNAL(MethodInfo("timeline_changed",
        PropertyInfo(Variant::INT, "timeline")));
}

void TimelineController::_enter_tree() {
    // Register early (top-down) so other nodes can find us during their _ready().
    Engine::get_singleton()->register_singleton("TimelineController", this);
}

void TimelineController::_exit_tree() {
    if (Engine::get_singleton()->has_singleton("TimelineController")) {
        Engine::get_singleton()->unregister_singleton("TimelineController");
    }
}

void TimelineController::_ready() {
    timeline_label = get_node<Label>("TimelineLabel");
    _update_label();
    UtilityFunctions::print("[TimelineController] Ready. Active timeline: PRESENT");
}

void TimelineController::_process(double delta) {
    if (cooldown_remaining > 0.0) {
        cooldown_remaining -= delta;
    }
    if (cooldown_remaining <= 0.0 && Input::get_singleton()->is_action_just_pressed("shift")) {
        shift();
        cooldown_remaining = shift_cooldown;
    }
}

int TimelineController::get_timeline() const {
    return (int)current_timeline;
}

void TimelineController::set_timeline(int p_timeline) {
    if (p_timeline < 0 || p_timeline >= (int)TIMELINE_COUNT) {
        UtilityFunctions::push_error("[TimelineController] Invalid timeline: ", p_timeline);
        return;
    }
    Timeline t = (Timeline)p_timeline;
    if (t == current_timeline) return;
    current_timeline = t;
    _update_label();
    emit_signal("timeline_changed", (int)current_timeline);
    UtilityFunctions::print("[TimelineController] Shift -> ", String(TIMELINE_NAMES[(int)current_timeline]));
}

void TimelineController::shift() {
    set_timeline(((int)current_timeline + 1) % (int)TIMELINE_COUNT);
}

void TimelineController::_update_label() {
    if (!timeline_label) return;
    timeline_label->set_text(String(TIMELINE_NAMES[(int)current_timeline]));
    timeline_label->add_theme_color_override("font_color", timeline_label_color(current_timeline));
}

void TimelineController::set_shift_cooldown(double p_seconds) { shift_cooldown = p_seconds; }
double TimelineController::get_shift_cooldown() const { return shift_cooldown; }

TimelineController *TimelineController::get_singleton() {
    Object *obj = Engine::get_singleton()->get_singleton("TimelineController");
    return Object::cast_to<TimelineController>(obj);
}
