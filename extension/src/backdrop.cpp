#include "backdrop.h"
#include "pen.h"
#include "timeline_controller.h"
#include <godot_cpp/core/class_db.hpp>

using namespace godot;
using namespace godot::pen;

namespace {

const Color WARM(1.0f, 0.85f, 0.5f, 1.0f);
const Color VIOLET(0.72f, 0.5f, 1.0f, 1.0f);
const Color VIOLET_HOT(0.92f, 0.8f, 1.0f, 1.0f);
const Color LEAF(0.3f, 0.7f, 0.35f, 1.0f);
const Color LEAF_DARK(0.18f, 0.48f, 0.26f, 1.0f);
const Color DEAD(0.42f, 0.33f, 0.24f, 1.0f);
const Color SCREEN(0.25f, 0.9f, 0.85f, 1.0f);

// A small repeatable random number source: the same seed always gives the
// same room, so nothing moves between visits.
struct Dice {
    uint32_t state;
    explicit Dice(uint32_t seed) : state(seed * 2654435761u + 12345u) {}
    float roll() {  // 0..1
        state = state * 1664525u + 1013904223u;
        return (float)((state >> 8) & 0xFFFF) / 65535.0f;
    }
    float range(float lo, float hi) { return lo + (hi - lo) * roll(); }
};

// ---------- Backdrop parts ----------

void floor_tiles(const Pen &p, const Vector2 &half, int seed) {
    Dice dice(seed);
    const float cell = 48.0f;
    for (float y = -half.y; y < half.y; y += cell) {
        for (float x = -half.x; x < half.x; x += cell) {
            const float r = dice.roll();
            // The last row and column are cut off at the wall.
            const float w = MIN(cell, half.x - x) - 2;
            const float h = MIN(cell, half.y - y) - 2;
            if (r > 0.78f) {
                p.rect(x + 1, y + 1, w, h, Color(1, 1, 1, 0.035f));
            } else if (r < 0.2f) {
                p.rect(x + 1, y + 1, w, h, Color(0, 0, 0, 0.08f));
            }
            if (r > 0.94f && w > cell - 3 && h > cell - 3) {
                // A floor vent.
                for (int i = 0; i < 4; i++) {
                    p.rect(x + 10, y + 12 + i * 7.0f, cell - 20, 2.5f, Color(0, 0, 0, 0.28f));
                }
            }
        }
    }
}

void wall_shadows(const Pen &p, const Vector2 &half) {
    const float alphas[3] = { 0.26f, 0.16f, 0.08f };
    for (int i = 0; i < 3; i++) {
        const float d = i * 7.0f;
        const Color c(0, 0, 0, alphas[i]);
        p.rect(-half.x, -half.y + d, half.x * 2, 7, c);
        p.rect(-half.x + d, -half.y, 7, half.y * 2, c);
        p.rect(half.x - d - 7, -half.y, 7, half.y * 2, Color(0, 0, 0, alphas[i] * 0.6f));
        p.rect(-half.x, half.y - d - 7, half.x * 2, 7, Color(0, 0, 0, alphas[i] * 0.5f));
    }
}

// Panel seams, rivets and a lit top edge on the four walls. The walls are
// 24 pixels thick and sit just outside the floor.
void wall_panels(const Pen &p, const Vector2 &half) {
    const float t = 24.0f;
    const Color seam(0, 0, 0, 0.3f);
    const Color lit(1, 1, 1, 0.22f);
    const Color rivet(0, 0, 0, 0.35f);
    for (float x = -half.x - t + 40.0f; x < half.x + t; x += 64.0f) {
        p.rect(x, -half.y - t, 2, t, seam);
        p.rect(x, half.y, 2, t, seam);
        p.dot(x + 9, -half.y - t * 0.5f, 1.6f, rivet);
        p.dot(x + 9, half.y + t * 0.5f, 1.6f, rivet);
    }
    for (float y = -half.y + 30.0f; y < half.y; y += 64.0f) {
        p.rect(-half.x - t, y, t, 2, seam);
        p.rect(half.x, y, t, 2, seam);
        p.dot(-half.x - t * 0.5f, y + 9, 1.6f, rivet);
        p.dot(half.x + t * 0.5f, y + 9, 1.6f, rivet);
    }
    p.rect(-half.x - t, -half.y - t, half.x * 2 + t * 2, 3, lit);
    p.rect(-half.x - t, -half.y - t, 3, half.y * 2 + t * 2, lit);
    p.rect(-half.x, -half.y - 4, half.x * 2, 4, Color(0, 0, 0, 0.3f));
    p.rect(-half.x, half.y, half.x * 2, 4, Color(0, 0, 0, 0.3f));
    p.rect(-half.x - 4, -half.y, 4, half.y * 2, Color(0, 0, 0, 0.3f));
    p.rect(half.x, -half.y, 4, half.y * 2, Color(0, 0, 0, 0.3f));
}

// Three lamps on the top wall. `glow` is the colour of the light they throw,
// with its alpha as the brightness; zero alpha draws a dead lamp.
void ceiling_lamps(const Pen &p, const Vector2 &half, const Color &glow, float flicker_one) {
    for (int i = 0; i < 3; i++) {
        const float x = (i - 1) * half.x * 0.62f;
        float a = glow.a;
        if (i == 1) a *= flicker_one;
        p.box(x - 16, -half.y - 15, 32, 7, METAL_DARK);
        p.rect(x - 13, -half.y - 9, 26, 3, a > 0.01f ? with_alpha(glow, 1.0f) : Color(0.2f, 0.22f, 0.26f, 1.0f));
        if (a <= 0.01f) continue;
        // Two nested cones of light spreading down the floor.
        p.poly(points({ x - 16, -half.y, x + 16, -half.y, x + 120, -half.y + 300, x - 120, -half.y + 300 }),
            with_alpha(glow, a * 0.5f), false);
        p.poly(points({ x - 12, -half.y, x + 12, -half.y, x + 60, -half.y + 190, x - 60, -half.y + 190 }),
            with_alpha(glow, a * 0.6f), false);
    }
}

// Yellow and black warning stripes on the floor in front of each side door.
void door_markings(const Pen &p, const Vector2 &half, float alpha) {
    for (int sgn = -1; sgn <= 1; sgn += 2) {
        const float x = sgn * (half.x - 9.0f) - 5.0f;
        for (int i = 0; i < 8; i++) {
            p.rect(x, -56 + i * 14.0f, 10, 7, Color(0.95f, 0.78f, 0.15f, alpha));
            p.rect(x, -49 + i * 14.0f, 10, 7, Color(0.05f, 0.05f, 0.07f, alpha));
        }
    }
}

// The same cracks every time, so the Present and the Future agree on them.
void cracks(const Pen &p, const Vector2 &half, int seed, bool glowing, float pulse) {
    Dice dice(seed + 77);
    for (int n = 0; n < 6; n++) {
        Vector2 at(dice.range(-half.x + 40, half.x - 40), dice.range(-half.y + 40, half.y - 40));
        float angle = dice.range(0.0f, TAU);
        PackedVector2Array line;
        line.push_back(at);
        const int steps = 4 + (int)(dice.roll() * 4.0f);
        for (int i = 0; i < steps; i++) {
            angle += dice.range(-0.9f, 0.9f);
            at += Vector2(Math::cos(angle), Math::sin(angle)) * dice.range(14.0f, 32.0f);
            at.x = CLAMP(at.x, -half.x + 6, half.x - 6);
            at.y = CLAMP(at.y, -half.y + 6, half.y - 6);
            line.push_back(at);
        }
        if (glowing) {
            p.c->draw_polyline(line, with_alpha(VIOLET, 0.16f + 0.1f * pulse), 7.0f);
            p.c->draw_polyline(line, with_alpha(VIOLET, 0.55f), 2.5f);
            p.c->draw_polyline(line, with_alpha(VIOLET_HOT, 0.6f + 0.3f * pulse), 1.0f);
        } else {
            p.c->draw_polyline(line, Color(0, 0, 0, 0.5f), 1.8f);
        }
    }
}

void litter(const Pen &p, const Vector2 &half, int seed) {
    Dice dice(seed + 301);
    for (int i = 0; i < 5; i++) {
        p.oval(dice.range(-half.x + 50, half.x - 50), dice.range(-half.y + 40, half.y - 40),
            dice.range(18, 40), dice.range(8, 16), Color(0, 0, 0, 0.13f));
    }
    for (int i = 0; i < 46; i++) {
        const float x = dice.range(-half.x + 8, half.x - 8);
        const float y = dice.range(-half.y + 8, half.y - 8);
        const float s = dice.range(1.5f, 4.0f);
        p.rect(x, y, s, s * dice.range(0.5f, 1.2f),
            dice.roll() > 0.5f ? Color(0, 0, 0, 0.4f) : Color(1, 1, 1, 0.14f));
    }
}

// Pieces of the floor that have come loose from time and drift upward.
void shards(const Pen &p, const Vector2 &half, int seed, float time) {
    Dice dice(seed + 900);
    for (int i = 0; i < 12; i++) {
        const float x = dice.range(-half.x + 20, half.x - 20);
        const float y0 = dice.range(-half.y, half.y);
        const float speed = dice.range(5.0f, 14.0f);
        const float size = dice.range(3.0f, 7.5f);
        const float spin = dice.range(-1.2f, 1.2f);
        const float span = half.y * 2.0f;
        float y = y0 - Math::fmod(time * speed, span);
        if (y < -half.y) y += span;
        // Fade in and out at the ends of the climb so nothing pops.
        const float edge = MIN(y + half.y, half.y - y) / 40.0f;
        const float a = CLAMP(edge, 0.0f, 1.0f);
        const float rot = time * spin + i;
        PackedVector2Array tri;
        for (int k = 0; k < 3; k++) {
            const float ang = rot + k * TAU / 3.0f;
            tri.push_back(Vector2(x + Math::cos(ang) * size, y + Math::sin(ang) * size * 0.7f));
        }
        p.oval(x, y + size + 5, size, size * 0.3f, Color(0, 0, 0, 0.18f * a));
        p.poly(tri, with_alpha(VIOLET, 0.55f * a), false);
        p.c->draw_line(tri[0], tri[1], with_alpha(VIOLET_HOT, 0.8f * a), 1.0f);
    }
}

// Slow rings that spread from a point and fade, where time is thin.
void ripples(const Pen &p, const Vector2 &half, int seed, float time) {
    Dice dice(seed + 1500);
    for (int i = 0; i < 2; i++) {
        const Vector2 at(dice.range(-half.x + 110, half.x - 110), dice.range(-60.0f, 60.0f));
        for (int ring = 0; ring < 3; ring++) {
            const float t = Math::fmod(time * 0.22f + ring / 3.0f + i * 0.4f, 1.0f);
            const float r = 10.0f + t * 70.0f;
            PackedVector2Array pts;
            for (int k = 0; k <= 40; k++) {
                const float ang = k / 40.0f * TAU;
                pts.push_back(at + Vector2(Math::cos(ang) * r, Math::sin(ang) * r * 0.45f));
            }
            p.c->draw_polyline(pts, with_alpha(VIOLET, (1.0f - t) * 0.4f), 1.5f);
        }
    }
}

// ---------- Decor pictures ----------
// Each takes the time it is drawn in: 0 Past, 1 Present, 2 Future.

void plant(const Pen &p, int t, float time) {
    p.poly(points({ -9, 4, 9, 4, 7, 17, -7, 17 }), t == TIMELINE_FUTURE ? METAL_DARK : WOOD);
    p.rect(-9, 4, 18, 3, t == TIMELINE_FUTURE ? METAL : WOOD.lightened(0.2f));
    if (t == TIMELINE_PAST) {
        const float sway = Math::sin(time * 1.3f) * 1.2f;
        p.poly(points({ 0, 5, -4, -6, -13 + sway, -12, -6, -2 }), LEAF_DARK);
        p.poly(points({ 0, 5, 4, -6, 13 + sway, -12, 6, -2 }), LEAF_DARK);
        p.poly(points({ 0, 5, -5, -12, -2 + sway, -24, 3, -12 }), LEAF);
        p.poly(points({ 0, 5, 2, -8, 9 + sway, -19, 6, -6 }), LEAF);
        p.poly(points({ 0, 5, -2, -8, -9 + sway, -19, -6, -6 }), LEAF);
    } else if (t == TIMELINE_PRESENT) {
        p.line(0, 5, -2, -10, DEAD, 2.0f);
        p.line(-2, -10, -8, -16, DEAD, 1.5f);
        p.line(-1, -4, 6, -11, DEAD, 1.5f);
        p.line(-2, -10, 1, -19, DEAD, 1.5f);
        p.oval(-12, 18, 4, 1.5f, DEAD);
        p.oval(11, 19, 3, 1.2f, DEAD);
    } else {
        // Grown over with crystal.
        const float g = 0.6f + 0.4f * Math::sin(time * 2.0f);
        p.oval(0, -6, 16, 16, with_alpha(VIOLET, 0.1f * g));
        p.poly(points({ -2, 5, -9, -8, -5, -16, 0, -4 }), VIOLET.darkened(0.25f));
        p.poly(points({ 1, 5, 2, -14, 6, -25, 9, -10 }), VIOLET);
        p.poly(points({ 3, 5, 9, -3, 14, -9, 11, 2 }), VIOLET.darkened(0.15f));
        p.line(3, -12, 6, -24, with_alpha(VIOLET_HOT, g), 1.2f);
    }
}

void crates(const Pen &p, int t, float time) {
    const float lift = t == TIMELINE_FUTURE ? -4.0f + Math::sin(time * 1.5f) * 2.5f : 0.0f;
    p.shadow(0, 18, 25, 4.5f);
    p.block(-20, -4, 22, 20, WOOD, 7);
    p.line(-18, 5, 0, 14, WOOD_DARK, 2.0f);
    p.line(0, 5, -18, 14, WOOD_DARK, 2.0f);
    if (t == TIMELINE_PRESENT) {
        // The top crate has fallen and split open.
        p.poly(points({ 4, 4, 22, 0, 25, 14, 7, 18 }), WOOD.darkened(0.2f));
        p.line(6, 6, 23, 12, WOOD_DARK, 2.0f);
        p.rect(10, 17, 5, 2, PAPER.darkened(0.3f));
        p.rect(18, 18, 4, 2, PAPER.darkened(0.3f));
    } else {
        p.block(4, -1, 18, 17, WOOD.darkened(0.12f), 6);
        p.rect(4, 10, 18, 2, WOOD_DARK);
        p.block(-12, -19 + lift, 20, 17, WOOD.lightened(0.08f), 6);
        p.rect(-12, -7 + lift, 20, 2, WOOD_DARK);
        if (t == TIMELINE_PAST) {
            p.rect(-8, -14, 8, 5, PAPER);
        } else {
            p.rect(-12, -3 + lift, 20, 1.5f, with_alpha(VIOLET_HOT, 0.8f));
        }
    }
}

void machines(const Pen &p, int t, float time) {
    p.box(-26, -20, 52, 38, METAL_DARK);
    p.rect(-26, -20, 52, 4, METAL);
    p.rect(-22, -13, 26, 16, HOLE);
    for (int i = 0; i < 3; i++) {
        p.rect(-22 + i * 9.0f, 8, 6, 6, METAL);
    }
    for (int i = 0; i < 4; i++) {
        p.rect(9, -13 + i * 7.0f, 13, 4, HOLE);
    }
    if (t == TIMELINE_PAST) {
        p.rect(-22, -13, 26, 16, SCREEN.darkened(0.6f));
        // A reading that scrolls.
        for (int i = 0; i < 4; i++) {
            const float w = 6.0f + Math::fmod(time * 6.0f + i * 5.0f, 16.0f);
            p.rect(-20, -11 + i * 3.6f, w, 1.6f, SCREEN);
        }
        for (int i = 0; i < 4; i++) {
            const bool lit = (int)(time * 2.0f + i * 1.7f) % 3 != 0;
            p.rect(10, -12 + i * 7.0f, 4, 2, lit ? GREEN : METAL_DARK);
            p.rect(16, -12 + i * 7.0f, 4, 2, lit ? METAL_DARK : GOLD);
        }
    } else if (t == TIMELINE_PRESENT) {
        p.line(-18, -11, -8, -2, METAL_LIGHT, 1.0f);
        p.line(-8, -2, -12, 2, METAL_LIGHT, 1.0f);
        p.line(-8, -2, 0, -6, METAL_LIGHT, 1.0f);
        p.line(20, 18, 24, 26, METAL_DARK, 2.0f);  // a cable hanging out
    } else {
        p.rect(-22, -13, 26, 16, VIOLET.darkened(0.7f));
        // Static: bars that jump about.
        for (int i = 0; i < 5; i++) {
            const float y = -12.0f + Math::fmod(time * 23.0f + i * 7.3f, 14.0f);
            const float x = -22.0f + Math::fmod(time * 11.0f + i * 5.1f, 12.0f);
            p.rect(x, y, 14, 1.5f, with_alpha(VIOLET_HOT, 0.7f));
        }
        p.rect(10, -12, 4, 2, (int)(time * 7.0f) % 2 ? VIOLET_HOT : METAL_DARK);
    }
}

void shelf(const Pen &p, int t, float time) {
    p.box(-24, -22, 48, 40, METAL_DARK);
    for (int i = 0; i < 3; i++) {
        p.rect(-22, -10 + i * 12.0f, 44, 2, METAL_LIGHT);
    }
    const Color tint = t == TIMELINE_FUTURE ? VIOLET : (t == TIMELINE_PRESENT ? METAL : SCREEN);
    if (t == TIMELINE_PRESENT) {
        // Most of it has fallen off.
        p.rect(-20, -16, 5, 6, WOOD_DARK);
        p.rect(8, 6, 9, 8, METAL);
        p.poly(points({ -14, -1, -4, -3, -3, 1, -13, 2 }), WOOD.darkened(0.2f), false);
        p.rect(-28, 19, 6, 4, WOOD_DARK);
        p.rect(18, 20, 8, 3, METAL);
    } else {
        const Color cols[4] = { tint, GOLD, tint.darkened(0.3f), PAPER };
        for (int row = 0; row < 3; row++) {
            for (int i = 0; i < 6; i++) {
                const float h = 6.0f + ((i * 7 + row * 3) % 4);
                p.rect(-21 + i * 7.0f, -10 + row * 12.0f - h, 5, h, cols[(i + row) % 4]);
            }
        }
        if (t == TIMELINE_FUTURE) {
            p.rect(-22, -22 + Math::fmod(time * 14.0f, 38.0f), 44, 1.5f, with_alpha(VIOLET_HOT, 0.5f));
        }
    }
}

void barrel(const Pen &p, int t, float time) {
    p.shadow(0, 17, 16, 4.5f);
    const Color body = t == TIMELINE_PAST ? Color(0.2f, 0.5f, 0.75f, 1.0f)
        : (t == TIMELINE_PRESENT ? Color(0.45f, 0.3f, 0.2f, 1.0f) : Color(0.35f, 0.25f, 0.6f, 1.0f));
    // A drum: round on top, and lit down one side.
    p.oval(0, 14, 12.5f, 4.5f, Pen::edge(body));
    p.box(-11, -12, 22, 26, body);
    p.oval(0, 14, 11, 3.2f, body.darkened(0.2f));
    p.oval(0, -12, 12.5f, 4.5f, Pen::edge(body));
    p.oval(0, -12, 11, 3.4f, body.lightened(0.25f));
    p.oval(0, -12, 8, 2.2f, body.lightened(0.1f));
    p.rect(-11, -6, 22, 2.5f, body.darkened(0.35f));
    p.rect(-11, 6, 22, 2.5f, body.darkened(0.35f));
    p.shade(-9, -9, 4, 22, 2, Color(1, 1, 1, 0.22f), Color(1, 1, 1, 0.05f));
    p.shade(6, -9, 5, 22, 2, Color(0, 0, 0, 0.1f), Color(0, 0, 0, 0.28f));
    if (t == TIMELINE_PAST) {
        p.poly(points({ 0, -5, 5, 4, -5, 4 }), GOLD, false);
    } else if (t == TIMELINE_PRESENT) {
        p.oval(13, 18, 11, 3.5f, Color(0.1f, 0.12f, 0.1f, 0.6f));  // it has leaked
        p.rect(4, -2, 3, 12, Color(0.2f, 0.14f, 0.1f, 0.7f));
    } else {
        const float g = 0.5f + 0.5f * Math::sin(time * 3.0f);
        p.rect(-11, -1, 22, 4, with_alpha(VIOLET_HOT, 0.4f + 0.5f * g));
        p.oval(0, 1, 18, 9, with_alpha(VIOLET, 0.1f * g));
    }
}

void chair(const Pen &p, int t, float time) {
    if (t == TIMELINE_PRESENT) {
        // Knocked over.
        p.oval(0, 14, 16, 4, Color(0, 0, 0, 0.25f));
        p.box(-14, 2, 9, 10, METAL);
        p.box(-5, 6, 18, 6, Color(0.3f, 0.4f, 0.5f, 1.0f));
        p.line(13, 7, 19, 2, METAL_DARK, 2.0f);
        p.line(13, 11, 20, 14, METAL_DARK, 2.0f);
        return;
    }
    const Color seat = t == TIMELINE_PAST ? Color(0.75f, 0.35f, 0.25f, 1.0f) : Color(0.45f, 0.35f, 0.7f, 1.0f);
    p.oval(0, 16, 12, 3.5f, Color(0, 0, 0, 0.3f));
    p.line(0, 6, 0, 14, METAL_DARK, 3.0f);
    p.line(-8, 15, 8, 15, METAL_DARK, 2.5f);
    p.box(-9, -16, 18, 14, seat);
    p.box(-10, 0, 20, 6, seat.darkened(0.15f));
}

void floor_lamp(const Pen &p, int t, float time) {
    p.oval(0, 17, 9, 3, Color(0, 0, 0, 0.3f));
    p.box(-6, 13, 12, 4, METAL_DARK);
    if (t == TIMELINE_PRESENT) {
        // Bent, and dark.
        p.line(0, 13, 3, -6, METAL, 3.0f);
        p.line(3, -6, 10, -12, METAL, 3.0f);
        p.box(7, -17, 10, 7, METAL_DARK);
        return;
    }
    const Color glow = t == TIMELINE_PAST ? WARM : VIOLET_HOT;
    float a = 1.0f;
    if (t == TIMELINE_FUTURE) {
        a = (int)(time * 9.0f) % 7 == 0 ? 0.3f : 0.85f + 0.15f * Math::sin(time * 5.0f);
    }
    p.oval(0, -14, 26, 22, with_alpha(glow, 0.07f * a));
    p.oval(0, -14, 15, 13, with_alpha(glow, 0.1f * a));
    p.line(0, 13, 0, -10, METAL, 3.0f);
    p.poly(points({ -5, -20, 5, -20, 9, -9, -9, -9 }), with_alpha(glow, 0.5f + 0.5f * a));
}

void desk_clutter(const Pen &p, int t, float time) {
    p.shadow(0, 17, 28, 4.5f);
    p.box(-18, 2, 3, 9, WOOD_DARK.darkened(0.3f));
    p.box(15, 2, 3, 9, WOOD_DARK.darkened(0.3f));
    p.box(-22, 4, 4, 13, WOOD_DARK);
    p.box(18, 4, 4, 13, WOOD_DARK);
    p.block(-26, -10, 52, 14, WOOD, 9);
    if (t == TIMELINE_PAST) {
        p.box(-18, -19, 16, 12, METAL);
        p.rect(-16, -17, 12, 8, SCREEN.darkened(0.3f));
        p.rect(-15, -16, 6 + Math::fmod(time * 4.0f, 5.0f), 1.3f, SCREEN);
        p.box(8, -13, 6, 6, PAPER);        // a mug
        p.line(11, -15, 11 + Math::sin(time * 2.0f), -19, Color(1, 1, 1, 0.35f), 1.0f);
        p.rect(-1, -9, 7, 2, PAPER);
    } else if (t == TIMELINE_PRESENT) {
        p.poly(points({ -19, -8, -6, -12, -4, -7, -18, -7 }), METAL_DARK);  // screen face down
        p.rect(6, -9, 8, 2, PAPER.darkened(0.35f));
        p.rect(12, 16, 6, 3, PAPER.darkened(0.35f));
    } else {
        p.box(-18, -19, 16, 12, METAL);
        p.rect(-16, -17, 12, 8, VIOLET.darkened(0.6f));
        p.rect(-16, -17 + Math::fmod(time * 9.0f, 7.0f), 12, 1.3f, VIOLET_HOT);
        // The mug hangs in the air above the desk.
        p.box(8, -22 + Math::sin(time * 1.7f) * 2.0f, 6, 6, PAPER);
    }
}

} // namespace

// ---------- Backdrop ----------

void Backdrop::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &Backdrop::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("set_size", "size"), &Backdrop::set_size);
    ClassDB::bind_method(D_METHOD("get_size"), &Backdrop::get_size);
    ClassDB::bind_method(D_METHOD("set_seed", "seed"), &Backdrop::set_seed);
    ClassDB::bind_method(D_METHOD("get_seed"), &Backdrop::get_seed);
    ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "size"), "set_size", "get_size");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "seed"), "set_seed", "get_seed");
}

void Backdrop::_ready() {
    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        timeline = (Timeline)tc->get_timeline();
    }
}

void Backdrop::_process(double delta) {
    time += (float)delta;
    // The Past is still; the Present has one failing lamp; the Future never
    // stops moving.
    if (timeline != TIMELINE_PAST) queue_redraw();
}

void Backdrop::_on_timeline_changed(int p_timeline) {
    timeline = (Timeline)p_timeline;
    queue_redraw();
}

void Backdrop::_draw() {
    const Pen p{ this };
    const Vector2 half = size * 0.5f;

    floor_tiles(p, half, seed);
    if (timeline == TIMELINE_PAST) {
        door_markings(p, half, 0.75f);
        ceiling_lamps(p, half, with_alpha(WARM, 0.14f), 1.0f);
    } else if (timeline == TIMELINE_PRESENT) {
        door_markings(p, half, 0.28f);
        litter(p, half, seed);
        cracks(p, half, seed, false, 0.0f);
        // One lamp still tries, now and then.
        const float spark = Math::fmod(time, 4.3f) < 0.12f || Math::fmod(time + 1.1f, 6.1f) < 0.07f ? 1.0f : 0.0f;
        ceiling_lamps(p, half, Color(0.7f, 0.85f, 1.0f, 0.0f), 1.0f);
        if (spark > 0.0f) {
            const float x = -half.x * 0.62f;
            p.rect(x - 13, -half.y - 9, 26, 3, Color(0.8f, 0.92f, 1.0f, 1.0f));
            p.poly(points({ x - 14, -half.y, x + 14, -half.y, x + 70, -half.y + 200, x - 70, -half.y + 200 }),
                Color(0.7f, 0.85f, 1.0f, 0.06f), false);
        }
    } else {
        const float pulse = 0.5f + 0.5f * Math::sin(time * 2.4f);
        door_markings(p, half, 0.2f);
        cracks(p, half, seed, true, pulse);
        ripples(p, half, seed, time);
        ceiling_lamps(p, half, with_alpha(VIOLET, 0.13f), (int)(time * 8.0f) % 9 == 0 ? 0.3f : 1.0f);
        shards(p, half, seed, time);
    }
    wall_shadows(p, half);
    wall_panels(p, half);
}

void Backdrop::set_size(const Vector2 &p_size) { size = p_size; queue_redraw(); }
Vector2 Backdrop::get_size() const { return size; }
void Backdrop::set_seed(int p_seed) { seed = p_seed; queue_redraw(); }
int Backdrop::get_seed() const { return seed; }

// ---------- Decor ----------

void Decor::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &Decor::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("set_kind", "kind"), &Decor::set_kind);
    ClassDB::bind_method(D_METHOD("get_kind"), &Decor::get_kind);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "kind"), "set_kind", "get_kind");
}

void Decor::_ready() {
    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        timeline = (Timeline)tc->get_timeline();
    }
}

void Decor::_process(double delta) {
    time += (float)delta;
    if (timeline != TIMELINE_PRESENT) queue_redraw();  // the Present is dead still
}

void Decor::_on_timeline_changed(int p_timeline) {
    timeline = (Timeline)p_timeline;
    queue_redraw();
}

void Decor::_draw() {
    const Pen p{ this };
    const int t = (int)timeline;
    if (kind == "plant") plant(p, t, time);
    else if (kind == "crates") crates(p, t, time);
    else if (kind == "machines") machines(p, t, time);
    else if (kind == "shelf") shelf(p, t, time);
    else if (kind == "barrel") barrel(p, t, time);
    else if (kind == "chair") chair(p, t, time);
    else if (kind == "lamp") floor_lamp(p, t, time);
    else if (kind == "desk") desk_clutter(p, t, time);
}

void Decor::set_kind(const String &p_kind) { kind = p_kind; queue_redraw(); }
String Decor::get_kind() const { return kind; }
