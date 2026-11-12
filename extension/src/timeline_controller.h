#pragma once
#include <godot_cpp/classes/canvas_layer.hpp>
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

    // Minimum time between two player shifts, in seconds. Stops key mashing
    // and gives each shift's visual feedback time to read.
    double shift_cooldown = 0.25;
    double cooldown_remaining = 0.0;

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

    void set_shift_cooldown(double p_seconds);
    double get_shift_cooldown() const;

    static TimelineController *get_singleton();
};

} // namespace godot
