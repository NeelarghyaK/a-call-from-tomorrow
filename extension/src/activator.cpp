#include "activator.h"
#include "game_state.h"
#include "log_display.h"
#include "story_card.h"
#include "timeline_controller.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static bool is_valid_timeline(int timeline) {
    return timeline >= 0 && timeline < (int)TIMELINE_COUNT;
}

void Activator::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &Activator::_on_timeline_changed);

    ClassDB::bind_method(D_METHOD("set_display_name", "name"), &Activator::set_display_name);
    ClassDB::bind_method(D_METHOD("get_display_name"), &Activator::get_display_name);
    ClassDB::bind_method(D_METHOD("set_puzzle_id", "id"), &Activator::set_puzzle_id);
    ClassDB::bind_method(D_METHOD("get_puzzle_id"), &Activator::get_puzzle_id);
    ClassDB::bind_method(D_METHOD("set_required_flags", "flags"), &Activator::set_required_flags);
    ClassDB::bind_method(D_METHOD("get_required_flags"), &Activator::get_required_flags);
    ClassDB::bind_method(D_METHOD("set_missing_messages", "messages"), &Activator::set_missing_messages);
    ClassDB::bind_method(D_METHOD("get_missing_messages"), &Activator::get_missing_messages);
    ClassDB::bind_method(D_METHOD("set_success_title", "text"), &Activator::set_success_title);
    ClassDB::bind_method(D_METHOD("get_success_title"), &Activator::get_success_title);
    ClassDB::bind_method(D_METHOD("set_success_body", "text"), &Activator::set_success_body);
    ClassDB::bind_method(D_METHOD("get_success_body"), &Activator::get_success_body);
    ClassDB::bind_method(D_METHOD("set_done_body", "text"), &Activator::set_done_body);
    ClassDB::bind_method(D_METHOD("get_done_body"), &Activator::get_done_body);
    ClassDB::bind_method(D_METHOD("set_followup_flag", "value"), &Activator::set_followup_flag);
    ClassDB::bind_method(D_METHOD("get_followup_flag"), &Activator::get_followup_flag);
    ClassDB::bind_method(D_METHOD("set_followup_prompt", "value"), &Activator::set_followup_prompt);
    ClassDB::bind_method(D_METHOD("get_followup_prompt"), &Activator::get_followup_prompt);
    ClassDB::bind_method(D_METHOD("set_followup_caption", "value"), &Activator::set_followup_caption);
    ClassDB::bind_method(D_METHOD("get_followup_caption"), &Activator::get_followup_caption);
    ClassDB::bind_method(D_METHOD("set_followup_card", "value"), &Activator::set_followup_card);
    ClassDB::bind_method(D_METHOD("get_followup_card"), &Activator::get_followup_card);
    ClassDB::bind_method(D_METHOD("set_active_in", "timeline", "active"), &Activator::set_active_in);
    ClassDB::bind_method(D_METHOD("get_active_in", "timeline"), &Activator::get_active_in);
    ClassDB::bind_method(D_METHOD("set_inactive_message", "timeline", "message"), &Activator::set_inactive_message);
    ClassDB::bind_method(D_METHOD("get_inactive_message", "timeline"), &Activator::get_inactive_message);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "display_name"), "set_display_name", "get_display_name");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "puzzle_id"), "set_puzzle_id", "get_puzzle_id");
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "required_flags"),
        "set_required_flags", "get_required_flags");
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "missing_messages"),
        "set_missing_messages", "get_missing_messages");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "success_title"), "set_success_title", "get_success_title");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "success_body", PROPERTY_HINT_MULTILINE_TEXT),
        "set_success_body", "get_success_body");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "done_body", PROPERTY_HINT_MULTILINE_TEXT),
        "set_done_body", "get_done_body");

    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "followup_flag"), "set_followup_flag", "get_followup_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "followup_prompt"), "set_followup_prompt", "get_followup_prompt");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "followup_caption"), "set_followup_caption", "get_followup_caption");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "followup_card", PROPERTY_HINT_MULTILINE_TEXT), "set_followup_card", "get_followup_card");

    ADD_GROUP("Past", "past_");
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "past_active"), "set_active_in", "get_active_in", TIMELINE_PAST);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "past_inactive_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_inactive_message", "get_inactive_message", TIMELINE_PAST);
    ADD_GROUP("Present", "present_");
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "present_active"), "set_active_in", "get_active_in", TIMELINE_PRESENT);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "present_inactive_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_inactive_message", "get_inactive_message", TIMELINE_PRESENT);
    ADD_GROUP("Future", "future_");
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "future_active"), "set_active_in", "get_active_in", TIMELINE_FUTURE);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "future_inactive_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_inactive_message", "get_inactive_message", TIMELINE_FUTURE);
}

void Activator::_ready() {
    machine_visual = _find_art("MachineVisual");
    name_label = Object::cast_to<Label>(get_node_or_null("NameLabel"));
    if (name_label) {
        name_label->set_text(display_name.to_upper());
    }
    if (puzzle_id.is_empty()) {
        UtilityFunctions::push_error("[Activator] puzzle_id is not set on ", get_name());
    }

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }
    _update_visual();
}

bool Activator::_is_done() const {
    GameState *gs = GameState::get_singleton();
    return gs && !puzzle_id.is_empty() && gs->has_flag(puzzle_id);
}

bool Activator::_has_followup() const {
    GameState *gs = GameState::get_singleton();
    return gs && _is_done() && !followup_flag.is_empty() && !gs->has_flag(followup_flag);
}

void Activator::interact() {
    GameState *gs = GameState::get_singleton();
    if (!gs) return;

    const String title = display_name.to_upper();

    if (!active_in[current_timeline]) {
        LogDisplay::present(title, inactive_message[current_timeline]);
        return;
    }
    if (_has_followup()) {
        _begin_work(followup_caption, 2.0, machine_visual);
        return;
    }
    if (_is_done()) {
        LogDisplay::present(title, done_body);
        return;
    }

    String missing;
    for (int64_t i = 0; i < required_flags.size(); i++) {
        if (gs->has_flag(StringName(required_flags[i]))) continue;
        String reason = i < missing_messages.size() ? missing_messages[i] : String("Something is missing.");
        missing += String("\n") + reason;
    }
    if (!missing.is_empty()) {
        LogDisplay::present(title, String("Offline.") + missing);
        return;
    }

    _begin_work("POWERING UP...", 1.6, machine_visual);
}

void Activator::_finish_work() {
    GameState *gs = GameState::get_singleton();
    if (!gs) return;
    if (_has_followup()) {
        gs->set_flag(followup_flag);
        if (StoryCard *card = StoryCard::get_singleton()) {
            card->show_pages(followup_card, false);
        }
        return;
    }
    const String title = display_name.to_upper();
    UtilityFunctions::print("[Activator] Puzzle solved: ", puzzle_id);
    gs->set_flag(puzzle_id);
    _update_visual();
    LogDisplay::present(success_title.is_empty() ? title : success_title, success_body);
}

String Activator::get_prompt_text() const {
    // String::utf8: the const char* constructor decodes as Latin-1 and mangles "—".
    if (!active_in[current_timeline]) return String("Examine ") + display_name;
    if (_has_followup()) return followup_prompt;
    if (_is_done()) return display_name + String::utf8(" — Online");
    return String("Activate ") + display_name;
}

void Activator::_on_timeline_changed(int timeline) {
    current_timeline = (Timeline)timeline;
    _update_visual();
}

void Activator::_update_visual() {
    if (!machine_visual) return;
    bool online = _is_done() && active_in[current_timeline];
    machine_visual->set_on(online);
    machine_visual->set_color(online
        ? Color(0.0f, 0.8f, 0.4f, 1.0f)     // green — online
        : Color(0.4f, 0.4f, 0.4f, 1.0f));   // grey — offline
}

void Activator::set_display_name(const String &p_name) { display_name = p_name; }
String Activator::get_display_name() const { return display_name; }
void Activator::set_puzzle_id(const StringName &p_id) { puzzle_id = p_id; }
StringName Activator::get_puzzle_id() const { return puzzle_id; }
void Activator::set_required_flags(const PackedStringArray &p_flags) { required_flags = p_flags; }
PackedStringArray Activator::get_required_flags() const { return required_flags; }
void Activator::set_missing_messages(const PackedStringArray &p_messages) { missing_messages = p_messages; }
PackedStringArray Activator::get_missing_messages() const { return missing_messages; }
void Activator::set_success_title(const String &p_text) { success_title = p_text; }
String Activator::get_success_title() const { return success_title; }
void Activator::set_success_body(const String &p_text) { success_body = p_text; }
String Activator::get_success_body() const { return success_body; }
void Activator::set_done_body(const String &p_text) { done_body = p_text; }
String Activator::get_done_body() const { return done_body; }

void Activator::set_followup_flag(const StringName &p_value) { followup_flag = p_value; }
StringName Activator::get_followup_flag() const { return followup_flag; }
void Activator::set_followup_prompt(const String &p_value) { followup_prompt = p_value; }
String Activator::get_followup_prompt() const { return followup_prompt; }
void Activator::set_followup_caption(const String &p_value) { followup_caption = p_value; }
String Activator::get_followup_caption() const { return followup_caption; }
void Activator::set_followup_card(const String &p_value) { followup_card = p_value; }
String Activator::get_followup_card() const { return followup_card; }

void Activator::set_active_in(int timeline, bool p_active) {
    if (is_valid_timeline(timeline)) active_in[timeline] = p_active;
}
bool Activator::get_active_in(int timeline) const {
    return is_valid_timeline(timeline) ? active_in[timeline] : false;
}
void Activator::set_inactive_message(int timeline, const String &p_message) {
    if (is_valid_timeline(timeline)) inactive_message[timeline] = p_message;
}
String Activator::get_inactive_message(int timeline) const {
    return is_valid_timeline(timeline) ? inactive_message[timeline] : String();
}
