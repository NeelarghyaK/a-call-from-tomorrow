#include "item_socket.h"
#include "carry.h"
#include "game_state.h"
#include "log_display.h"
#include "timeline_controller.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static bool is_valid_timeline(int timeline) {
    return timeline >= 0 && timeline < (int)TIMELINE_COUNT;
}

void ItemSocket::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &ItemSocket::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("_on_flag_set", "flag"), &ItemSocket::_on_flag_set);

    ClassDB::bind_method(D_METHOD("set_accepts_item", "id"), &ItemSocket::set_accepts_item);
    ClassDB::bind_method(D_METHOD("get_accepts_item"), &ItemSocket::get_accepts_item);
    ClassDB::bind_method(D_METHOD("set_slot_name", "name"), &ItemSocket::set_slot_name);
    ClassDB::bind_method(D_METHOD("get_slot_name"), &ItemSocket::get_slot_name);
    ClassDB::bind_method(D_METHOD("set_fill_flag", "flag"), &ItemSocket::set_fill_flag);
    ClassDB::bind_method(D_METHOD("get_fill_flag"), &ItemSocket::get_fill_flag);
    ClassDB::bind_method(D_METHOD("set_empty_message", "message"), &ItemSocket::set_empty_message);
    ClassDB::bind_method(D_METHOD("get_empty_message"), &ItemSocket::get_empty_message);
    ClassDB::bind_method(D_METHOD("set_fill_message", "message"), &ItemSocket::set_fill_message);
    ClassDB::bind_method(D_METHOD("get_fill_message"), &ItemSocket::get_fill_message);
    ClassDB::bind_method(D_METHOD("set_filled_message", "message"), &ItemSocket::set_filled_message);
    ClassDB::bind_method(D_METHOD("get_filled_message"), &ItemSocket::get_filled_message);
    ClassDB::bind_method(D_METHOD("set_active_in", "timeline", "active"), &ItemSocket::set_active_in);
    ClassDB::bind_method(D_METHOD("get_active_in", "timeline"), &ItemSocket::get_active_in);
    ClassDB::bind_method(D_METHOD("set_inactive_message", "timeline", "message"), &ItemSocket::set_inactive_message);
    ClassDB::bind_method(D_METHOD("get_inactive_message", "timeline"), &ItemSocket::get_inactive_message);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "accepts_item"), "set_accepts_item", "get_accepts_item");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "slot_name"), "set_slot_name", "get_slot_name");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "fill_flag"), "set_fill_flag", "get_fill_flag");
    ClassDB::bind_method(D_METHOD("set_required_flag", "flag"), &ItemSocket::set_required_flag);
    ClassDB::bind_method(D_METHOD("get_required_flag"), &ItemSocket::get_required_flag);
    ClassDB::bind_method(D_METHOD("set_unpowered_message", "message"), &ItemSocket::set_unpowered_message);
    ClassDB::bind_method(D_METHOD("get_unpowered_message"), &ItemSocket::get_unpowered_message);
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "required_flag"), "set_required_flag", "get_required_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "unpowered_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_unpowered_message", "get_unpowered_message");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "empty_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_empty_message", "get_empty_message");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "fill_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_fill_message", "get_fill_message");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "filled_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_filled_message", "get_filled_message");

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

void ItemSocket::_ready() {
    slot_visual = _find_art("SlotVisual");
    filled_visual = Object::cast_to<CanvasItem>(get_node_or_null("FilledVisual"));
    if (Art *item_art = Object::cast_to<Art>(filled_visual)) {
        item_art->set_kind(accepts_item);
    }
    name_label = Object::cast_to<Label>(get_node_or_null("NameLabel"));
    if (name_label) {
        name_label->set_text(slot_name.to_upper());
    }
    if (accepts_item.is_empty() || fill_flag.is_empty()) {
        UtilityFunctions::push_error("[ItemSocket] accepts_item and fill_flag must be set on ", get_name());
    }

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }
    GameState *gs = GameState::get_singleton();
    if (gs) {
        gs->connect("flag_set", Callable(this, "_on_flag_set"));
    }
    _update_visual();
}

bool ItemSocket::_is_filled() const {
    GameState *gs = GameState::get_singleton();
    return gs && !fill_flag.is_empty() && gs->has_flag(fill_flag);
}

bool ItemSocket::_is_powered() const {
    if (required_flag.is_empty()) return true;
    GameState *gs = GameState::get_singleton();
    return gs && gs->has_flag(required_flag);
}

void ItemSocket::interact() {
    const String title = slot_name.to_upper();

    if (!active_in[current_timeline]) {
        LogDisplay::present(title, inactive_message[current_timeline]);
        return;
    }
    if (_is_filled()) {
        LogDisplay::present(title, filled_message);
        return;
    }
    if (!_is_powered()) {
        LogDisplay::present(title, unpowered_message);
        return;
    }
    if (!carry::is_holding()) {
        LogDisplay::present(title, empty_message);
        return;
    }
    if (carry::held_item() != accepts_item) {
        LogDisplay::present(title, String("The ") + carry::held_name() + String(" does not fit here.\n")
            + empty_message);
        return;
    }

    _begin_work(String("INSERTING ") + carry::held_name().to_upper() + String("..."), 0.8);
}

void ItemSocket::_finish_work() {
    const String title = slot_name.to_upper();
    carry::set_item_state(accepts_item, carry::STATE_USED);
    carry::release();
    if (GameState *gs = GameState::get_singleton()) {
        gs->set_flag(fill_flag);
    }
    _update_visual();
    LogDisplay::present(title, fill_message);
}

String ItemSocket::get_prompt_text() const {
    if (active_in[current_timeline] && !_is_filled() && _is_powered() && carry::held_item() == accepts_item) {
        return String("Insert ") + carry::held_name();
    }
    return String("Examine ") + slot_name;
}

void ItemSocket::_on_timeline_changed(int timeline) {
    current_timeline = (Timeline)timeline;
    _update_visual();
}

void ItemSocket::_on_flag_set(const StringName &flag) {
    if (flag == fill_flag) _update_visual();
}

void ItemSocket::_update_visual() {
    if (slot_visual) {
        slot_visual->set_on(_is_filled() && active_in[current_timeline]);
    }
    if (filled_visual) {
        filled_visual->set_visible(_is_filled() && active_in[current_timeline]);
    }
}

void ItemSocket::set_accepts_item(const String &p_id) { accepts_item = p_id; }
String ItemSocket::get_accepts_item() const { return accepts_item; }
void ItemSocket::set_slot_name(const String &p_name) { slot_name = p_name; }
String ItemSocket::get_slot_name() const { return slot_name; }
void ItemSocket::set_fill_flag(const StringName &p_flag) { fill_flag = p_flag; }
StringName ItemSocket::get_fill_flag() const { return fill_flag; }
void ItemSocket::set_required_flag(const StringName &p_flag) { required_flag = p_flag; }
StringName ItemSocket::get_required_flag() const { return required_flag; }
void ItemSocket::set_unpowered_message(const String &p_message) { unpowered_message = p_message; }
String ItemSocket::get_unpowered_message() const { return unpowered_message; }
void ItemSocket::set_empty_message(const String &p_message) { empty_message = p_message; }
String ItemSocket::get_empty_message() const { return empty_message; }
void ItemSocket::set_fill_message(const String &p_message) { fill_message = p_message; }
String ItemSocket::get_fill_message() const { return fill_message; }
void ItemSocket::set_filled_message(const String &p_message) { filled_message = p_message; }
String ItemSocket::get_filled_message() const { return filled_message; }

void ItemSocket::set_active_in(int timeline, bool p_active) {
    if (is_valid_timeline(timeline)) active_in[timeline] = p_active;
}
bool ItemSocket::get_active_in(int timeline) const {
    return is_valid_timeline(timeline) ? active_in[timeline] : false;
}
void ItemSocket::set_inactive_message(int timeline, const String &p_message) {
    if (is_valid_timeline(timeline)) inactive_message[timeline] = p_message;
}
String ItemSocket::get_inactive_message(int timeline) const {
    return is_valid_timeline(timeline) ? inactive_message[timeline] : String();
}
