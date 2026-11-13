#include "generator.h"
#include "game_state.h"
#include "log_display.h"
#include "timeline_controller.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void Generator::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &Generator::_on_timeline_changed);

    ClassDB::bind_method(D_METHOD("set_state_key", "key"), &Generator::set_state_key);
    ClassDB::bind_method(D_METHOD("get_state_key"), &Generator::get_state_key);
    ClassDB::bind_method(D_METHOD("set_required_value", "value"), &Generator::set_required_value);
    ClassDB::bind_method(D_METHOD("get_required_value"), &Generator::get_required_value);
    ClassDB::bind_method(D_METHOD("set_puzzle_id", "id"), &Generator::set_puzzle_id);
    ClassDB::bind_method(D_METHOD("get_puzzle_id"), &Generator::get_puzzle_id);
    ClassDB::bind_method(D_METHOD("set_fail_messages", "messages"), &Generator::set_fail_messages);
    ClassDB::bind_method(D_METHOD("get_fail_messages"), &Generator::get_fail_messages);

    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "state_key"), "set_state_key", "get_state_key");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "required_value"), "set_required_value", "get_required_value");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "puzzle_id"), "set_puzzle_id", "get_puzzle_id");
    ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "fail_messages"), "set_fail_messages", "get_fail_messages");
}

void Generator::_ready() {
    generator_visual = _find_art("GeneratorVisual");
    state_label = Object::cast_to<Label>(get_node_or_null("StateLabel"));

    if (state_key.is_empty() || puzzle_id.is_empty()) {
        UtilityFunctions::push_error("[Generator] state_key and puzzle_id must be set on ", get_name());
    }

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }
    _update_visual();
}

bool Generator::_is_running() const {
    GameState *gs = GameState::get_singleton();
    return gs && !puzzle_id.is_empty() && gs->has_flag(puzzle_id);
}

void Generator::interact() {
    GameState *gs = GameState::get_singleton();
    if (!gs) return;

    const String title = "GENERATOR";

    if (current_timeline == TIMELINE_PAST) {
        LogDisplay::present(title, "Running. The crew has locked its controls.");
        return;
    }
    if (current_timeline == TIMELINE_FUTURE) {
        LogDisplay::present(title, "Running hot. All of its power is going to the Core Chamber.");
        return;
    }
    if (_is_running()) {
        LogDisplay::present(title, "Running steadily.");
        return;
    }

    // Success or failure is only known once it has turned over.
    _begin_work("STARTING...", 1.5, generator_visual);
}

void Generator::_finish_work() {
    GameState *gs = GameState::get_singleton();
    if (!gs) return;

    const String title = "GENERATOR";
    const String route = gs->get_value(state_key, String());
    if (route == required_value) {
        UtilityFunctions::print("[Generator] Puzzle solved: ", puzzle_id);
        gs->set_flag(puzzle_id);
        _update_visual();
        LogDisplay::present(title, String("The generator starts and keeps running, through CABLE ")
            + route + String(".\nThe laboratory door has power, and slides open."));
        return;
    }

    String message = fail_messages.get(route, "It will not start.");
    LogDisplay::present(title, message);
}

String Generator::get_prompt_text() const {
    // String::utf8: the const char* constructor decodes as Latin-1 and mangles "—".
    switch (current_timeline) {
        case TIMELINE_PAST:   return String::utf8("Generator — Crew Controlled");
        case TIMELINE_FUTURE: return "Examine Generator";
        default:              break;
    }
    if (_is_running()) return String::utf8("Generator — Running");
    return "Start Generator";
}

void Generator::_on_timeline_changed(int timeline) {
    current_timeline = (Timeline)timeline;
    _update_visual();
}

void Generator::_update_visual() {
    // Running in the PAST (crew) and FUTURE (see its log); in the PRESENT it
    // runs only once the player has restored it.
    bool running = current_timeline != TIMELINE_PRESENT || _is_running();

    if (generator_visual) {
        generator_visual->set_on(running);
        generator_visual->set_color(running
            ? Color(0.0f, 0.8f, 0.4f, 1.0f)     // green — running
            : Color(0.4f, 0.4f, 0.4f, 1.0f));   // grey — offline
    }
    if (state_label) {
        state_label->set_text(running ? "GENERATOR: ONLINE" : "GENERATOR: OFFLINE");
    }
}

void Generator::set_state_key(const StringName &p_key) { state_key = p_key; }
StringName Generator::get_state_key() const { return state_key; }
void Generator::set_required_value(const String &p_value) { required_value = p_value; }
String Generator::get_required_value() const { return required_value; }
void Generator::set_puzzle_id(const StringName &p_id) { puzzle_id = p_id; }
StringName Generator::get_puzzle_id() const { return puzzle_id; }
void Generator::set_fail_messages(const Dictionary &p_messages) { fail_messages = p_messages; }
Dictionary Generator::get_fail_messages() const { return fail_messages; }
