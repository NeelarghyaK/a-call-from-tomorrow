#pragma once
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <initializer_list>

// Shared by every file that draws pictures: one palette and one small set of
// drawing helpers, so everything on screen is in the same style.
namespace godot {
namespace pen {

static const float PI = 3.14159265f;
static const float TAU = 6.28318531f;

static const Color OUTLINE(0.04f, 0.05f, 0.08f, 1.0f);
static const Color METAL(0.36f, 0.4f, 0.46f, 1.0f);
static const Color METAL_DARK(0.22f, 0.25f, 0.3f, 1.0f);
static const Color METAL_LIGHT(0.62f, 0.67f, 0.74f, 1.0f);
static const Color HOLE(0.06f, 0.07f, 0.1f, 1.0f);
static const Color PAPER(0.92f, 0.9f, 0.82f, 1.0f);
static const Color INK(0.3f, 0.32f, 0.38f, 1.0f);
static const Color WOOD(0.52f, 0.37f, 0.23f, 1.0f);
static const Color WOOD_DARK(0.34f, 0.23f, 0.14f, 1.0f);
static const Color GOLD(0.98f, 0.8f, 0.25f, 1.0f);
static const Color GREEN(0.2f, 0.9f, 0.45f, 1.0f);
static const Color SKIN(0.94f, 0.76f, 0.6f, 1.0f);
static const Color HAIR(0.25f, 0.16f, 0.1f, 1.0f);
static const Color SUIT(0.1f, 0.62f, 0.7f, 1.0f);
static const Color SUIT_DARK(0.06f, 0.42f, 0.5f, 1.0f);
static const Color BOOT(0.12f, 0.13f, 0.17f, 1.0f);

// Small drawing helpers. Nothing here is a flat, hard-edged shape: a "box"
// has rounded corners, is lit from above and has a soft outline tinted with
// its own colour; a "block" also shows its top face, so it reads as a solid
// thing seen from slightly above.
struct Pen {
    CanvasItem *c;

    static Color edge(const Color &col) {
        Color e = OUTLINE.lerp(col, 0.28f);
        e.a = col.a;
        return e;
    }

    // A rounded rectangle, shaded from one colour at the top to another at
    // the bottom. Corners can be rounded at the top only.
    void shade(float x, float y, float w, float h, float r, const Color &top, const Color &bottom,
            bool round_bottom = true) const {
        if (w < 0.0f) { x += w; w = -w; }
        if (h < 0.0f) { y += h; h = -h; }
        if (w < 0.5f || h < 0.5f) return;
        r = Math::min(r, Math::min(w, h) * 0.5f);
        if (r < 0.75f) {
            PackedVector2Array pts;
            pts.push_back(Vector2(x, y)); pts.push_back(Vector2(x + w, y));
            pts.push_back(Vector2(x + w, y + h)); pts.push_back(Vector2(x, y + h));
            PackedColorArray cols;
            cols.push_back(top); cols.push_back(top); cols.push_back(bottom); cols.push_back(bottom);
            c->draw_polygon(pts, cols);
            return;
        }
        const float cx[4] = { x + w - r, x + w - r, x + r, x + r };
        const float cy[4] = { y + r, y + h - r, y + h - r, y + r };
        const float start[4] = { -PI * 0.5f, 0.0f, PI * 0.5f, PI };
        PackedVector2Array pts;
        PackedColorArray cols;
        for (int k = 0; k < 4; k++) {
            const bool square = !round_bottom && (k == 1 || k == 2);
            for (int i = 0; i <= 4; i++) {
                const float a = start[k] + (float)i / 4.0f * PI * 0.5f;
                Vector2 v(cx[k] + Math::cos(a) * r, cy[k] + Math::sin(a) * r);
                if (square) {
                    if (i != 0) continue;
                    v = Vector2(k == 1 ? x + w : x, y + h);
                }
                pts.push_back(v);
                cols.push_back(top.lerp(bottom, (v.y - y) / h));
            }
        }
        c->draw_polygon(pts, cols);
    }

    // A soft shadow on the floor under an object.
    void shadow(float x, float y, float rx, float ry) const {
        for (int i = 0; i < 3; i++) {
            const float k = 1.0f - i * 0.22f;
            oval(x, y, rx * k, ry * k, Color(0, 0, 0, 0.13f));
        }
    }

    // A solid seen from slightly above: a lit top face of height `top`
    // and a darker front face under it.
    void block(float x, float y, float w, float h, const Color &col, float top) const {
        const float r = Math::min(3.0f, Math::min(w, h) * 0.2f);
        const Color e = edge(col);
        shade(x - 1.5f, y - 1.5f, w + 3.0f, h + 3.0f, r + 1.5f, e, e);
        shade(x, y, w, h, r, col.darkened(0.06f), col.darkened(0.3f));
        if (top > 0.5f) {
            shade(x, y, w, top, r, col.lightened(0.22f), col.lightened(0.1f), false);
            rect(x, y + top, w, 1.0f, with_a(col.lightened(0.4f), 0.7f));
            rect(x, y + top + 1.0f, w, 2.0f, Color(0, 0, 0, 0.16f));
        }
    }

    static Color with_a(const Color &col, float a) { return Color(col.r, col.g, col.b, col.a * a); }

    void rect(float x, float y, float w, float h, const Color &col) const {
        c->draw_rect(Rect2(x, y, w, h), col);
    }
    void box(float x, float y, float w, float h, const Color &col) const {
        if (w < 0.0f) { x += w; w = -w; }
        if (h < 0.0f) { y += h; h = -h; }
        const float m = Math::min(w, h);
        const float r = m < 6.0f ? 1.0f : Math::min(3.0f, m * 0.18f);
        const Color e = edge(col);
        shade(x - 1.5f, y - 1.5f, w + 3.0f, h + 3.0f, r + 1.5f, e, e);
        shade(x, y, w, h, r, col.lightened(0.1f), col.darkened(0.2f));
        if (m >= 8.0f) {
            // Light catching the top edge.
            rect(x + r, y + 1.0f, w - 2.0f * r, 1.0f, with_a(col.lightened(0.45f), 0.55f));
        }
    }
    void dot(float x, float y, float r, const Color &col) const {
        c->draw_circle(Vector2(x, y), r, col);
    }
    void ball(float x, float y, float r, const Color &col) const {
        dot(x, y, r + 1.5f, edge(col));
        dot(x, y, r, col.darkened(0.25f));
        dot(x - r * 0.12f, y - r * 0.12f, r * 0.82f, col);
        if (r >= 3.0f) {
            dot(x - r * 0.35f, y - r * 0.38f, r * 0.28f, with_a(col.lightened(0.6f), 0.75f));
        }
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
            c->draw_polyline(closed, edge(col), 1.5f, true);
        }
    }
};

inline PackedVector2Array points(std::initializer_list<float> xy) {
    PackedVector2Array pts;
    for (auto it = xy.begin(); it != xy.end(); it += 2) {
        pts.push_back(Vector2(*it, *(it + 1)));
    }
    return pts;
}

inline Color with_alpha(const Color &c, float a) {
    return Color(c.r, c.g, c.b, a);
}

} // namespace pen
} // namespace godot
