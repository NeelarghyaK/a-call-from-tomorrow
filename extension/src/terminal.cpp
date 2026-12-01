#include "terminal.h"
#include "log_display.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

static bool is_valid_timeline(int timeline) {
    return timeline >= 0 && timeline < (int)TIMELINE_COUNT;
}

Terminal::Terminal() : current_timeline(TIMELINE_PRESENT) {}
Terminal::~Terminal() {}

void Terminal::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"),
        &Terminal::_on_timeline_changed);

    ClassDB::bind_method(D_METHOD("set_log_title", "timeline", "text"), &Terminal::set_log_title);
    ClassDB::bind_method(D_METHOD("get_log_title", "timeline"), &Terminal::get_log_title);
    ClassDB::bind_method(D_METHOD("set_log_body", "timeline", "text"), &Terminal::set_log_body);
    ClassDB::bind_method(D_METHOD("get_log_body", "timeline"), &Terminal::get_log_body);

    ClassDB::bind_method(D_METHOD("set_writers", "timeline", "text"), &Terminal::set_writers);
    ClassDB::bind_method(D_METHOD("get_writers", "timeline"), &Terminal::get_writers);

    ClassDB::bind_method(D_METHOD("set_display_name", "name"), &Terminal::set_display_name);
    ClassDB::bind_method(D_METHOD("get_display_name"), &Terminal::get_display_name);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "display_name"), "set_display_name", "get_display_name");

    ClassDB::bind_method(D_METHOD("set_prompt", "timeline", "text"), &Terminal::set_prompt);
    ClassDB::bind_method(D_METHOD("get_prompt", "timeline"), &Terminal::get_prompt);

    ADD_GROUP("Past", "past_");
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "past_prompt"), "set_prompt", "get_prompt", TIMELINE_PAST);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "past_log_title"),
        "set_log_title", "get_log_title", TIMELINE_PAST);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "past_log_body", PROPERTY_HINT_MULTILINE_TEXT),
        "set_log_body", "get_log_body", TIMELINE_PAST);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "past_writers"), "set_writers", "get_writers", TIMELINE_PAST);

    ADD_GROUP("Present", "present_");
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "present_prompt"), "set_prompt", "get_prompt", TIMELINE_PRESENT);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "present_log_title"),
        "set_log_title", "get_log_title", TIMELINE_PRESENT);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "present_log_body", PROPERTY_HINT_MULTILINE_TEXT),
        "set_log_body", "get_log_body", TIMELINE_PRESENT);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "present_writers"), "set_writers", "get_writers", TIMELINE_PRESENT);

    ADD_GROUP("Future", "future_");
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "future_prompt"), "set_prompt", "get_prompt", TIMELINE_FUTURE);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "future_log_title"),
        "set_log_title", "get_log_title", TIMELINE_FUTURE);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "future_log_body", PROPERTY_HINT_MULTILINE_TEXT),
        "set_log_body", "get_log_body", TIMELINE_FUTURE);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "future_writers"), "set_writers", "get_writers", TIMELINE_FUTURE);
}

void Terminal::_ready() {
    if (Art *visual = _find_art("TerminalVisual")) {
        const String kind = visual->get_kind();
        if (kind == String("note")) look = story_text::LOOK_PAPER;
        else if (kind == String("terminal")) look = story_text::LOOK_SCREEN;
    }
    Label *name_label = Object::cast_to<Label>(get_node_or_null("NameLabel"));
    if (name_label) {
        name_label->set_text(display_name.to_upper());
    }

    // TimelineController._enter_tree() runs before this node's _ready(),
    // so the singleton is guaranteed to exist by the time we arrive here.
    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }
}

void Terminal::interact() {
    String title = log_titles[current_timeline];
    String body = log_bodies[current_timeline];
    if (title.is_empty()) {
        title = "TERMINAL";
    }
    if (body.is_empty()) {
        body = "Nothing readable in this time.";
    }
    LogDisplay::present(title, body, look, writers[current_timeline]);
}

String Terminal::get_prompt_text() const {
    if (!prompts[current_timeline].is_empty()) return prompts[current_timeline];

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

void Terminal::set_display_name(const String &p_name) { display_name = p_name; }
String Terminal::get_display_name() const { return display_name; }

void Terminal::set_prompt(int timeline, const String &text) {
    if (is_valid_timeline(timeline)) prompts[timeline] = text;
}

String Terminal::get_prompt(int timeline) const {
    return is_valid_timeline(timeline) ? prompts[timeline] : String();
}

void Terminal::set_writers(int timeline, const String &text) {
    if (is_valid_timeline(timeline)) writers[timeline] = text;
}

String Terminal::get_writers(int timeline) const {
    return is_valid_timeline(timeline) ? writers[timeline] : String();
}

void Terminal::set_log_title(int timeline, const String &text) {
    if (is_valid_timeline(timeline)) log_titles[timeline] = text;
}

String Terminal::get_log_title(int timeline) const {
    return is_valid_timeline(timeline) ? log_titles[timeline] : String();
}

void Terminal::set_log_body(int timeline, const String &text) {
    if (is_valid_timeline(timeline)) log_bodies[timeline] = text;
}

String Terminal::get_log_body(int timeline) const {
    return is_valid_timeline(timeline) ? log_bodies[timeline] : String();
}
