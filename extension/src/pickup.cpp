#include "pickup.h"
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

void Pickup::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &Pickup::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("_on_state_changed", "key"), &Pickup::_on_state_changed);

    ClassDB::bind_method(D_METHOD("set_item_id", "id"), &Pickup::set_item_id);
    ClassDB::bind_method(D_METHOD("get_item_id"), &Pickup::get_item_id);
    ClassDB::bind_method(D_METHOD("set_display_name", "name"), &Pickup::set_display_name);
    ClassDB::bind_method(D_METHOD("get_display_name"), &Pickup::get_display_name);
    ClassDB::bind_method(D_METHOD("set_spot_name", "name"), &Pickup::set_spot_name);
    ClassDB::bind_method(D_METHOD("get_spot_name"), &Pickup::get_spot_name);
    ClassDB::bind_method(D_METHOD("set_required_flag", "flag"), &Pickup::set_required_flag);
    ClassDB::bind_method(D_METHOD("get_required_flag"), &Pickup::get_required_flag);
    ClassDB::bind_method(D_METHOD("set_locked_message", "message"), &Pickup::set_locked_message);
    ClassDB::bind_method(D_METHOD("get_locked_message"), &Pickup::get_locked_message);
    ClassDB::bind_method(D_METHOD("set_taken_message", "message"), &Pickup::set_taken_message);
    ClassDB::bind_method(D_METHOD("get_taken_message"), &Pickup::get_taken_message);
    ClassDB::bind_method(D_METHOD("set_available_in", "timeline", "available"), &Pickup::set_available_in);
    ClassDB::bind_method(D_METHOD("get_available_in", "timeline"), &Pickup::get_available_in);
    ClassDB::bind_method(D_METHOD("set_absent_message", "timeline", "message"), &Pickup::set_absent_message);
    ClassDB::bind_method(D_METHOD("get_absent_message", "timeline"), &Pickup::get_absent_message);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "item_id"), "set_item_id", "get_item_id");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "display_name"), "set_display_name", "get_display_name");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "spot_name"), "set_spot_name", "get_spot_name");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "required_flag"), "set_required_flag", "get_required_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "locked_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_locked_message", "get_locked_message");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "taken_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_taken_message", "get_taken_message");

    ADD_GROUP("Past", "past_");
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "past_available"),
        "set_available_in", "get_available_in", TIMELINE_PAST);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "past_absent_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_absent_message", "get_absent_message", TIMELINE_PAST);
    ADD_GROUP("Present", "present_");
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "present_available"),
        "set_available_in", "get_available_in", TIMELINE_PRESENT);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "present_absent_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_absent_message", "get_absent_message", TIMELINE_PRESENT);
    ADD_GROUP("Future", "future_");
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "future_available"),
        "set_available_in", "get_available_in", TIMELINE_FUTURE);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "future_absent_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_absent_message", "get_absent_message", TIMELINE_FUTURE);
}

void Pickup::_ready() {
    spot_visual = _find_art("SpotVisual");
    item_visual = Object::cast_to<CanvasItem>(get_node_or_null("ItemVisual"));
    if (Art *item_art = Object::cast_to<Art>(item_visual)) {
        item_art->set_kind(item_id);
    }
    name_label = Object::cast_to<Label>(get_node_or_null("NameLabel"));
    if (name_label) {
        name_label->set_text(spot_name.to_upper());
    }
    if (item_id.is_empty()) {
        UtilityFunctions::push_error("[Pickup] item_id is not set on ", get_name());
    }

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }
    GameState *gs = GameState::get_singleton();
    if (gs) {
        gs->connect("value_changed", Callable(this, "_on_state_changed"));
        gs->connect("flag_set", Callable(this, "_on_state_changed"));
    }
    _update_visual();
}

bool Pickup::_is_here() const {
    return available_in[current_timeline];
}

int Pickup::_home_time() const {
    for (int t = 0; t < (int)TIMELINE_COUNT; t++) {
        if (available_in[t]) return t;
    }
    return (int)TIMELINE_COUNT;
}

bool Pickup::_is_locked() const {
    if (required_flag.is_empty()) return false;
    GameState *gs = GameState::get_singleton();
    return !(gs && gs->has_flag(required_flag));
}

void Pickup::interact() {
    const String title = spot_name.to_upper();
    const String state = carry::item_state(item_id);

    // Taking the item changes this spot from its own time onward only.
    const bool later = (int)current_timeline > _home_time();
    if (state == carry::STATE_USED && (later || _is_here())) {
        LogDisplay::present(title, taken_message);
        return;
    }
    if (state == carry::STATE_HELD && later) {
        LogDisplay::present(title, String("Empty. You took the ") + display_name
            + String(" from here, and you are carrying it."));
        return;
    }
    if (!_is_here()) {
        LogDisplay::present(title, absent_message[current_timeline]);
        return;
    }
    if (state == carry::STATE_HELD) {
        carry::set_item_state(item_id, carry::STATE_HOME);
        carry::release();
        LogDisplay::present(title, display_name + String(" put back."));
        return;
    }
    if (_is_locked()) {
        LogDisplay::present(title, locked_message);
        return;
    }
    if (carry::is_holding()) {
        LogDisplay::present(title, String("Your hands are full. You are carrying the ")
            + carry::held_name() + String("."));
        return;
    }

    carry::hold(item_id, display_name);
    LogDisplay::present(title, String("Taken: ") + display_name
        + String(".\nWhat you carry shifts with you."));
}

String Pickup::get_prompt_text() const {
    const String state = carry::item_state(item_id);
    if (_is_here() && state == carry::STATE_HELD) return String("Put Back ") + display_name;
    if (_is_here() && state == carry::STATE_HOME && !_is_locked()) return String("Take ") + display_name;
    return String("Examine ") + spot_name;
}

void Pickup::_on_timeline_changed(int timeline) {
    current_timeline = (Timeline)timeline;
    _update_visual();
}

void Pickup::_on_state_changed(const StringName &key) {
    _update_visual();
}

void Pickup::_update_visual() {
    if (spot_visual) {
        // A lock opened in one time is not open in the others.
        spot_visual->set_on(required_flag.is_empty() || (_is_here() && !_is_locked()));
    }
    if (item_visual) {
        item_visual->set_visible(_is_here() && carry::item_state(item_id) == carry::STATE_HOME);
    }
}

void Pickup::set_item_id(const String &p_id) { item_id = p_id; }
String Pickup::get_item_id() const { return item_id; }
void Pickup::set_display_name(const String &p_name) { display_name = p_name; }
String Pickup::get_display_name() const { return display_name; }
void Pickup::set_spot_name(const String &p_name) { spot_name = p_name; }
String Pickup::get_spot_name() const { return spot_name; }
void Pickup::set_required_flag(const StringName &p_flag) { required_flag = p_flag; }
StringName Pickup::get_required_flag() const { return required_flag; }
void Pickup::set_locked_message(const String &p_message) { locked_message = p_message; }
String Pickup::get_locked_message() const { return locked_message; }
void Pickup::set_taken_message(const String &p_message) { taken_message = p_message; }
String Pickup::get_taken_message() const { return taken_message; }

void Pickup::set_available_in(int timeline, bool p_available) {
    if (is_valid_timeline(timeline)) available_in[timeline] = p_available;
}
bool Pickup::get_available_in(int timeline) const {
    return is_valid_timeline(timeline) ? available_in[timeline] : false;
}
void Pickup::set_absent_message(int timeline, const String &p_message) {
    if (is_valid_timeline(timeline)) absent_message[timeline] = p_message;
}
String Pickup::get_absent_message(int timeline) const {
    return is_valid_timeline(timeline) ? absent_message[timeline] : String();
}
