#include "relay_switch.h"
#include "log_display.h"
#include "sequence_puzzle.h"
#include "timeline_controller.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void RelaySwitch::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &RelaySwitch::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("_on_puzzle_state_changed"), &RelaySwitch::_on_puzzle_state_changed);

    ClassDB::bind_method(D_METHOD("set_step_id", "id"), &RelaySwitch::set_step_id);
    ClassDB::bind_method(D_METHOD("get_step_id"), &RelaySwitch::get_step_id);
    ClassDB::bind_method(D_METHOD("set_display_name", "name"), &RelaySwitch::set_display_name);
    ClassDB::bind_method(D_METHOD("get_display_name"), &RelaySwitch::get_display_name);
    ClassDB::bind_method(D_METHOD("set_puzzle_path", "path"), &RelaySwitch::set_puzzle_path);
    ClassDB::bind_method(D_METHOD("get_puzzle_path"), &RelaySwitch::get_puzzle_path);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "step_id"), "set_step_id", "get_step_id");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "display_name"), "set_display_name", "get_display_name");
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "puzzle_path", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "SequencePuzzle"),
        "set_puzzle_path", "get_puzzle_path");
}

void RelaySwitch::_ready() {
    relay_visual = _find_art("RelayVisual");
    name_label = Object::cast_to<Label>(get_node_or_null("NameLabel"));

    puzzle = Object::cast_to<SequencePuzzle>(get_node_or_null(puzzle_path));
    if (puzzle) {
        puzzle->connect("state_changed", Callable(this, "_on_puzzle_state_changed"));
    } else {
        UtilityFunctions::push_error("[RelaySwitch] puzzle_path on ", get_name(),
            " does not point to a SequencePuzzle.");
    }

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }

    _update_visual();
}

bool RelaySwitch::_is_active() const {
    return puzzle && puzzle->is_step_active(step_id);
}

void RelaySwitch::interact() {
    if (!puzzle) return;

    const String title = display_name + String(" SWITCH");

    // What is done in the Present never reaches back into the Past.
    if (current_timeline == TIMELINE_PAST) {
        LogDisplay::present(title, "Under crew control in Year 2089. It will not respond to you.");
        return;
    }
    if (puzzle->is_solved()) {
        LogDisplay::present(title, "On. The door is unlocked.");
        return;
    }
    if (current_timeline == TIMELINE_FUTURE) {
        LogDisplay::present(title, "No power. The switch is dead.");
        return;
    }

    _begin_work("SWITCHING...", 0.45, relay_visual);
}

void RelaySwitch::_finish_work() {
    if (!puzzle) return;
    const String title = display_name + String(" SWITCH");

    switch (puzzle->submit(step_id)) {
        case SequencePuzzle::RESULT_ACCEPTED:
            LogDisplay::present(title, "Switched on.  (" + String::num_int64(puzzle->get_progress())
                + String(" of ") + String::num_int64(puzzle->get_step_count()) + String(")"));
            break;
        case SequencePuzzle::RESULT_SOLVED:
            LogDisplay::present(title, "Switched on. All three are on.\n"
                "The door to Power and Maintenance unlocks.");
            break;
        case SequencePuzzle::RESULT_REJECTED:
            LogDisplay::present(title, "Wrong order. All three switches have turned off.\n"
                "They must be turned on in the right order.");
            break;
        case SequencePuzzle::RESULT_ALREADY_ACTIVE:
            LogDisplay::present(title, "Already on. The others are still off.");
            break;
    }
}

String RelaySwitch::get_prompt_text() const {
    // String::utf8: the const char* constructor decodes as Latin-1 and mangles "—".
    // (godot-cpp's String + "literal" is ambiguous, hence the explicit String(...)s.)
    const String label = display_name + String::utf8(" Switch — ");
    if (current_timeline == TIMELINE_PAST) return label + String("In Use");
    if (puzzle && puzzle->is_solved()) return label + String("All On");
    if (current_timeline == TIMELINE_FUTURE) return label + String("No Power");
    if (_is_active()) return label + String("On");
    return "Turn On " + display_name + String(" Switch");
}

void RelaySwitch::_on_timeline_changed(int timeline) {
    current_timeline = (Timeline)timeline;
    _update_visual();
}

void RelaySwitch::_on_puzzle_state_changed() {
    _update_visual();
}

void RelaySwitch::_update_visual() {
    if (name_label) {
        String state;
        if (current_timeline == TIMELINE_PAST) {
            state = "IN USE";
        } else if (puzzle && puzzle->is_solved()) {
            state = "ON";
        } else if (current_timeline == TIMELINE_FUTURE) {
            state = "NO POWER";
        } else {
            state = _is_active() ? "ON" : "OFF";
        }
        name_label->set_text(display_name + String(": ") + state);
    }

    if (!relay_visual) return;

    if (current_timeline == TIMELINE_PAST) {
        relay_visual->set_color(Color(0.85f, 0.6f, 0.15f, 1.0f));  // amber — crew controlled
    } else if (puzzle && puzzle->is_solved()) {
        relay_visual->set_color(Color(0.0f, 0.8f, 0.4f, 1.0f));    // green — synchronised
    } else if (current_timeline == TIMELINE_FUTURE) {
        relay_visual->set_color(Color(0.18f, 0.16f, 0.22f, 1.0f)); // near black — dead
    } else if (_is_active()) {
        relay_visual->set_color(Color(0.0f, 0.85f, 0.85f, 1.0f));  // cyan — online
    } else {
        relay_visual->set_color(Color(0.45f, 0.45f, 0.5f, 1.0f));  // grey — idle
    }
}

void RelaySwitch::set_step_id(const String &p_id) { step_id = p_id; }
String RelaySwitch::get_step_id() const { return step_id; }
void RelaySwitch::set_display_name(const String &p_name) { display_name = p_name; }
String RelaySwitch::get_display_name() const { return display_name; }
void RelaySwitch::set_puzzle_path(const NodePath &p_path) { puzzle_path = p_path; }
NodePath RelaySwitch::get_puzzle_path() const { return puzzle_path; }
