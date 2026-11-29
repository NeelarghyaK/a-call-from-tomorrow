#include "reunion.h"
#include "game_state.h"
#include "log_display.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

using namespace godot;

// Seconds for Mom to fade in.
static const float FADE_SECONDS = 1.2f;
// The same size as the player's figure.
static const float FIGURE_SCALE = 1.5f;

void Reunion::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_offer_last_shift"), &Reunion::_offer_last_shift);
    ClassDB::bind_method(D_METHOD("_on_flag_set", "flag"), &Reunion::_on_flag_set);
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &Reunion::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("_on_log_closed"), &Reunion::_on_log_closed);
    ClassDB::bind_method(D_METHOD("_part"), &Reunion::_part);

    ClassDB::bind_method(D_METHOD("set_call_flag", "flag"), &Reunion::set_call_flag);
    ClassDB::bind_method(D_METHOD("get_call_flag"), &Reunion::get_call_flag);
    ClassDB::bind_method(D_METHOD("set_goodbye_flag", "flag"), &Reunion::set_goodbye_flag);
    ClassDB::bind_method(D_METHOD("get_goodbye_flag"), &Reunion::get_goodbye_flag);
    ClassDB::bind_method(D_METHOD("set_photo_flag", "flag"), &Reunion::set_photo_flag);
    ClassDB::bind_method(D_METHOD("get_photo_flag"), &Reunion::get_photo_flag);
    ClassDB::bind_method(D_METHOD("set_meeting_hint", "text"), &Reunion::set_meeting_hint);
    ClassDB::bind_method(D_METHOD("get_meeting_hint"), &Reunion::get_meeting_hint);
    ClassDB::bind_method(D_METHOD("set_conversation", "text"), &Reunion::set_conversation);
    ClassDB::bind_method(D_METHOD("get_conversation"), &Reunion::get_conversation);
    ClassDB::bind_method(D_METHOD("set_parting_text", "text"), &Reunion::set_parting_text);
    ClassDB::bind_method(D_METHOD("get_parting_text"), &Reunion::get_parting_text);
    ClassDB::bind_method(D_METHOD("set_photo_text", "text"), &Reunion::set_photo_text);
    ClassDB::bind_method(D_METHOD("get_photo_text"), &Reunion::get_photo_text);

    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "call_flag"), "set_call_flag", "get_call_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "goodbye_flag"), "set_goodbye_flag", "get_goodbye_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "photo_flag"), "set_photo_flag", "get_photo_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "meeting_hint"), "set_meeting_hint", "get_meeting_hint");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "conversation", PROPERTY_HINT_MULTILINE_TEXT),
        "set_conversation", "get_conversation");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "parting_text", PROPERTY_HINT_MULTILINE_TEXT),
        "set_parting_text", "get_parting_text");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "photo_text", PROPERTY_HINT_MULTILINE_TEXT),
        "set_photo_text", "get_photo_text");
}

void Reunion::_ready() {
    name_label = Object::cast_to<Label>(get_node_or_null("NameLabel"));

    if (GameState *gs = GameState::get_singleton()) {
        gs->connect("flag_set", Callable(this, "_on_flag_set"));
    }
    if (LogDisplay *log = LogDisplay::get_singleton()) {
        log->connect("log_closed", Callable(this, "_on_log_closed"));
    }
    if (TimelineController *tc = TimelineController::get_singleton()) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        current_timeline = (Timeline)tc->get_timeline();
    }
    _refresh();
}

void Reunion::_exit_tree() {
    if (Engine::get_singleton()->has_singleton("TimelineController")) {
        if (TimelineController *tc = TimelineController::get_singleton()) tc->set_next_shift(-1);
    }
}

bool Reunion::_has(const StringName &flag) const {
    GameState *gs = GameState::get_singleton();
    return gs && !flag.is_empty() && gs->has_flag(flag);
}

bool Reunion::_mom_here() const {
    return _has(call_flag) && !_has(goodbye_flag) && current_timeline == TIMELINE_PAST;
}

bool Reunion::_photo_here() const {
    return _has(goodbye_flag) && !_has(photo_flag) && current_timeline == TIMELINE_PRESENT;
}

void Reunion::_offer_last_shift() {
    if (TimelineController *tc = TimelineController::get_singleton()) {
        tc->set_shift_budget(1, meeting_hint);
        tc->set_next_shift(TIMELINE_PAST);
    }
}

void Reunion::_refresh() {
    const bool mom = _mom_here();
    const bool here = mom || _photo_here();
    set_visible(here);
    // Deferred: this can run while the physics engine is reporting overlaps.
    set_deferred("monitorable", here);
    if (name_label) name_label->set_text(mom ? "HALE" : "OLD PHOTO");
    queue_redraw();
}

void Reunion::_process(double delta) {
    if (!is_visible()) return;
    time += (float)delta;
    fade = Math::min(1.0f, fade + (float)delta / FADE_SECONDS);
    set_modulate(Color(1.0f, 1.0f, 1.0f, fade));
    queue_redraw();  // she breathes and blinks
}

void Reunion::_draw() {
    draw_set_transform(Vector2(), 0.0f, Vector2(FIGURE_SCALE, FIGURE_SCALE));
    if (_mom_here()) {
        art::draw_mother(this, time);
    } else if (_photo_here()) {
        art::draw(this, "photo", Color(1, 1, 1, 1), false);
    }
    draw_set_transform(Vector2(), 0.0f, Vector2(1.0f, 1.0f));
}

void Reunion::interact() {
    LogDisplay *log = LogDisplay::get_singleton();
    GameState *gs = GameState::get_singleton();
    if (!log || !gs) return;

    if (_mom_here()) {
        if (talking) return;
        talking = true;
        log->show_story(conversation);
    } else if (_photo_here()) {
        gs->set_flag(photo_flag);
        log->show_story(photo_text);
    }
}

String Reunion::get_prompt_text() const {
    return _mom_here() ? "Talk to Mom" : "Pick up the photo";
}

void Reunion::_on_flag_set(const StringName &flag) {
    if (flag == call_flag) {
        // Deferred, so it comes after anything else that reacts to the flag.
        call_deferred("_offer_last_shift");
    }
    _refresh();
}

void Reunion::_on_timeline_changed(int timeline) {
    current_timeline = (Timeline)timeline;
    if (_mom_here()) fade = 0.0f;
    _refresh();
}

void Reunion::_on_log_closed() {
    // Deferred: let the key press that closed the text finish first.
    if (talking) call_deferred("_part");
}

void Reunion::_part() {
    GameState *gs = GameState::get_singleton();
    TimelineController *tc = TimelineController::get_singleton();
    LogDisplay *log = LogDisplay::get_singleton();
    if (!talking || !gs || !tc || !log) return;
    talking = false;
    // The test menu may have left this scene in the middle of the talk.
    if (!_mom_here()) return;

    gs->set_flag(goodbye_flag);
    tc->set_shift_budget(0, String());
    tc->set_timeline(TIMELINE_PRESENT);
    log->show_story(parting_text);
}

void Reunion::set_call_flag(const StringName &p_flag) { call_flag = p_flag; }
StringName Reunion::get_call_flag() const { return call_flag; }
void Reunion::set_goodbye_flag(const StringName &p_flag) { goodbye_flag = p_flag; }
StringName Reunion::get_goodbye_flag() const { return goodbye_flag; }
void Reunion::set_photo_flag(const StringName &p_flag) { photo_flag = p_flag; }
StringName Reunion::get_photo_flag() const { return photo_flag; }
void Reunion::set_meeting_hint(const String &p_text) { meeting_hint = p_text; }
String Reunion::get_meeting_hint() const { return meeting_hint; }
void Reunion::set_conversation(const String &p_text) { conversation = p_text; }
String Reunion::get_conversation() const { return conversation; }
void Reunion::set_parting_text(const String &p_text) { parting_text = p_text; }
String Reunion::get_parting_text() const { return parting_text; }
void Reunion::set_photo_text(const String &p_text) { photo_text = p_text; }
String Reunion::get_photo_text() const { return photo_text; }
