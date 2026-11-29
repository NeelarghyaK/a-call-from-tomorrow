#pragma once
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>

namespace godot {

// What a voice message looks like: how damaged it is, and where.
struct VoiceSignal {
    float glitch = 0.0f;       // 0 is clear; towards 1, more of it breaks up
    PackedVector2Array gaps;   // parts that are missing (story_text::gaps)
    int gaps_filled = 0;       // how many of those have been filled in, in gold
    Color color = Color(0.7f, 0.6f, 1.0f, 1.0f);
};

namespace art {

// Draws a glowing sound wave across `area`. Missing parts are static, and
// glitches tear pieces out of line for a moment. `time` is in seconds.
void draw_wave(CanvasItem *canvas, const Rect2 &area, float time, const VoiceSignal &signal);

} // namespace art

// A sound wave for use in a layout, such as the log display.
class VoiceWave : public Control {
    GDCLASS(VoiceWave, Control)

private:
    VoiceSignal signal;
    float time = 0.0f;

protected:
    static void _bind_methods();

public:
    void _process(double delta) override;
    void _draw() override;

    void set_signal(const VoiceSignal &p_signal);
};

} // namespace godot
