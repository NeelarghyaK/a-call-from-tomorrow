#include "terminal.h"
#include "timeline_controller.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

Terminal::Terminal() : current_timeline(TIMELINE_PRESENT) {}
Terminal::~Terminal() {}

void Terminal::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"),
        &Terminal::_on_timeline_changed);
}

void Terminal::_ready() {
    // TimelineController._enter_tree() runs before this node's _ready(),
    // so the singleton is guaranteed to exist by the time we arrive here.
    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }
}

void Terminal::interact() {
    switch (current_timeline) {
        case TIMELINE_PAST:
            UtilityFunctions::print("[Terminal / PAST] Meridian Research Log — Day 1. "
                "All systems nominal. Temporal calibration begins tomorrow.");
            break;
        case TIMELINE_PRESENT:
            UtilityFunctions::print("[Terminal / PRESENT] SYSTEM FAULT -- Lockdown engaged. "
                "Emergency access panel is offline. May be functional in an earlier temporal state.");
            break;
        case TIMELINE_FUTURE:
            UtilityFunctions::print("[Terminal / FUTURE] ... static ... ... only echoes remain ...");
            break;
        default:
            break;
    }
}

String Terminal::get_prompt_text() const {
    switch (current_timeline) {
        case TIMELINE_PAST:    return "Read Research Log";
        case TIMELINE_PRESENT: return "Read Error Report";
        case TIMELINE_FUTURE:  return "Examine Terminal";
        default:               return "Examine Terminal";
    }
}

void Terminal::_on_timeline_changed(int timeline) {
    current_timeline = (Timeline)timeline;
}
