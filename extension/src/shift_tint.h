#pragma once
#include <godot_cpp/classes/canvas_modulate.hpp>
#include "timeline.h"

namespace godot {

// Tints the whole game world according to the active time, so a shift is
// something the player sees: the Past is red-shifted (warm amber), the
// Future blue-shifted (cool violet), the Present neutral. A CanvasModulate
// only affects the world canvas, so HUD layers keep their own colours.
// Purely visual: it never affects gameplay state.
class ShiftTint : public CanvasModulate {
    GDCLASS(ShiftTint, CanvasModulate)

private:
    double fade_seconds = 0.2;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _on_timeline_changed(int timeline);

    static Color tint_for(Timeline timeline);

    void set_fade_seconds(double p_seconds);
    double get_fade_seconds() const;
};

} // namespace godot
