#include "art.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>

using namespace godot;

namespace {

const float PI = 3.14159265f;
const float TAU = 6.28318531f;

const Color OUTLINE(0.04f, 0.05f, 0.08f, 1.0f);
const Color METAL(0.36f, 0.4f, 0.46f, 1.0f);
const Color METAL_DARK(0.22f, 0.25f, 0.3f, 1.0f);
const Color METAL_LIGHT(0.62f, 0.67f, 0.74f, 1.0f);
const Color HOLE(0.06f, 0.07f, 0.1f, 1.0f);
const Color PAPER(0.92f, 0.9f, 0.82f, 1.0f);
const Color INK(0.3f, 0.32f, 0.38f, 1.0f);
const Color WOOD(0.52f, 0.37f, 0.23f, 1.0f);
const Color WOOD_DARK(0.34f, 0.23f, 0.14f, 1.0f);
const Color GOLD(0.98f, 0.8f, 0.25f, 1.0f);
const Color GREEN(0.2f, 0.9f, 0.45f, 1.0f);
const Color SKIN(0.94f, 0.76f, 0.6f, 1.0f);
const Color HAIR(0.25f, 0.16f, 0.1f, 1.0f);
const Color SUIT(0.1f, 0.62f, 0.7f, 1.0f);
const Color SUIT_DARK(0.06f, 0.42f, 0.5f, 1.0f);
const Color BOOT(0.12f, 0.13f, 0.17f, 1.0f);

// Small drawing helpers. A "box" is a filled rectangle with a dark outline.
struct Pen {
    CanvasItem *c;

    void rect(float x, float y, float w, float h, const Color &col) const {
        c->draw_rect(Rect2(x, y, w, h), col);
    }
    void box(float x, float y, float w, float h, const Color &col) const {
        rect(x - 1.5f, y - 1.5f, w + 3.0f, h + 3.0f, OUTLINE);
        rect(x, y, w, h, col);
    }
    void dot(float x, float y, float r, const Color &col) const {
        c->draw_circle(Vector2(x, y), r, col);
    }
    void ball(float x, float y, float r, const Color &col) const {
        dot(x, y, r + 1.5f, OUTLINE);
        dot(x, y, r, col);
    }
    void line(float x1, float y1, float x2, float y2, const Color &col, float w = 2.0f) const {
        c->draw_line(Vector2(x1, y1), Vector2(x2, y2), col, w);
    }
    void oval(float x, float y, float rx, float ry, const Color &col) const {
        PackedVector2Array pts;
        for (int i = 0; i < 20; i++) {
            float a = (float)i / 20.0f * TAU;
            pts.push_back(Vector2(x + Math::cos(a) * rx, y + Math::sin(a) * ry));
        }
        c->draw_colored_polygon(pts, col);
    }
    void poly(const PackedVector2Array &pts, const Color &col, bool outlined = true) const {
        c->draw_colored_polygon(pts, col);
        if (outlined) {
            PackedVector2Array closed = pts;
            closed.push_back(pts[0]);
            c->draw_polyline(closed, OUTLINE, 1.5f);
        }
    }
};

PackedVector2Array points(std::initializer_list<float> xy) {
    PackedVector2Array pts;
    for (auto it = xy.begin(); it != xy.end(); it += 2) {
        pts.push_back(Vector2(*it, *(it + 1)));
    }
    return pts;
}

// ---- Things that are read ----

void terminal(const Pen &p, const Color &accent) {
    p.box(-10, 11, 20, 4, METAL_DARK);
    p.rect(-3, 6, 6, 6, METAL_DARK);
    p.box(-17, -16, 34, 23, METAL);
    p.rect(-14, -13, 28, 17, accent.darkened(0.55f));
    p.rect(-11, -10, 16, 2, accent);
    p.rect(-11, -6, 21, 2, accent);
    p.rect(-11, -2, 11, 2, accent);
}

void note(const Pen &p, const Color &accent) {
    p.box(-12, -15, 24, 31, WOOD);
    p.rect(-9, -11, 18, 24, PAPER);
    p.box(-5, -18, 10, 5, METAL_LIGHT);
    for (int i = 0; i < 4; i++) {
        p.rect(-6, -6 + i * 5.0f, i == 3 ? 7.0f : 12.0f, 1.5f, INK);
    }
}

void logbook(const Pen &p, const Color &accent) {
    p.box(-19, -11, 38, 24, WOOD_DARK);
    p.rect(-17, -10, 16, 20, PAPER);
    p.rect(1, -10, 16, 20, PAPER);
    p.line(0, -11, 0, 12, OUTLINE, 2.0f);
    for (int i = 0; i < 4; i++) {
        p.rect(-14, -6 + i * 4.0f, 10, 1.2f, INK);
        if (i < 2) p.rect(4, -6 + i * 4.0f, 10, 1.2f, INK);
    }
    // A pen lying across the blank half of the page.
    p.line(5, 7, 15, 1, accent, 2.5f);
}

// ---- Things that are operated ----

void panel(const Pen &p, const Color &accent, float level) {
    p.box(-13, -17, 26, 34, METAL);
    p.rect(-10, -14, 20, 9, level > 0.0f ? GREEN.darkened(0.3f) : accent);
    p.rect(-10, -14, 20, 3, accent.lightened(0.35f));
    // While a code is being entered the keys are pressed in turn, and the
    // screen shows one more mark for each.
    const int pressed = (int)(level * 9.0f + 0.5f);
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            const int index = row * 3 + col;
            const bool lit = level > 0.0f && index == (pressed - 1) % 9;
            p.rect(-9 + col * 7.0f, -1 + row * 5.5f, 4, 3.5f, lit ? GOLD : METAL_LIGHT);
        }
    }
    for (int i = 0; i < pressed && i < 9; i++) {
        p.rect(-9 + i * 2.0f, -9, 1.2f, 3, PAPER);
    }
}

void door(const Pen &p, const Color &accent, float level) {
    // Two halves that slide apart: `level` 0 is shut, 1 is fully open.
    const float open = level < 0.0f ? 0.0f : (level > 1.0f ? 1.0f : level);
    const float leaf = 34.0f - 27.0f * open;
    p.box(-12, -38, 24, 76, METAL_DARK);
    p.rect(-8, -34, 16, 68, HOLE);
    p.rect(-8, -34, 16, leaf, METAL);
    p.rect(-8, 34 - leaf, 16, leaf, METAL);
    for (int i = 0; i < 3; i++) {
        const float y = 7.0f + i * 8.0f;  // distance of each rib from the outer edge
        if (y + 2.0f < leaf - 6.0f) {
            p.rect(-5, -34 + y, 10, 2, METAL_DARK);
            p.rect(-5, 32 - y, 10, 2, METAL_DARK);
        }
    }
    // The coloured bars sit on the meeting edges, so they part with the door.
    p.rect(-8, -34 + leaf - 5, 16, 3, accent);
    p.rect(-8, 34 - leaf + 2, 16, 3, accent);
    if (open <= 0.0f) {
        p.rect(-8, -1, 16, 2, OUTLINE);
    }
}

void lever_switch(const Pen &p, const Color &accent, float level) {
    p.box(-13, -15, 26, 30, METAL);
    p.ball(0, -6, 5, accent);
    p.dot(-1.5f, -7.5f, 1.5f, accent.lightened(0.6f));
    p.rect(-8, 5, 16, 5, HOLE);
    // The handle slides across while the switch is being thrown.
    p.box(-7 + level * 9.0f, 3, 5, 9, METAL_LIGHT);
}

void selector(const Pen &p, const Color &accent) {
    p.box(-19, -14, 38, 28, METAL);
    // Three outlets along the top, one per cable.
    for (int i = 0; i < 3; i++) {
        p.rect(-13 + i * 10.0f, -18, 6, 5, METAL_DARK);
    }
    p.ball(0, 1, 9, METAL_DARK);
    p.dot(0, 1, 6, accent);
    p.line(0, 1, 0, -8, OUTLINE, 3.0f);
}

void generator(const Pen &p, const Color &accent, bool on, float level) {
    p.rect(-22, 14, 6, 5, OUTLINE);
    p.rect(16, 14, 6, 5, OUTLINE);
    p.box(-20, -24, 6, 8, METAL_DARK);
    p.box(-26, -16, 52, 31, METAL);
    p.rect(-26, -16, 52, 4, METAL_LIGHT);
    for (int i = 0; i < 4; i++) {
        p.rect(-21, -8 + i * 5.0f, 16, 2, METAL_DARK);
    }
    p.ball(11, 1, 10, METAL_DARK);
    p.dot(11, 1, 7, accent);
    // Lightning bolt on the dial.
    p.poly(points({ 13, -5, 7, 2, 11, 2, 9, 7, 15, 0, 11, 0 }), (on || (level > 0.0f && (int)(level * 10.0f) % 2 == 0)) ? GOLD : METAL_DARK, false);
    if (level > 0.0f) {
        // Exhaust puffs out of the pipe as it turns over.
        p.dot(-17, -29 - level * 6.0f, 2.0f + level * 2.0f, Color(0.7f, 0.72f, 0.76f, 0.6f * (1.0f - level)));
    }
}

void dish(const Pen &p, const Color &accent, bool on) {
    p.box(-11, 11, 22, 6, METAL_DARK);
    p.box(-2, -2, 4, 13, METAL);
    p.oval(0, -6, 21.5f, 11.5f, OUTLINE);
    p.oval(0, -6, 20, 10, METAL_LIGHT);
    p.oval(0, -4, 15, 6, METAL);
    p.line(0, -4, 0, -19, OUTLINE, 2.0f);
    p.ball(0, -20, 3.5f, accent);
    if (on) {
        p.c->draw_arc(Vector2(0, -20), 8, -2.6f, -0.55f, 10, accent, 1.5f);
        p.c->draw_arc(Vector2(0, -20), 12, -2.6f, -0.55f, 12, accent, 1.5f);
    }
}

void tower(const Pen &p, const Color &accent, bool on) {
    p.box(-14, 13, 28, 5, METAL_DARK);
    p.line(-11, 13, 0, -16, OUTLINE, 4.5f);
    p.line(11, 13, 0, -16, OUTLINE, 4.5f);
    p.line(-11, 13, 0, -16, METAL_LIGHT, 2.0f);
    p.line(11, 13, 0, -16, METAL_LIGHT, 2.0f);
    p.line(-8, 5, 8, 5, METAL_LIGHT, 2.0f);
    p.line(-5, -3, 5, -3, METAL_LIGHT, 2.0f);
    p.line(-8, 5, 5, -3, METAL, 1.5f);
    p.line(8, 5, -5, -3, METAL, 1.5f);
    p.ball(0, -18, 4, accent);
    if (on) {
        for (int i = 0; i < 2; i++) {
            float r = 9.0f + i * 5.0f;
            p.c->draw_arc(Vector2(0, -18), r, -0.8f, 0.8f, 10, accent, 1.5f);
            p.c->draw_arc(Vector2(0, -18), r, PI - 0.8f, PI + 0.8f, 10, accent, 1.5f);
        }
    }
}

// ---- Places where an item is found ----

void desk(const Pen &p) {
    p.box(-19, 3, 4, 13, WOOD_DARK);
    p.box(15, 3, 4, 13, WOOD_DARK);
    p.box(-23, -8, 46, 12, WOOD);
    p.rect(-23, -8, 46, 3, WOOD.lightened(0.2f));
}

void glass_case(const Pen &p) {
    p.box(-16, 5, 32, 10, METAL_DARK);
    p.box(-14, -14, 28, 19, Color(0.45f, 0.6f, 0.7f, 1.0f));
    p.rect(-12, -12, 24, 15, Color(0.2f, 0.28f, 0.36f, 1.0f));
    p.line(-9, -3, -3, -10, Color(1, 1, 1, 0.5f), 1.5f);
}

void locker(const Pen &p, const Color &accent, bool on) {
    p.box(-14, -19, 28, 38, METAL);
    p.rect(-14, -19, 28, 3, METAL_LIGHT);
    for (int i = 0; i < 3; i++) {
        p.rect(-9, -12 + i * 4.0f, 18, 2, HOLE);
    }
    p.rect(7, 4, 3, 9, METAL_LIGHT);
    p.dot(-7, 8, 2.5f, on ? GREEN : Color(0.8f, 0.2f, 0.2f, 1.0f));
}

void wall_hook(const Pen &p) {
    p.box(-10, -14, 20, 9, METAL);
    p.dot(-6, -9.5f, 1.3f, HOLE);
    p.dot(6, -9.5f, 1.3f, HOLE);
    p.line(0, -5, 0, 8, OUTLINE, 5.0f);
    p.line(0, 8, 7, 8, OUTLINE, 5.0f);
    p.line(7, 8, 7, 3, OUTLINE, 5.0f);
    p.line(0, -5, 0, 8, METAL_LIGHT, 2.0f);
    p.line(0, 8, 7, 8, METAL_LIGHT, 2.0f);
    p.line(7, 8, 7, 3, METAL_LIGHT, 2.0f);
}

void small_box(const Pen &p) {
    p.box(-15, -6, 30, 18, WOOD);
    p.box(-16, -12, 32, 7, WOOD_DARK);
    p.box(-3, -5, 6, 7, GOLD);
    p.dot(0, -2, 1.3f, HOLE);
}

// ---- Places where an item goes ----

void lamp(const Pen &p, float x, float y, bool on) {
    p.ball(x, y, 3, on ? GREEN : Color(0.85f, 0.55f, 0.15f, 1.0f));
}

void reader(const Pen &p, bool on) {
    p.box(-12, -16, 24, 32, METAL);
    p.rect(-8, -11, 16, 4, HOLE);
    p.rect(-8, -3, 16, 8, METAL_DARK);
    p.rect(-6, -1, 12, 1.5f, METAL_LIGHT);
    p.rect(-6, 2, 8, 1.5f, METAL_LIGHT);
    lamp(p, 0, 10, on);
}

void socket(const Pen &p, bool on) {
    p.box(-15, -15, 30, 30, METAL);
    p.rect(-10, -10, 20, 20, HOLE);
    p.rect(-10, -10, 20, 2, METAL_DARK);
    lamp(p, 11, -11, on);
}

void fuse_box(const Pen &p, bool on) {
    p.box(-14, -17, 28, 34, METAL);
    p.rect(-10, -9, 20, 20, HOLE);
    p.rect(-6, -7, 12, 3, METAL_LIGHT);
    p.rect(-6, 6, 12, 3, METAL_LIGHT);
    lamp(p, 0, -13, on);
}

void key_slot(const Pen &p, bool on) {
    p.box(-12, -15, 24, 30, METAL);
    p.ball(0, 2, 7, METAL_LIGHT);
    p.dot(0, 0, 2.5f, HOLE);
    p.rect(-1.2f, 0, 2.4f, 6, HOLE);
    lamp(p, 0, -10, on);
}

// ---- Items that are carried ----

void keycard(const Pen &p) {
    p.box(-11, -7, 22, 14, Color(0.2f, 0.55f, 0.95f, 1.0f));
    p.rect(-11, -4, 22, 3, HOLE);
    p.rect(-8, 1, 6, 4, GOLD);
    p.rect(1, 2, 7, 1.5f, PAPER);
}

void crystal(const Pen &p) {
    p.poly(points({ 0, -13, 8, -4, 0, 13, -8, -4 }), Color(0.45f, 0.85f, 1.0f, 1.0f));
    p.poly(points({ 0, -13, 0, 13, -8, -4 }), Color(0.75f, 0.95f, 1.0f, 1.0f), false);
    p.line(-8, -4, 8, -4, Color(1, 1, 1, 0.7f), 1.0f);
}

void battery(const Pen &p) {
    p.box(-3, -13, 6, 3, METAL_LIGHT);
    p.box(-7, -10, 14, 22, METAL_DARK);
    for (int i = 0; i < 3; i++) {
        p.rect(-5, 6 - i * 6.0f, 10, 4, GREEN);
    }
}

void fuse(const Pen &p) {
    p.box(-4, -9, 8, 18, Color(0.8f, 0.9f, 0.95f, 1.0f));
    p.line(0, -8, 0, 8, GOLD, 1.5f);
    p.box(-5, -12, 10, 5, METAL_LIGHT);
    p.box(-5, 7, 10, 5, METAL_LIGHT);
}

void badge(const Pen &p) {
    p.box(-2, -14, 4, 4, METAL_LIGHT);
    p.box(-9, -10, 18, 22, PAPER);
    p.rect(-9, -10, 18, 5, Color(0.85f, 0.25f, 0.25f, 1.0f));
    p.rect(-6, -3, 7, 8, SKIN);
    p.rect(-6, -3, 7, 2.5f, HAIR);
    p.rect(3, -2, 4, 1.5f, INK);
    p.rect(3, 1, 4, 1.5f, INK);
    p.rect(-6, 7, 12, 1.5f, INK);
}

void key(const Pen &p) {
    p.ball(0, -7, 6, GOLD);
    p.dot(0, -7, 2.5f, OUTLINE);
    p.box(-1.5f, -1, 3, 14, GOLD);
    p.box(1.5f, 6, 4, 2.5f, GOLD);
    p.box(1.5f, 10, 3, 2.5f, GOLD);
}

} // namespace

void art::draw(CanvasItem *canvas, const String &kind, const Color &accent, bool on, float level) {
    if (!canvas) return;
    const Pen p{ canvas };

    if (kind == "terminal") terminal(p, accent);
    else if (kind == "note") note(p, accent);
    else if (kind == "logbook") logbook(p, accent);
    else if (kind == "panel") panel(p, accent, level);
    else if (kind == "door") door(p, accent, level);
    else if (kind == "switch") lever_switch(p, accent, level);
    else if (kind == "selector") selector(p, accent);
    else if (kind == "generator") generator(p, accent, on, level);
    else if (kind == "receiver") dish(p, accent, on || level > 0.0f);
    else if (kind == "transmitter") tower(p, accent, on || level > 0.0f);
    else if (kind == "desk") desk(p);
    else if (kind == "case") glass_case(p);
    else if (kind == "locker") locker(p, accent, on);
    else if (kind == "hook") wall_hook(p);
    else if (kind == "box") small_box(p);
    else if (kind == "reader") reader(p, on);
    else if (kind == "socket") socket(p, on);
    else if (kind == "fusebox") fuse_box(p, on);
    else if (kind == "keyslot") key_slot(p, on);
    // Items are named by their item id, so two ids have a plainer alias.
    else if (kind == "keycard") keycard(p);
    else if (kind == "crystal" || kind == "lens") crystal(p);
    else if (kind == "battery" || kind == "cell") battery(p);
    else if (kind == "fuse") fuse(p);
    else if (kind == "badge") badge(p);
    else if (kind == "key") key(p);
    else if (!kind.is_empty()) {
        // Unknown name: draw a plain marker so the mistake is visible.
        p.box(-10, -10, 20, 20, accent);
    }
}

void art::draw_person(CanvasItem *canvas, int facing, float phase) {
    if (!canvas) return;
    const Pen p{ canvas };

    const float swing = Math::sin(phase);
    const float bob = -Math::abs(swing) * 1.5f;
    const bool sideways = facing == 2 || facing == 3;
    const float side = facing == 2 ? -1.0f : 1.0f;

    p.oval(0, 15, 11, 4, Color(0, 0, 0, 0.35f));

    // Legs: walking up or down they take turns stepping forward; walking
    // sideways they scissor.
    float left_x = -6.0f, right_x = 1.0f, left_len = 10.0f, right_len = 10.0f;
    if (sideways) {
        left_x = -2.5f + swing * 4.0f;
        right_x = -2.5f - swing * 4.0f;
    } else {
        left_len += swing * 2.5f;
        right_len -= swing * 2.5f;
    }
    p.box(left_x, 4 + bob, 5, left_len, SUIT_DARK);
    p.rect(left_x, 4 + bob + left_len - 3, 5, 3, BOOT);
    p.box(right_x, 4 + bob, 5, right_len, SUIT_DARK);
    p.rect(right_x, 4 + bob + right_len - 3, 5, 3, BOOT);

    // Arms swing against the legs.
    const float arm_l = sideways ? 0.0f : -swing * 2.0f;
    const float arm_r = sideways ? 0.0f : swing * 2.0f;
    if (!sideways) {
        p.box(-11.5f, -9 + bob + arm_l, 3.5f, 11, SUIT_DARK);
        p.dot(-9.7f, 3.5f + bob + arm_l, 2.2f, SKIN);
        p.box(8, -9 + bob + arm_r, 3.5f, 11, SUIT_DARK);
        p.dot(9.7f, 3.5f + bob + arm_r, 2.2f, SKIN);
    }

    // Body, with a belt and a shoulder patch.
    const float body_w = sideways ? 11.0f : 16.0f;
    p.box(-body_w * 0.5f, -10 + bob, body_w, 15, SUIT);
    p.rect(-body_w * 0.5f, 1 + bob, body_w, 2, BOOT);
    if (facing == 0) {
        p.rect(2, -7 + bob, 4, 3, GOLD);
    } else if (facing == 1) {
        p.rect(-5, -8 + bob, 10, 9, SUIT_DARK);  // backpack
    }
    if (sideways) {
        p.box(-1.75f + swing * 3.0f, -8 + bob, 3.5f, 11, SUIT_DARK);
        p.dot(swing * 3.0f, 4.5f + bob, 2.2f, SKIN);
    }

    // Head: hair all round, then the face on the side being looked at.
    p.ball(0, -18 + bob, 8, HAIR);
    if (facing != 1) {
        const float fx = sideways ? side * 3.0f : 0.0f;
        p.oval(fx, -16.5f + bob, sideways ? 5.5f : 6.5f, 5.5f, SKIN);
        if (sideways) {
            p.dot(side * 5.0f, -17 + bob, 1.2f, OUTLINE);
        } else {
            p.dot(-2.6f, -17 + bob, 1.2f, OUTLINE);
            p.dot(2.6f, -17 + bob, 1.2f, OUTLINE);
        }
    }
}

void Art::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_kind", "kind"), &Art::set_kind);
    ClassDB::bind_method(D_METHOD("get_kind"), &Art::get_kind);
    ClassDB::bind_method(D_METHOD("set_color", "color"), &Art::set_color);
    ClassDB::bind_method(D_METHOD("get_color"), &Art::get_color);
    ClassDB::bind_method(D_METHOD("set_on", "on"), &Art::set_on);
    ClassDB::bind_method(D_METHOD("is_on"), &Art::is_on);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "kind"), "set_kind", "get_kind");
    ADD_PROPERTY(PropertyInfo(Variant::COLOR, "color"), "set_color", "get_color");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "on"), "set_on", "is_on");
    ClassDB::bind_method(D_METHOD("set_level", "level"), &Art::set_level);
    ClassDB::bind_method(D_METHOD("get_level"), &Art::get_level);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "level", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_level", "get_level");
}

void Art::_draw() {
    art::draw(this, kind, color, on, level);
}

void Art::set_kind(const String &p_kind) { kind = p_kind; queue_redraw(); }
String Art::get_kind() const { return kind; }
void Art::set_color(const Color &p_color) { color = p_color; queue_redraw(); }
Color Art::get_color() const { return color; }
void Art::set_on(bool p_on) { on = p_on; queue_redraw(); }
bool Art::is_on() const { return on; }

void Art::set_level(float p_level) { level = p_level; queue_redraw(); }
float Art::get_level() const { return level; }
