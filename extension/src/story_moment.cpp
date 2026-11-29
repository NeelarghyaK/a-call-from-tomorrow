#include "story_moment.h"
#include "game_state.h"
#include "log_display.h"
#include "timeline_controller.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void StoryMoment::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_check"), &StoryMoment::_check);
    ClassDB::bind_method(D_METHOD("_on_flag_set", "flag"), &StoryMoment::_on_flag_set);
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &StoryMoment::_on_timeline_changed);

    ClassDB::bind_method(D_METHOD("set_moment_id", "id"), &StoryMoment::set_moment_id);
    ClassDB::bind_method(D_METHOD("get_moment_id"), &StoryMoment::get_moment_id);
    ClassDB::bind_method(D_METHOD("set_required_flag", "flag"), &StoryMoment::set_required_flag);
    ClassDB::bind_method(D_METHOD("get_required_flag"), &StoryMoment::get_required_flag);
    ClassDB::bind_method(D_METHOD("set_timeline", "timeline"), &StoryMoment::set_timeline);
    ClassDB::bind_method(D_METHOD("get_timeline"), &StoryMoment::get_timeline);
    ClassDB::bind_method(D_METHOD("set_text", "text"), &StoryMoment::set_text);
    ClassDB::bind_method(D_METHOD("get_text"), &StoryMoment::get_text);

    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "moment_id"), "set_moment_id", "get_moment_id");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "required_flag"), "set_required_flag", "get_required_flag");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "timeline", PROPERTY_HINT_ENUM, "Any:-1,Past:0,Present:1,Future:2"),
        "set_timeline", "get_timeline");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "text", PROPERTY_HINT_MULTILINE_TEXT), "set_text", "get_text");
}

void StoryMoment::_ready() {
    if (moment_id.is_empty()) {
        UtilityFunctions::push_error("[StoryMoment] moment_id is not set on ", get_name());
        return;
    }
    if (GameState *gs = GameState::get_singleton()) {
        gs->connect("flag_set", Callable(this, "_on_flag_set"));
    }
    if (TimelineController *tc = TimelineController::get_singleton()) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
    }
    _queue_check();
}

void StoryMoment::_queue_check() {
    // Deferred: an object that sets a flag shows its own message straight
    // after. The story should come once that message has been read.
    call_deferred("_check");
}

void StoryMoment::_check() {
    GameState *gs = GameState::get_singleton();
    LogDisplay *log = LogDisplay::get_singleton();
    if (!is_inside_tree() || !gs || !log || gs->has_value(moment_id)) return;

    if (!required_flag.is_empty() && !gs->has_flag(required_flag)) return;
    if (timeline >= 0) {
        TimelineController *tc = TimelineController::get_singleton();
        if (!tc || tc->get_timeline() != timeline) return;
    }
    gs->set_value(moment_id, true);
    log->show_story(text);
}

void StoryMoment::_on_flag_set(const StringName &flag) { _queue_check(); }
void StoryMoment::_on_timeline_changed(int p_timeline) { _queue_check(); }

void StoryMoment::set_moment_id(const StringName &p_id) { moment_id = p_id; }
StringName StoryMoment::get_moment_id() const { return moment_id; }
void StoryMoment::set_required_flag(const StringName &p_flag) { required_flag = p_flag; }
StringName StoryMoment::get_required_flag() const { return required_flag; }
void StoryMoment::set_timeline(int p_timeline) { timeline = p_timeline; }
int StoryMoment::get_timeline() const { return timeline; }
void StoryMoment::set_text(const String &p_text) { text = p_text; }
String StoryMoment::get_text() const { return text; }
