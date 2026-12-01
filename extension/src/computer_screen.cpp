#include "computer_screen.h"
#include "pen.h"
#include <godot_cpp/classes/property_tweener.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;
using namespace godot::pen;

static const double ON_SECONDS = 0.2;
static const double TYPE_SECONDS = 0.5;
static const float FRAME = 22.0f;  // the plastic round the picture
static const float CHIN = 40.0f;   // and below it
static const Color CYAN(0.2f, 0.95f, 0.95f, 1.0f);
static const Color RUST(0.5f, 0.28f, 0.16f, 1.0f);

void ComputerScreen::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_old", "old"), &ComputerScreen::set_old);
    ClassDB::bind_method(D_METHOD("is_old"), &ComputerScreen::is_old);
    ClassDB::bind_method(D_METHOD("turn_on", "text"), &ComputerScreen::turn_on);
}

void ComputerScreen::_process(double delta) {
    if (!is_visible_in_tree()) return;
    time += (float)delta;
    queue_redraw();
}

void ComputerScreen::_draw() {
    const Pen p{ this };
    const float w = get_size().x;
    const float h = get_size().y;
    const Color body = old ? METAL_DARK.lerp(RUST, 0.22f) : METAL;

    // The stand, then the monitor.
    p.shadow(w * 0.5f, h + 34, 150, 12);
    p.box(w * 0.5f - 34, h - 4, 68, 28, body.darkened(0.25f));
    p.box(w * 0.5f - 110, h + 20, 220, 12, body.darkened(0.1f));
    p.shade(-3, -3, w + 6, h + 6, 17, OUTLINE, OUTLINE);
    p.shade(0, 0, w, h, 14, body.lightened(0.16f), body.darkened(0.22f));
    p.rect(14, 2, w - 28, 1.5f, Pen::with_a(body.lightened(0.5f), 0.7f));

    // The picture.
    const float x = FRAME;
    const float y = FRAME;
    const float sw = w - 2.0f * FRAME;
    const float sh = h - FRAME - CHIN;
    p.shade(x - 4, y - 4, sw + 8, sh + 8, 10, HOLE, HOLE);
    const Color top = old ? Color(0.03f, 0.10f, 0.11f, 1.0f) : Color(0.03f, 0.15f, 0.18f, 1.0f);
    p.shade(x, y, sw, sh, 8, top, Color(0.01f, 0.05f, 0.07f, 1.0f));
    for (float line = y + 3.0f; line < y + sh - 2.0f; line += 4.0f) {
        p.rect(x + 2, line, sw - 4, 1.0f, Color(0, 0, 0, 0.2f));
    }
    // A faint band of light that drifts slowly down.
    const float band = 46.0f;
    const float at = y + Math::fmod(time * 30.0f, sh - band);
    p.shade(x + 2, at, sw - 4, band * 0.5f, 0, with_alpha(CYAN, 0.0f), with_alpha(CYAN, 0.04f));
    p.shade(x + 2, at + band * 0.5f, sw - 4, band * 0.5f, 0, with_alpha(CYAN, 0.04f), with_alpha(CYAN, 0.0f));
    // Light on the glass.
    draw_colored_polygon(points({ x + sw * 0.72f, y + 2, x + sw * 0.86f, y + 2, x + sw * 0.62f, y + sh - 2, x + sw * 0.48f, y + sh - 2 }),
        Color(1, 1, 1, 0.02f));

    // Waiting for a command. It fades in and out about once every two seconds.
    const float blink = 0.5f + 0.5f * Math::sin(time * 3.0f);
    const float cy = y + sh - 24.0f;
    const Color prompt = with_alpha(CYAN, old ? 0.45f : 0.7f);
    draw_polyline(points({ x + 22, cy, x + 28, cy + 5, x + 22, cy + 10 }), prompt, 2.0f, true);
    p.rect(x + 36, cy - 1, 9, 13, Pen::with_a(prompt, 0.25f + 0.75f * blink));

    // Buttons and the power light.
    const float chin = h - CHIN * 0.5f + 2.0f;
    for (int i = 0; i < 4; i++) {
        p.box(FRAME + 6 + i * 26.0f, chin - 4, 18, 8, body.darkened(0.3f));
    }
    const Color light = old ? GOLD : GREEN;
    p.dot(w - FRAME - 12, chin, 9, with_alpha(light, 0.16f));
    p.dot(w - FRAME - 12, chin, 4, light);

    if (old) {
        // Rust on the corners, and a crack in the glass, away from the words.
        p.oval(12, h - 14, 9, 6, with_alpha(RUST, 0.75f));
        p.oval(20, h - 8, 10, 4, with_alpha(RUST, 0.6f));
        p.oval(w - 14, 12, 8, 6, with_alpha(RUST, 0.7f));
        p.oval(w - 8, 24, 4, 9, with_alpha(RUST, 0.55f));
        p.oval(w * 0.5f + 60, h - 6, 24, 3, with_alpha(RUST, 0.5f));
        const float ex = x + sw;
        const float ey = y + sh;
        const Color crack(0.75f, 0.95f, 1.0f, 0.4f);
        draw_polyline(points({ ex, ey - 92, ex - 24, ey - 76, ex - 34, ey - 52, ex - 62, ey - 40, ex - 74, ey }), crack, 1.5f, true);
        draw_polyline(points({ ex - 34, ey - 52, ex - 16, ey - 36, ex, ey - 32 }), crack, 1.0f, true);
        draw_polyline(points({ ex - 62, ey - 40, ex - 88, ey - 46 }), crack, 1.0f, true);
        draw_polyline(points({ ex - 16, ey - 36, ex - 24, ey - 14, ex - 18, ey }), crack, 1.0f, true);
    }
}

void ComputerScreen::set_old(bool p_old) {
    old = p_old;
    queue_redraw();
}

bool ComputerScreen::is_old() const { return old; }

void ComputerScreen::turn_on(Label *text) {
    if (tween.is_valid()) tween->kill();
    set_pivot_offset(get_size() * 0.5f);
    set_scale(Vector2(1.0f, 0.03f));
    tween = create_tween();
    tween->tween_property(this, NodePath("scale"), Vector2(1, 1), ON_SECONDS)
        ->set_trans(Tween::TRANS_QUAD)->set_ease(Tween::EASE_OUT);
    if (text) {
        text->set_visible_ratio(0.0f);
        tween->tween_property(text, NodePath("visible_ratio"), 1.0, TYPE_SECONDS);
    }
}
