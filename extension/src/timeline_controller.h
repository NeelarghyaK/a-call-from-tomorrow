#pragma once
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/label.hpp>
#include "timeline.h"

namespace godot {

// Central authority for the active timeline state.
// Lives in main.tscn as a CanvasLayer so the HUD label is always screen-space.
// Registers itself as an Engine singleton so any C++ class can reach it via
// TimelineController::get_singleton() without arbitrary node-path lookups.
class TimelineController : public CanvasLayer {
    GDCLASS(TimelineController, CanvasLayer)

private:
    Timeline current_timeline = TIMELINE_PRESENT;
    Label *timeline_label = nullptr;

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
    void cycle_timeline();

    static TimelineController *get_singleton();
};

} // namespace godot
