#include "note_paper.h"
#include "pen.h"
#include <godot_cpp/classes/property_tweener.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;
using namespace godot::pen;

static const double POP_SECONDS = 0.22;
static const float CORNER = 34.0f;  // the folded corner
static const Color OLD_PAPER(0.85f, 0.76f, 0.58f, 1.0f);
static const Color STAIN(0.45f, 0.3f, 0.14f, 1.0f);

void NotePaper::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_old", "old"), &NotePaper::set_old);
    ClassDB::bind_method(D_METHOD("is_old"), &NotePaper::is_old);
    ClassDB::bind_method(D_METHOD("pop_up"), &NotePaper::pop_up);
}

void NotePaper::_draw() {
    const Pen p{ this };
    const float w = get_size().x;
    const float h = get_size().y;
    const Color paper = old ? OLD_PAPER : PAPER;

    // Its shadow, and the sheet with one corner folded over.
    for (int i = 4; i >= 1; i--) {
        const float s = i * 4.0f;
        p.shade(6.0f - s, 10.0f - s, w + 2.0f * s, h + 2.0f * s, s, Color(0, 0, 0, 0.1f), Color(0, 0, 0, 0.1f));
    }
    PackedColorArray colors;
    for (int i = 0; i < 5; i++) colors.push_back(i < 2 ? paper.lightened(0.15f) : paper.darkened(0.06f));
    draw_polygon(points({ 0, 0, w, 0, w, h - CORNER, w - CORNER, h, 0, h }), colors);

    if (old) {
        // Darker towards the edges.
        for (int i = 0; i < 5; i++) {
            const float t = 4.0f + i * 5.0f;
            const Color tint = with_alpha(STAIN, 0.045f);
            p.rect(0, 0, w, t, tint);
            p.rect(0, h - t, w - CORNER, t, tint);
            p.rect(0, 0, t, h, tint);
            p.rect(w - t, 0, t, h - CORNER, tint);
        }
        // Where a mug once stood, and a few spots. Faint, and away from the words.
        draw_arc(Vector2(w - 96, h - 74), 42, 0.4f, 5.6f, 48, with_alpha(STAIN, 0.2f), 4.0f, true);
        draw_arc(Vector2(w - 95, h - 73), 38, 1.0f, 4.4f, 40, with_alpha(STAIN, 0.12f), 2.0f, true);
        p.oval(54, h - 46, 22, 14, with_alpha(STAIN, 0.1f));
        p.oval(60, h - 48, 12, 8, with_alpha(STAIN, 0.1f));
        p.dot(88, h - 30, 3, with_alpha(STAIN, 0.2f));
        p.dot(w - 40, 60, 4, with_alpha(STAIN, 0.14f));
        // Creases, from being folded twice.
        p.line(0, h * 0.5f, w, h * 0.5f, with_alpha(STAIN, 0.22f), 1.5f);
        p.line(0, h * 0.5f + 1.5f, w, h * 0.5f + 1.5f, Color(1, 1, 1, 0.22f), 1.5f);
        p.line(w * 0.5f, 0, w * 0.5f, h, with_alpha(STAIN, 0.16f), 1.5f);
        p.line(w * 0.5f + 1.5f, 0, w * 0.5f + 1.5f, h, Color(1, 1, 1, 0.18f), 1.5f);
    }

    draw_polyline(points({ 0, 0, w, 0, w, h - CORNER, w - CORNER, h, 0, h, 0, 0 }), paper.darkened(0.45f), 1.5f, true);
    draw_colored_polygon(points({ w, h - CORNER, w - CORNER, h, w - CORNER + 4, h - CORNER + 4 }), paper.darkened(0.2f));
    draw_polyline(points({ w, h - CORNER, w - CORNER + 4, h - CORNER + 4, w - CORNER, h }), paper.darkened(0.45f), 1.0f, true);

    // The strip of tape that held it up.
    const Color tape = old ? Color(0.72f, 0.6f, 0.36f, 0.75f) : Color(0.97f, 0.95f, 0.78f, 0.8f);
    draw_colored_polygon(points({ w * 0.5f - 56, -13, w * 0.5f + 54, -17, w * 0.5f + 56, 13, w * 0.5f - 54, 17 }), tape);
}

void NotePaper::set_old(bool p_old) {
    old = p_old;
    queue_redraw();
}

bool NotePaper::is_old() const { return old; }

void NotePaper::pop_up() {
    if (tween.is_valid()) tween->kill();
    set_pivot_offset(get_size() * 0.5f);
    set_scale(Vector2(0.8f, 0.8f));
    set_rotation(-0.07f);
    set_modulate(Color(1, 1, 1, 0));
    tween = create_tween();
    tween->set_parallel(true);
    tween->set_ease(Tween::EASE_OUT);
    tween->tween_property(this, NodePath("scale"), Vector2(1, 1), POP_SECONDS)->set_trans(Tween::TRANS_BACK);
    tween->tween_property(this, NodePath("rotation"), 0.0, POP_SECONDS)->set_trans(Tween::TRANS_QUAD);
    tween->tween_property(this, NodePath("modulate"), Color(1, 1, 1, 1), POP_SECONDS * 0.6);
}
