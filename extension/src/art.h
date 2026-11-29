#pragma once
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

// All of the game's pictures are drawn in code from flat shapes, so there are
// no image files to keep in step with the scenes.
namespace art {

// Draws the picture called `kind`, centred on the canvas item's origin and
// roughly 40 pixels across. `accent` is the colour of the part that shows
// state (a screen, a lamp); `on` switches the picture to its active look.
// To draw somewhere else or at another size, call draw_set_transform() first.
// `level` runs from 0 to 1 for pictures that move: how far a door has slid
// open, how many keys of a keypad have been pressed, how far a dial has turned.
void draw(CanvasItem *canvas, const String &kind, const Color &accent, bool on, float level = 0.0f);

// Draws the player. `facing` is 0 down, 1 up, 2 left, 3 right; `phase` is the
// walk cycle in radians (0 while standing still); `time` is seconds since the
// start, for the idle motion (breathing, blinking, the scarf); `working` raises
// an arm, for when the player is operating something.
void draw_person(CanvasItem *canvas, int facing, float phase, float time, bool working);

// Draws Rin's mother, facing the camera. `time` is as above.
void draw_mother(CanvasItem *canvas, float time);

// Draws Rin at six years old, as he is in the photo. He stands still, on the
// same ground line as the others. Drawn 22 units to the right of his mother
// and at the same size, he is holding her hand.
void draw_young_rin(CanvasItem *canvas);

} // namespace art

// A node that shows one picture. Game objects change its `color` and `on`
// to show their state; they never need to know how the picture is drawn.
class Art : public Node2D {
    GDCLASS(Art, Node2D)

private:
    String kind;
    Color color = Color(0.0f, 0.9f, 0.9f, 1.0f);
    bool on = false;
    float level = 0.0f;

protected:
    static void _bind_methods();

public:
    void _draw() override;

    void set_kind(const String &p_kind);
    String get_kind() const;
    void set_color(const Color &p_color);
    Color get_color() const;
    void set_on(bool p_on);
    bool is_on() const;
    void set_level(float p_level);
    float get_level() const;
};

} // namespace godot
