#include "access_panel.h"
#include "timeline_controller.h"
#include "game_state.h"
#include "log_display.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

AccessPanel::AccessPanel() : current_timeline(TIMELINE_PRESENT), is_solved(false), panel_visual(nullptr) {}
AccessPanel::~AccessPanel() {}

void AccessPanel::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &AccessPanel::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("get_is_solved"), &AccessPanel::get_is_solved);
    ClassDB::bind_method(D_METHOD("set_puzzle_id", "id"), &AccessPanel::set_puzzle_id);
    ClassDB::bind_method(D_METHOD("get_puzzle_id"), &AccessPanel::get_puzzle_id);
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "puzzle_id"), "set_puzzle_id", "get_puzzle_id");
    ADD_SIGNAL(MethodInfo("puzzle_solved"));
}

void AccessPanel::_ready() {
    panel_visual = get_node<Polygon2D>("PanelVisual");

    // The room is re-instantiated on every visit, so restore from global state.
    GameState *gs = GameState::get_singleton();
    if (gs && gs->has_flag(puzzle_id)) {
        is_solved = true;
    }

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }

    _update_visual();
}

void AccessPanel::interact() {
    if (is_solved) {
        LogDisplay::present("ACCESS PANEL", "Lockdown already disabled.");
        return;
    }

    switch (current_timeline) {
        case TIMELINE_PAST:
            UtilityFunctions::print("[AccessPanel] Puzzle solved: ", puzzle_id);
            LogDisplay::present("ACCESS PANEL",
                "Emergency lockdown disabled.\nDoor to the Operations Hub unsealed.");
            is_solved = true;
            if (GameState *gs = GameState::get_singleton()) {
                gs->set_flag(puzzle_id);
            }
            _update_visual();
            emit_signal("puzzle_solved");
            break;
        case TIMELINE_PRESENT:
            LogDisplay::present("ACCESS PANEL",
                "System offline.\nThis panel was functional before the incident. "
                "Try an earlier temporal state.");
            break;
        case TIMELINE_FUTURE:
            LogDisplay::present("ACCESS PANEL", "Panel destroyed beyond recovery.");
            break;
        default:
            break;
    }
}

String AccessPanel::get_prompt_text() const {
    // String::utf8: the const char* constructor decodes as Latin-1 and mangles "—".
    if (is_solved) return String::utf8("Panel — Lockdown Disabled");

    switch (current_timeline) {
        case TIMELINE_PAST:    return "Disable Lockdown";
        case TIMELINE_PRESENT: return String::utf8("Panel — Offline");
        case TIMELINE_FUTURE:  return String::utf8("Panel — Destroyed");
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

void AccessPanel::set_puzzle_id(const StringName &p_id) { puzzle_id = p_id; }
StringName AccessPanel::get_puzzle_id() const { return puzzle_id; }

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
