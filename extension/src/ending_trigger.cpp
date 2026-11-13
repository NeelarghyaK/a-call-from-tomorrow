#include "ending_trigger.h"
#include "game_state.h"
#include "log_display.h"
#include "story_card.h"
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void EndingTrigger::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_spot_name", "name"), &EndingTrigger::set_spot_name);
    ClassDB::bind_method(D_METHOD("get_spot_name"), &EndingTrigger::get_spot_name);
    ClassDB::bind_method(D_METHOD("set_action_prompt", "text"), &EndingTrigger::set_action_prompt);
    ClassDB::bind_method(D_METHOD("get_action_prompt"), &EndingTrigger::get_action_prompt);
    ClassDB::bind_method(D_METHOD("set_required_flag", "flag"), &EndingTrigger::set_required_flag);
    ClassDB::bind_method(D_METHOD("get_required_flag"), &EndingTrigger::get_required_flag);
    ClassDB::bind_method(D_METHOD("set_locked_message", "text"), &EndingTrigger::set_locked_message);
    ClassDB::bind_method(D_METHOD("get_locked_message"), &EndingTrigger::get_locked_message);
    ClassDB::bind_method(D_METHOD("set_ending_title", "text"), &EndingTrigger::set_ending_title);
    ClassDB::bind_method(D_METHOD("get_ending_title"), &EndingTrigger::get_ending_title);
    ClassDB::bind_method(D_METHOD("set_ending_body", "text"), &EndingTrigger::set_ending_body);
    ClassDB::bind_method(D_METHOD("get_ending_body"), &EndingTrigger::get_ending_body);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "spot_name"), "set_spot_name", "get_spot_name");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "action_prompt"), "set_action_prompt", "get_action_prompt");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "required_flag"), "set_required_flag", "get_required_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "locked_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_locked_message", "get_locked_message");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ending_title"), "set_ending_title", "get_ending_title");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ending_body", PROPERTY_HINT_MULTILINE_TEXT),
        "set_ending_body", "get_ending_body");
}

void EndingTrigger::_ready() {
    _find_art("SpotVisual");
    name_label = Object::cast_to<Label>(get_node_or_null("NameLabel"));
    if (name_label) {
        name_label->set_text(spot_name.to_upper());
    }
}

bool EndingTrigger::_is_ready() const {
    if (required_flag.is_empty()) return true;
    GameState *gs = GameState::get_singleton();
    return gs && gs->has_flag(required_flag);
}

void EndingTrigger::interact() {
    if (!_is_ready()) {
        LogDisplay::present(spot_name.to_upper(), locked_message);
        return;
    }
    if (StoryCard *card = StoryCard::get_singleton()) {
        card->show_ending(ending_title, ending_body);
    }
}

String EndingTrigger::get_prompt_text() const {
    if (_is_ready() && !action_prompt.is_empty()) return action_prompt;
    return String("Examine ") + spot_name;
}

void EndingTrigger::set_spot_name(const String &p_name) { spot_name = p_name; }
String EndingTrigger::get_spot_name() const { return spot_name; }
void EndingTrigger::set_action_prompt(const String &p_text) { action_prompt = p_text; }
String EndingTrigger::get_action_prompt() const { return action_prompt; }
void EndingTrigger::set_required_flag(const StringName &p_flag) { required_flag = p_flag; }
StringName EndingTrigger::get_required_flag() const { return required_flag; }
void EndingTrigger::set_locked_message(const String &p_text) { locked_message = p_text; }
String EndingTrigger::get_locked_message() const { return locked_message; }
void EndingTrigger::set_ending_title(const String &p_text) { ending_title = p_text; }
String EndingTrigger::get_ending_title() const { return ending_title; }
void EndingTrigger::set_ending_body(const String &p_text) { ending_body = p_text; }
String EndingTrigger::get_ending_body() const { return ending_body; }
