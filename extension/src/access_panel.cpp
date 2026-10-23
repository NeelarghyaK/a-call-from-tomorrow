#include "access_panel.h"
#include "timeline_controller.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

AccessPanel::AccessPanel() : current_timeline(TIMELINE_PRESENT), is_solved(false), panel_visual(nullptr) {}
AccessPanel::~AccessPanel() {}

void AccessPanel::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &AccessPanel::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("get_is_solved"), &AccessPanel::get_is_solved);
    ADD_SIGNAL(MethodInfo("puzzle_solved"));
}

void AccessPanel::_ready() {
    panel_visual = get_node<Polygon2D>("PanelVisual");

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }

    _update_visual();
}

void AccessPanel::interact() {
    if (is_solved) {
        UtilityFunctions::print("[AccessPanel] Lockdown already disabled.");
        return;
    }

    switch (current_timeline) {
        case TIMELINE_PAST:
            UtilityFunctions::print("[AccessPanel / PAST] Emergency lockdown disabled. "
                "Route to the Research Lab is now accessible.");
            is_solved = true;
            _update_visual();
            emit_signal("puzzle_solved");
            break;
        case TIMELINE_PRESENT:
            UtilityFunctions::print("[AccessPanel / PRESENT] System offline. "
                "Panel was functional before the incident. Try an earlier temporal state.");
            break;
        case TIMELINE_FUTURE:
            UtilityFunctions::print("[AccessPanel / FUTURE] Panel destroyed beyond recovery.");
            break;
        default:
            break;
    }
}

String AccessPanel::get_prompt_text() const {
    if (is_solved) return "Panel — Lockdown Disabled";

    switch (current_timeline) {
        case TIMELINE_PAST:    return "Disable Lockdown";
        case TIMELINE_PRESENT: return "Panel — Offline";
        case TIMELINE_FUTURE:  return "Panel — Destroyed";
        default:               return "Panel";
    }
}

void AccessPanel::_on_timeline_changed(int timeline) {
    current_timeline = (Timeline)timeline;
    _update_visual();
}

bool AccessPanel::get_is_solved() const {
    return is_solved;
}

void AccessPanel::_update_visual() {
    if (!panel_visual) return;

    if (is_solved) {
        panel_visual->set_color(Color(0.0f, 0.8f, 0.4f, 1.0f));  // green — active/solved
        return;
    }

    switch (current_timeline) {
        case TIMELINE_PAST:
            panel_visual->set_color(Color(0.0f, 0.8f, 0.4f, 1.0f));  // green — functional
            break;
        case TIMELINE_PRESENT:
            panel_visual->set_color(Color(0.4f, 0.4f, 0.4f, 1.0f));  // grey — offline
            break;
        case TIMELINE_FUTURE:
            panel_visual->set_color(Color(0.5f, 0.1f, 0.1f, 1.0f));  // dark red — destroyed
            break;
        default:
            break;
    }
}
