#pragma once
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/label.hpp>
#include "timeline.h"

namespace godot {

// Central authority for the active timeline state, and the only place a
// shift happens. Lives in main.tscn as a CanvasLayer so the HUD label is
// always screen-space. Registers itself as an Engine singleton so any C++
// class can reach it via TimelineController::get_singleton() without
// arbitrary node-path lookups.
class TimelineController : public CanvasLayer {
    GDCLASS(TimelineController, CanvasLayer)

private:
    Timeline current_timeline = TIMELINE_PRESENT;
    Label *timeline_label = nullptr;
    // When each time is, shown beside its name on the HUD ("PAST · Year 2089").
    String dates[TIMELINE_COUNT];

    // Minimum time between two player shifts, in seconds. Stops key mashing
    // and gives each shift's visual feedback time to read.
    double shift_cooldown = 0.25;
    double cooldown_remaining = 0.0;

    // Shifts the player may still make. Negative means no limit (the normal
    // case); a room can impose one through set_shift_budget().
    int shift_budget = -1;
    Callable shift_guard;
    int next_shift = -1;  // where the next shift leads; -1 is the normal order
    String budget_zero_hint;
    Label *budget_label = nullptr;
    ColorRect *shift_flash = nullptr;  // optional child "ShiftFlash"
    int total_shifts = 0;  // player shifts over the whole game

    void _update_budget_label();
    int _next_timeline() const;

    void _update_label();

protected:
    static void _bind_methods();

public:
    TimelineController();
    ~TimelineController();

    void _enter_tree() override;
    void _exit_tree() override;
    void _ready() override;
    void _process(double delta) override;

    int get_timeline() const;
    void set_timeline(int p_timeline);

    // Moves to the next time: PRESENT -> FUTURE -> PAST -> PRESENT.
    void shift();

    // budget < 0 removes the limit. zero_hint is shown on the HUD at 0.
    // At 0 a shift attempt does not shift; it emits `shift_refused`.
    void set_shift_budget(int p_budget, const String &p_zero_hint);

    // A room can ask to be consulted before each shift. The guard is called
    // with the time about to be entered and returns a message to refuse the
    // shift, or an empty string to allow it. Pass an empty Callable to remove.
    void set_shift_guard(const Callable &p_guard);
    // Makes the next shift lead to one particular time. Works once; -1 cancels it.
    void set_next_shift(int p_timeline);
    int get_shift_budget() const;
    int get_total_shifts() const;

    void set_date(int p_timeline, const String &p_text);
    String get_date(int p_timeline) const;

    void set_shift_cooldown(double p_seconds);
    double get_shift_cooldown() const;

    static TimelineController *get_singleton();
};

} // namespace godot
