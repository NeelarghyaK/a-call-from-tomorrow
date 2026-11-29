#include "ending_trigger.h"
#include "game_state.h"
#include "log_display.h"
#include "story_card.h"
#include <godot_cpp/classes/property_tweener.hpp>
#include <godot_cpp/classes/tween.hpp>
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
    ClassDB::bind_method(D_METHOD("_on_flag_set", "flag"), &EndingTrigger::_on_flag_set);
    ClassDB::bind_method(D_METHOD("set_open_flag", "flag"), &EndingTrigger::set_open_flag);
    ClassDB::bind_method(D_METHOD("get_open_flag"), &EndingTrigger::get_open_flag);
    ClassDB::bind_method(D_METHOD("set_sealed_message", "text"), &EndingTrigger::set_sealed_message);
    ClassDB::bind_method(D_METHOD("get_sealed_message"), &EndingTrigger::get_sealed_message);
    ClassDB::bind_method(D_METHOD("set_ending_text", "text"), &EndingTrigger::set_ending_text);
    ClassDB::bind_method(D_METHOD("get_ending_text"), &EndingTrigger::get_ending_text);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "spot_name"), "set_spot_name", "get_spot_name");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "action_prompt"), "set_action_prompt", "get_action_prompt");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "required_flag"), "set_required_flag", "get_required_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "locked_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_locked_message", "get_locked_message");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "open_flag"), "set_open_flag", "get_open_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "sealed_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_sealed_message", "get_sealed_message");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ending_text", PROPERTY_HINT_MULTILINE_TEXT),
        "set_ending_text", "get_ending_text");
}

void EndingTrigger::_ready() {
    visual = _find_art("SpotVisual");
    name_label = Object::cast_to<Label>(get_node_or_null("NameLabel"));
    if (GameState *gs = GameState::get_singleton()) {
        gs->connect("flag_set", Callable(this, "_on_flag_set"));
    }
    _update_visual(false);
}

bool EndingTrigger::_is_open() const {
    if (open_flag.is_empty()) return true;
    GameState *gs = GameState::get_singleton();
    return gs && gs->has_flag(open_flag);
}

void EndingTrigger::_on_flag_set(const StringName &flag) {
    if (!open_flag.is_empty() && flag == open_flag) _update_visual(true);
}

void EndingTrigger::_update_visual(bool animate) {
    const bool open = _is_open();
    if (name_label) {
        name_label->set_text(spot_name.to_upper() + String(open ? "\nOPEN" : "\nLOCKED"));
    }
    if (!visual) return;
    visual->set_color(open
        ? Color(0.0f, 0.8f, 0.8f, 1.0f)      // cyan: open
        : Color(0.6f, 0.15f, 0.15f, 1.0f));  // red: locked
    if (open && animate) {
        Ref<Tween> tween = create_tween();
        tween->tween_property(visual, NodePath("level"), 1.0, 1.5);
    } else {
        visual->set_level(open ? 1.0f : 0.0f);
    }
}

bool EndingTrigger::_is_ready() const {
    if (required_flag.is_empty()) return true;
    GameState *gs = GameState::get_singleton();
    return gs && gs->has_flag(required_flag);
}

void EndingTrigger::interact() {
    if (!_is_open()) {
        LogDisplay::present(spot_name.to_upper(), sealed_message);
        return;
    }
    if (!_is_ready()) {
        LogDisplay::present(spot_name.to_upper(), locked_message);
        return;
    }
    if (StoryCard *card = StoryCard::get_singleton()) {
        card->show_ending(ending_text);
    }
}

String EndingTrigger::get_prompt_text() const {
    if (_is_open() && _is_ready() && !action_prompt.is_empty()) return action_prompt;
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
void EndingTrigger::set_open_flag(const StringName &p_flag) { open_flag = p_flag; }
StringName EndingTrigger::get_open_flag() const { return open_flag; }
void EndingTrigger::set_sealed_message(const String &p_text) { sealed_message = p_text; }
String EndingTrigger::get_sealed_message() const { return sealed_message; }
void EndingTrigger::set_ending_text(const String &p_text) { ending_text = p_text; }
String EndingTrigger::get_ending_text() const { return ending_text; }
