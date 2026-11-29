#include "timeline_controller.h"
#include "log_display.h"
#include "work_bar.h"
#include "story_card.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/property_tweener.hpp>
#include <godot_cpp/classes/tween.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const char *TIMELINE_NAMES[] = { "PAST", "PRESENT", "FUTURE" };

// HUD text colour per time. The name is always written out as well, so the
// colour reinforces the state rather than being the only way to read it.
static Color timeline_label_color(Timeline timeline) {
    switch (timeline) {
        case TIMELINE_PAST:   return Color(1.0f, 0.72f, 0.3f, 1.0f);   // amber — red-shifted
        case TIMELINE_FUTURE: return Color(0.72f, 0.62f, 1.0f, 1.0f);  // violet — blue-shifted
        default:              return Color(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

TimelineController::TimelineController() : current_timeline(TIMELINE_PRESENT), timeline_label(nullptr) {}
TimelineController::~TimelineController() {}

void TimelineController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_timeline"), &TimelineController::get_timeline);
    ClassDB::bind_method(D_METHOD("set_timeline", "timeline"), &TimelineController::set_timeline);
    ClassDB::bind_method(D_METHOD("shift"), &TimelineController::shift);

    ClassDB::bind_method(D_METHOD("set_shift_cooldown", "seconds"), &TimelineController::set_shift_cooldown);
    ClassDB::bind_method(D_METHOD("get_shift_cooldown"), &TimelineController::get_shift_cooldown);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "shift_cooldown"), "set_shift_cooldown", "get_shift_cooldown");

    ClassDB::bind_method(D_METHOD("set_date", "timeline", "text"), &TimelineController::set_date);
    ClassDB::bind_method(D_METHOD("get_date", "timeline"), &TimelineController::get_date);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "past_date"), "set_date", "get_date", TIMELINE_PAST);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "present_date"), "set_date", "get_date", TIMELINE_PRESENT);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "future_date"), "set_date", "get_date", TIMELINE_FUTURE);

    ClassDB::bind_method(D_METHOD("set_shift_budget", "budget", "zero_hint"), &TimelineController::set_shift_budget);
    ClassDB::bind_method(D_METHOD("get_shift_budget"), &TimelineController::get_shift_budget);
    ClassDB::bind_method(D_METHOD("get_total_shifts"), &TimelineController::get_total_shifts);

    ADD_SIGNAL(MethodInfo("timeline_changed",
        PropertyInfo(Variant::INT, "timeline")));
    // The player tried to shift with a budget of 0.
    ADD_SIGNAL(MethodInfo("shift_refused"));
}

void TimelineController::_enter_tree() {
    // Register early (top-down) so other nodes can find us during their _ready().
    Engine::get_singleton()->register_singleton("TimelineController", this);
}

void TimelineController::_exit_tree() {
    if (Engine::get_singleton()->has_singleton("TimelineController")) {
        Engine::get_singleton()->unregister_singleton("TimelineController");
    }
}

void TimelineController::_ready() {
    timeline_label = get_node<Label>("TimelineLabel");
    budget_label = Object::cast_to<Label>(get_node_or_null("ShiftBudgetLabel"));
    shift_flash = Object::cast_to<ColorRect>(get_node_or_null("ShiftFlash"));
    _update_label();
    _update_budget_label();
    UtilityFunctions::print("[TimelineController] Ready. Active timeline: PRESENT");
}

void TimelineController::_process(double delta) {
    if (cooldown_remaining > 0.0) {
        cooldown_remaining -= delta;
    }
    if (cooldown_remaining > 0.0 || !Input::get_singleton()->is_action_just_pressed("shift")) return;

    // A full-screen card is up: the world is not on screen, so do not change it.
    StoryCard *card = StoryCard::get_singleton();
    if (card && card->is_open()) return;
    // Something is mid-action: let it finish in the time it started in.
    if (WorkBar::busy()) return;
    // Story text is up: it has to be read first.
    LogDisplay *log = LogDisplay::get_singleton();
    if (log && log->holds_shift()) return;

    cooldown_remaining = shift_cooldown;
    if (shift_guard.is_valid()) {
        const String refusal = shift_guard.call(_next_timeline());
        if (!refusal.is_empty()) {
            emit_signal("shift_refused");
            LogDisplay::present("CANNOT SHIFT", refusal);
            return;
        }
    }
    if (shift_budget == 0) {
        emit_signal("shift_refused");
        return;
    }
    if (shift_budget > 0) {
        shift_budget--;
        _update_budget_label();
    }
    total_shifts++;
    shift();
}

int TimelineController::get_timeline() const {
    return (int)current_timeline;
}

void TimelineController::set_timeline(int p_timeline) {
    if (p_timeline < 0 || p_timeline >= (int)TIMELINE_COUNT) {
        UtilityFunctions::push_error("[TimelineController] Invalid timeline: ", p_timeline);
        return;
    }
    Timeline t = (Timeline)p_timeline;
    if (t == current_timeline) return;
    current_timeline = t;
    _update_label();
    emit_signal("timeline_changed", (int)current_timeline);

    // The whole screen flashes in the colour of the time just entered.
    if (shift_flash) {
        Color flash = timeline_label_color(current_timeline);
        flash.a = 0.3f;
        shift_flash->set_color(flash);
        Ref<Tween> tween = create_tween();
        tween->tween_property(shift_flash, NodePath("color:a"), 0.0, 0.35);
    }
    UtilityFunctions::print("[TimelineController] Shift -> ", String(TIMELINE_NAMES[(int)current_timeline]));
}

void TimelineController::set_shift_guard(const Callable &p_guard) {
    shift_guard = p_guard;
}

void TimelineController::shift() {
    const int target = _next_timeline();
    next_shift = -1;
    set_timeline(target);
}

int TimelineController::_next_timeline() const {
    if (next_shift >= 0) return next_shift;
    return ((int)current_timeline + 1) % (int)TIMELINE_COUNT;
}

void TimelineController::set_next_shift(int p_timeline) {
    next_shift = p_timeline < (int)TIMELINE_COUNT ? p_timeline : -1;
}

void TimelineController::_update_label() {
    if (!timeline_label) return;
    String text = String(TIMELINE_NAMES[(int)current_timeline]);
    if (!dates[current_timeline].is_empty()) {
        // String::utf8: the const char* constructor decodes as Latin-1 and mangles "·".
        text += String::utf8("  ·  ") + dates[current_timeline];
    }
    timeline_label->set_text(text);
    timeline_label->add_theme_color_override("font_color", timeline_label_color(current_timeline));
}

void TimelineController::set_shift_budget(int p_budget, const String &p_zero_hint) {
    shift_budget = p_budget;
    budget_zero_hint = p_zero_hint;
    _update_budget_label();
}

int TimelineController::get_shift_budget() const { return shift_budget; }
int TimelineController::get_total_shifts() const { return total_shifts; }

void TimelineController::_update_budget_label() {
    if (!budget_label) return;
    if (shift_budget < 0) {
        budget_label->hide();
        return;
    }
    budget_label->set_text(shift_budget == 0
        ? budget_zero_hint
        : String("Shifts left: ") + String::num_int64(shift_budget));
    budget_label->show();
}

void TimelineController::set_date(int p_timeline, const String &p_text) {
    if (p_timeline < 0 || p_timeline >= (int)TIMELINE_COUNT) return;
    dates[p_timeline] = p_text;
    _update_label();
}

String TimelineController::get_date(int p_timeline) const {
    if (p_timeline < 0 || p_timeline >= (int)TIMELINE_COUNT) return String();
    return dates[p_timeline];
}

void TimelineController::set_shift_cooldown(double p_seconds) { shift_cooldown = p_seconds; }
double TimelineController::get_shift_cooldown() const { return shift_cooldown; }

TimelineController *TimelineController::get_singleton() {
    Object *obj = Engine::get_singleton()->get_singleton("TimelineController");
    return Object::cast_to<TimelineController>(obj);
}
