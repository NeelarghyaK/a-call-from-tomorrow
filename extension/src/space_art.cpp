#include "space_art.h"
#include "timeline.h"
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>

using namespace godot;
using namespace godot::pen;
using namespace godot::space_art;

static Texture2D *glow_source = nullptr;

float space_art::noise(int a, int b) {
    const float v = Math::sin((float)a * 12.9898f + (float)b * 78.233f) * 43758.5453f;
    return v - Math::floor(v);
}

Color space_art::era_color(int era) {
    return era == TIMELINE_PAST ? AMBER : (era == TIMELINE_FUTURE ? VIOLET : COLD);
}

void space_art::set_glow(Texture2D *texture) { glow_source = texture; }

void space_art::glow(const Pen &p, float x, float y, float radius, const Color &col, float strength) {
    if (!glow_source) return;
    p.c->draw_texture_rect(Ref<Texture2D>(glow_source), Rect2(x - radius, y - radius, radius * 2.0f, radius * 2.0f),
        false, with_alpha(col, Math::min(1.0f, strength)));
}

namespace {

struct V3 {
    float x = 0, y = 0, z = 0;
    V3 operator+(const V3 &o) const { return { x + o.x, y + o.y, z + o.z }; }
    V3 operator*(float k) const { return { x * k, y * k, z * k }; }
    Vector2 flat() const { return Vector2(x, y); }
};

// The light comes from the upper left, and a little towards the viewer.
const V3 LIGHT{ -0.50f, -0.62f, 0.60f };

Color lit_color(const Color &col, float nx, float ny, float nz, const Color &rim) {
    const float d = Math::max(0.0f, nx * LIGHT.x + ny * LIGHT.y + nz * LIGHT.z);
    const float shine = Math::pow(Math::max(0.0f, d), 14.0f) * 0.35f;
    // Light from the planet, on the side that faces down and away.
    const float back = Math::pow(Math::max(0.0f, nx * 0.55f + ny * 0.75f), 3.0f) * 0.38f;
    const float k = 0.16f + 0.98f * d;
    return Color(Math::min(1.0f, col.r * k + shine + rim.r * back), Math::min(1.0f, col.g * k + shine + rim.g * back),
        Math::min(1.0f, col.b * k + shine + rim.b * back), 1.0f);
}

// Triangles gathered up and drawn in one go.
struct Triangles {
    PackedInt32Array idx;
    PackedVector2Array pts;
    PackedColorArray cols;

    int add(const Vector2 &v, const Color &c) {
        pts.push_back(v);
        cols.push_back(c);
        return (int)pts.size() - 1;
    }
    void quad(int a, int b, int c, int d) {
        const int order[6] = { a, b, c, a, c, d };
        for (int i : order) idx.push_back(i);
    }
    void draw(const Pen &p) const {
        if (idx.is_empty()) return;
        RenderingServer::get_singleton()->canvas_item_add_triangle_array(p.c->get_canvas_item(), idx, pts, cols);
    }
};

const int ACROSS = 13;
// Positions across a tube. The outermost two fade out, for a smooth edge.
float across(int i, float r) {
    if (i == 0) return -1.0f - 1.1f / r;
    if (i == ACROSS - 1) return 1.0f + 1.1f / r;
    return -Math::cos((float)(i - 1) / (ACROSS - 3) * PI);
}

// One cross-section of a round tube at `at`, whose sides are along `n`.
int add_section(Triangles &m, const Vector2 &at, const Vector2 &n, float r, const Color &col, const Color &rim, float shade = 1.0f) {
    int first = 0;
    for (int i = 0; i < ACROSS; i++) {
        const float s = across(i, r);
        const float side = Math::clamp(s, -1.0f, 1.0f);
        const float up = Math::sqrt(Math::max(0.0f, 1.0f - side * side));
        Color c = lit_color(col, n.x * side, n.y * side, up, rim);
        c = Color(c.r * shade, c.g * shade, c.b * shade, (i == 0 || i == ACROSS - 1) ? 0.0f : 1.0f);
        const int v = m.add(at + n * (s * r), c);
        if (i == 0) first = v;
    }
    return first;
}

void join_sections(Triangles &m, int a, int b) {
    for (int i = 0; i + 1 < ACROSS; i++) m.quad(a + i, a + i + 1, b + i + 1, b + i);
}

// A round tube or cone between two points.
void tube(const Pen &p, const Vector2 &a, const Vector2 &b, float ra, float rb, const Color &col, const Color &rim) {
    const Vector2 d = (b - a).normalized();
    const Vector2 n(-d.y, d.x);
    Triangles m;
    const int s1 = add_section(m, a, n, ra, col, rim);
    const int s2 = add_section(m, b, n, rb, col, rim);
    join_sections(m, s1, s2);
    m.draw(p);
}

// A tube made of several lengths: (distance along, radius) pairs from `from`
// towards `dir`, with dark joints between them.
void turned(const Pen &p, const Vector2 &from, const Vector2 &dir, std::initializer_list<float> shape, const Color &col, const Color &rim) {
    Triangles m;
    const Vector2 n(-dir.y, dir.x);
    int last = -1;
    for (auto it = shape.begin(); it != shape.end(); it += 2) {
        const int s = add_section(m, from + dir * *it, n, Math::max(0.6f, *(it + 1)), col, rim);
        if (last >= 0) join_sections(m, last, s);
        last = s;
    }
    m.draw(p);
}

void ball3(const Pen &p, const Vector2 &at, float r, const Color &col, const Color &rim, float squash = 1.0f) {
    Triangles m;
    const int RINGS = 9, AROUND = 36;
    const int mid = m.add(at, lit_color(col, 0, 0, 1, rim));
    int last = -1;
    for (int k = 1; k <= RINGS + 1; k++) {
        const bool edge = k == RINGS + 1;
        const float s = edge ? 1.0f : Math::sin((float)k / RINGS * PI * 0.5f);
        const float z = Math::sqrt(Math::max(0.0f, 1.0f - s * s));
        int first = 0;
        for (int i = 0; i <= AROUND; i++) {
            const float a = TAU * i / AROUND;
            Color c = lit_color(col, Math::cos(a) * s, Math::sin(a) * s, z, rim);
            if (edge) c.a = 0.0f;
            const float out = s * r + (edge ? 1.1f : 0.0f);
            const int v = m.add(at + Vector2(Math::cos(a) * out, Math::sin(a) * out * squash), c);
            if (i == 0) first = v;
        }
        for (int i = 0; i < AROUND; i++) {
            if (last < 0) {
                m.idx.push_back(mid); m.idx.push_back(first + i); m.idx.push_back(first + i + 1);
            } else {
                m.quad(last + i, last + i + 1, first + i + 1, first + i);
            }
        }
        last = first;
    }
    m.draw(p);
}

// A round ring in 3D: a circle through `u` and `v`, with the given thickness.
struct Ring {
    Vector2 at;
    V3 u, v;
    float thick;

    V3 point(float a) const { return u * Math::cos(a) + v * Math::sin(a); }
    float radius() const { return Math::sqrt(u.x * u.x + u.y * u.y + u.z * u.z); }
};

// Draws the half of the ring in front of (or behind) its centre. Pieces whose
// number is in `gaps` are missing.
void ring_half(const Pen &p, const Ring &r, bool front, const Color &col, const Color &rim, float from = 0.0f, float to = TAU) {
    const int STEPS = 120;
    Triangles m;
    int last = -1;
    const float size = r.radius();
    for (int i = 0; i <= STEPS; i++) {
        const float a = Math::lerp(from, to, (float)i / STEPS);
        const V3 at = r.point(a);
        const V3 ahead = r.u * -Math::sin(a) + r.v * Math::cos(a);
        Vector2 d = ahead.flat();
        const bool here = front ? at.z >= -0.035f * size : at.z <= 0.035f * size;
        if (!here || d.length() < 0.001f) {
            last = -1;
            continue;
        }
        d = d.normalized();
        Vector2 n(-d.y, d.x);
        const float near = at.z / size;
        const float thick = r.thick * (1.0f + 0.2f * near);
        const int s = add_section(m, r.at + at.flat(), n, thick, col, rim, front ? 1.0f : 0.62f + 0.3f * (1.0f + near));
        if (last >= 0) join_sections(m, last, s);
        last = s;
    }
    m.draw(p);
}

struct Look {
    bool past, future, mom;
    Color hull, trim, dark, light, rim, unlit, panel;
    float beat, time;
};

Look look_for(int era, float time, bool mom) {
    Look l;
    l.past = era == TIMELINE_PAST;
    l.future = era == TIMELINE_FUTURE;
    l.mom = mom;
    l.time = time;
    l.hull = l.past ? Color(0.80f, 0.75f, 0.69f, 1) : (l.future ? Color(0.46f, 0.39f, 0.62f, 1) : Color(0.42f, 0.50f, 0.61f, 1));
    l.trim = l.past ? Color(0.86f, 0.52f, 0.24f, 1) : (l.future ? Color(0.40f, 0.24f, 0.62f, 1) : Color(0.28f, 0.37f, 0.48f, 1));
    l.dark = l.hull.darkened(0.55f);
    l.light = era_color(era);
    l.rim = l.light.lerp(Color(0.3f, 0.4f, 0.6f, 1), 0.35f);
    l.unlit = Color(0.035f, 0.05f, 0.08f, 1);
    l.panel = l.past ? Color(0.13f, 0.30f, 0.62f, 1) : (l.future ? Color(0.22f, 0.13f, 0.42f, 1) : Color(0.09f, 0.16f, 0.27f, 1));
    l.beat = l.future ? 0.7f + 0.3f * Math::sin(time * 9.0f) : 0.9f + 0.1f * Math::sin(time * 2.0f);
    return l;
}

bool window_lit(const Look &l, int a, int b) {
    if (l.mom) return false;
    if (l.past) return noise(a, b) > 0.14f;
    if (l.future) return noise(a + 9, b) > 0.74f && noise(a * 3 + b, (int)(l.time * 7.0f)) > 0.35f;
    return false;
}

// A window facing the viewer: `along` and `up` are half its sides.
void pane(const Pen &p, const Look &l, const Vector2 &at, const Vector2 &along, const Vector2 &up, bool lit) {
    PackedVector2Array q;
    q.push_back(at - along - up); q.push_back(at + along - up);
    q.push_back(at + along + up); q.push_back(at - along + up);
    if (lit) glow(p, at.x, at.y, 9.0f + up.length() * 1.5f, l.light, 0.5f);
    if (Math::abs(along.cross(up)) > 0.4f) p.c->draw_colored_polygon(q, lit ? l.light.lightened(0.55f) : l.unlit);
}

// The one window the story needs: the Core Chamber's.
void moms_window(const Pen &p, const Look &l, float x, float y, float w, float h) {
    const bool lit = l.mom || l.past;
    p.shade(x - w * 0.5f - 2, y - h * 0.5f - 2, w + 4, h + 4, 3, l.dark.darkened(0.3f), l.dark.darkened(0.5f));
    if (l.mom) glow(p, x, y, 56, AMBER, 1.2f);
    else if (lit) glow(p, x, y, 22, l.light, 0.6f);
    const Color c = l.mom ? AMBER.lightened(0.5f) : (lit ? l.light.lightened(0.5f) : l.unlit);
    p.shade(x - w * 0.5f, y - h * 0.5f, w, h, 2, c, c.darkened(lit ? 0.12f : 0.0f));
}

// Windows round the outside of a ring. They turn with it.
void ring_windows(const Pen &p, const Look &l, const Ring &r, int count, float turn, int seed, float from = 0.0f, float to = TAU) {
    for (int i = 0; i < count; i++) {
        if (i % 8 == 7) continue;  // a join between two sections
        const float a = Math::fposmod(TAU * i / count + turn, TAU);
        if (a < from + 0.05f || a > to - 0.05f) continue;
        const V3 at = r.point(a);
        const float near = at.z / r.radius();
        if (near < 0.12f) continue;
        const V3 ahead = r.u * -Math::sin(a) + r.v * Math::cos(a);
        const Vector2 d = ahead.flat() / r.radius();
        Vector2 n = Vector2(-d.y, d.x).normalized();
        pane(p, l, r.at + at.flat(), d * 2.9f, n * 2.3f, window_lit(l, i, seed));
    }
}

// The joins between a ring's sections, and a coloured stripe.
void ring_joins(const Pen &p, const Look &l, const Ring &r, int count, float turn, bool front, float from = 0.0f, float to = TAU) {
    for (int i = 0; i < count; i++) {
        const float a = Math::fposmod(TAU * (i + 0.5f) / count + turn, TAU);
        if (a < from || a > to) continue;
        const V3 at = r.point(a);
        if ((at.z >= 0.0f) != front) continue;
        const V3 ahead = r.u * -Math::sin(a) + r.v * Math::cos(a);
        const Vector2 d = ahead.flat() / r.radius();
        if (d.length() < 0.25f) continue;
        const Vector2 half = d * 2.6f;
        const float thick = r.thick * (1.13f + 0.2f * at.z / r.radius());
        tube(p, r.at + at.flat() - half, r.at + at.flat() + half, thick, thick, front ? l.trim : l.trim.darkened(0.4f), l.rim);
    }
}

void beacon(const Pen &p, const Look &l, float x, float y, float when = 0.0f) {
    const bool on = l.past ? Math::fmod(l.time + when, 1.6f) < 0.5f : (l.future && Math::fmod(l.time + when, 0.5f) < 0.2f);
    if (on) glow(p, x, y, 18, l.light, 1.0f);
    p.c->draw_circle(Vector2(x, y), 2.2f, on ? l.light.lightened(0.6f) : l.dark, true, -1.0f, true);
}

void dish(const Pen &p, const Look &l, const Vector2 &at, float r, float angle) {
    const Vector2 d(Math::cos(angle), Math::sin(angle)), n(-d.y, d.x);
    PackedVector2Array bowl, rim;
    for (int i = 0; i <= 20; i++) {
        const float s = -1.0f + 2.0f * i / 20.0f;
        bowl.push_back(at + n * (s * r) + d * (r * 0.5f * s * s));
    }
    for (int i = 0; i < 28; i++) {
        const float a = TAU * i / 28.0f;
        rim.push_back(at + d * (r * 0.5f) + n * (Math::cos(a) * r) + d * (Math::sin(a) * r * 0.3f));
    }
    p.c->draw_colored_polygon(bowl, l.hull.darkened(0.45f));
    p.c->draw_colored_polygon(rim, l.hull.darkened(0.12f));
    rim.push_back(rim[0]);
    p.c->draw_polyline(rim, l.hull.lightened(0.4f), 1.2f, true);
    p.c->draw_line(at + d * (r * 0.45f), at + d * (r * 1.15f), l.hull.lightened(0.2f), 1.2f, true);
    p.c->draw_circle(at + d * (r * 1.15f), 1.8f, l.trim.lightened(0.3f), true, -1.0f, true);
}

// The core: a ball of energy, or a dead one in the Present.
void energy_core(const Pen &p, const Look &l, const Vector2 &at, float r) {
    const bool running = l.past || l.future;
    if (!running) {
        ball3(p, at, r, Color(0.17f, 0.21f, 0.28f, 1), l.rim);
        p.c->draw_polyline(points({ (float)at.x - r * 0.5f, (float)at.y - r * 0.6f, (float)at.x - r * 0.1f, (float)at.y - r * 0.15f,
            (float)at.x - r * 0.3f, (float)at.y + r * 0.2f, (float)at.x + r * 0.15f, (float)at.y + r * 0.7f }), Color(0.03f, 0.04f, 0.06f, 1), 1.6f, true);
        return;
    }
    glow(p, at.x, at.y, r * (l.future ? 5.4f : 4.2f), l.light, 0.85f * l.beat);
    glow(p, at.x, at.y, r * 2.2f, l.light, 1.0f);
    for (int i = 0; i < 9; i++) {
        const float k = (float)i / 8.0f;
        p.c->draw_circle(at, r * (1.0f - k * 0.85f), l.light.lerp(Color(1, 1, 0.97f, 1), k * 0.95f), true, -1.0f, true);
    }
    // Currents moving over it.
    for (int i = 0; i < 3; i++) {
        PackedVector2Array wave;
        for (int k = 0; k <= 16; k++) {
            const float s = -1.0f + 2.0f * k / 16.0f;
            const float y = (i - 1) * 0.42f + 0.12f * Math::sin(s * 4.0f + l.time * (2.0f + i) * (l.future ? 3.0f : 1.0f));
            const float wide = Math::sqrt(Math::max(0.0f, 1.0f - y * y)) * 0.92f;
            wave.push_back(at + Vector2(s * wide, y) * r);
        }
        p.c->draw_polyline(wave, with_alpha(l.light.darkened(0.15f), 0.45f), 1.5f, true);
    }
}

void crack(const Pen &p, const Look &l, const PackedVector2Array &line) {
    p.c->draw_polyline(line, with_alpha(VIOLET, 0.16f * l.beat), 11.0f, true);
    p.c->draw_polyline(line, with_alpha(VIOLET, 0.4f * l.beat), 5.0f, true);
    p.c->draw_polyline(line, VIOLET.lightened(0.6f), 1.5f, true);
}

void debris(const Pen &p, const Look &l, float rx, float ry) {
    if (l.past) return;
    for (int i = 0; i < (l.future ? 34 : 13); i++) {
        const float a = noise(i, 5) * TAU + l.time * (0.02f + 0.035f * noise(i, 6));
        const float d = 0.75f + noise(i, 7) * 0.5f;
        const Vector2 at(Math::cos(a) * d * rx, Math::sin(a) * d * ry);
        const float s = 1.4f + noise(i, 8) * noise(i, 9) * 6.0f;
        const float spin = l.time * (0.3f + noise(i, 10)) + i;
        PackedVector2Array rock;
        PackedColorArray cols;
        for (int k = 0; k < 5; k++) {
            const float b = spin + TAU * k / 5.0f;
            const Vector2 n(Math::cos(b), Math::sin(b));
            rock.push_back(at + n * s * (0.6f + 0.5f * noise(i, 20 + k)));
            cols.push_back(lit_color(l.hull, n.x, n.y, 0.3f, l.rim));
        }
        p.c->draw_polygon(rock, cols);
    }
}

// A ring of radius r lying across an axis that leans by `lean`, and is seen
// from above by `tilt`.
Ring flat_ring(const Vector2 &at, float r, float lean, float tilt, float thick) {
    const float c = Math::cos(lean), s = Math::sin(lean);
    return Ring{ at, V3{ c * r, s * r, 0 }, V3{ -s * Math::cos(tilt) * r, c * Math::cos(tilt) * r, Math::sin(tilt) * r }, thick };
}

// Twelve marks round a ring, like a clock. One after another lights up.
void clock_marks(const Pen &p, const Look &l, const Ring &r, float turn, bool front, float from, float to) {
    const int now = (int)(l.time * (l.future ? 7.0f : 1.6f)) % 12;
    for (int i = 0; i < 12; i++) {
        const float a = Math::fposmod(TAU * i / 12 + turn, TAU);
        if (a < from || a > to) continue;
        const V3 at = r.point(a);
        if ((at.z >= 0.0f) != front) continue;
        const V3 ahead = r.u * -Math::sin(a) + r.v * Math::cos(a);
        const Vector2 d = ahead.flat() / r.radius();
        const Vector2 c = r.at + at.flat();
        const float k = 1.0f + 0.25f * at.z / r.radius();
        const float big = i % 3 == 0 ? 1.45f : 1.0f;
        if (d.length() > 0.22f) {
            tube(p, c - d * 5.0f * big, c + d * 5.0f * big, r.thick * 1.3f * k, r.thick * 1.3f * k, front ? l.trim : l.trim.darkened(0.4f), l.rim);
        } else {
            ball3(p, c, r.thick * 1.35f * k, front ? l.trim : l.trim.darkened(0.4f), l.rim);
        }
        const bool running = (l.past || l.future) && !l.mom;
        const float on = !running ? 0.0f : (i == now ? 1.0f : 0.3f);
        if (on > 0.0f) {
            glow(p, c.x, c.y, (9.0f + 16.0f * on) * k, l.light, front ? 0.4f + on * 0.6f : 0.3f * on);
            p.c->draw_circle(c, (1.8f + on * 1.4f) * k * big, l.light.lightened(0.3f + 0.4f * on), true, -1.0f, true);
        } else {
            p.c->draw_circle(c, 2.2f * k * big, l.unlit, true, -1.0f, true);
        }
    }
}

void station(const Pen &p, const Look &l) {
    const Vector2 core(0, -12);
    const float move = l.past ? l.time : (l.future ? l.time * 3.2f : 4.0f);
    const float shake = l.future ? 1.5f * Math::sin(l.time * 23.0f) : 0.0f;

    // The big ring people live in, and two rings that rock round the core.
    const Ring home = flat_ring(core, 222.0f, l.past ? -0.1f : -0.13f, 1.22f, 12.5f);
    const Ring outer = flat_ring(core + Vector2(shake, 0), 108.0f, 0.75f + 0.16f * Math::sin(move * 0.35f), 0.82f + 0.13f * Math::sin(move * 0.5f), 6.2f);
    const Ring inner = flat_ring(core + Vector2(-shake, 0), 74.0f, -0.85f + 0.2f * Math::sin(move * 0.45f + 1.0f), 0.86f + 0.14f * Math::sin(move * 0.6f), 4.6f);
    const float turn = l.past ? l.time * 0.1f : (l.future ? l.time * 0.04f : 0.0f);
    const float from = l.past ? 0.0f : 0.55f, to = TAU;
    const float spin = move * 0.22f;
    // In the Present and the Future, a piece of the outer ring has gone.
    const float out_from = l.past ? 0.0f : 0.5f;

    debris(p, l, 275, 120);

    ring_half(p, home, false, l.hull, l.rim, from, to);
    ring_joins(p, l, home, 16, turn, false, from, to);
    ring_half(p, outer, false, l.trim.lerp(l.hull, 0.35f), l.rim, out_from, TAU);
    clock_marks(p, l, outer, spin, false, out_from, TAU);
    ring_half(p, inner, false, l.hull.lightened(0.08f), l.rim);

    // Upper tower: command deck, dome and aerials.
    turned(p, Vector2(0, -70), Vector2(0, -1), { 0, 8, 12, 17, 22, 19, 40, 19, 46, 33, 62, 35, 68, 29, 86, 24, 92, 18, 104, 15 }, l.hull, l.rim);
    tube(p, Vector2(0, -118), Vector2(0, -121), 36, 36, l.trim, l.rim);
    tube(p, Vector2(0, -158), Vector2(0, -161), 21, 21, l.trim, l.rim);
    ball3(p, Vector2(0, -174), 15, l.past ? Color(0.45f, 0.7f, 0.85f, 1) : l.panel.lightened(0.15f), l.rim, 0.85f);
    tube(p, Vector2(0, -184), Vector2(0, -212), 1.7f, 0.8f, l.hull, l.rim);
    beacon(p, l, 0, -212);
    tube(p, Vector2(20, -148), Vector2(40, -160), 2.0f, 1.8f, l.hull, l.rim);
    dish(p, l, Vector2(41, -161), 15.0f, -0.6f);
    tube(p, Vector2(-20, -148), Vector2(-38, -176), 1.6f, 0.8f, l.hull, l.rim);
    for (int col = -3; col <= 3; col++) pane(p, l, Vector2(col * 8.6f, -127), Vector2(2.8f, 0), Vector2(0, 2.8f), window_lit(l, 3, col + 40));
    for (int row = 0; row < 2; row++) {
        for (int col = -1; col <= 1; col++) pane(p, l, Vector2(col * 10.0f, -142.0f - row * 9.5f), Vector2(2.6f, 0), Vector2(0, 2.7f), window_lit(l, row + 5, col + 80));
    }

    // Lower tower: the Core Chamber is the room right below the core.
    turned(p, Vector2(0, 46), Vector2(0, 1), { 0, 8, 10, 17, 32, 20, 40, 34, 72, 35, 79, 25, 94, 19, 101, 11, 122, 1.5f }, l.hull, l.rim);
    tube(p, Vector2(0, 86), Vector2(0, 89), 35.5f, 35.5f, l.trim, l.rim);
    tube(p, Vector2(0, 115), Vector2(0, 118), 36.5f, 36.5f, l.trim, l.rim);
    tube(p, Vector2(0, 138), Vector2(0, 140), 20, 20, l.trim, l.rim);
    for (int side = -1; side <= 1; side += 2) {
        p.poly(points({ side * 21.0f, 124, side * 50.0f, 140, side * 46.0f, 149, side * 15.0f, 140 }), l.hull.darkened(side < 0 ? 0.15f : 0.5f));
    }

    // Two beams hold the core between the towers.
    if (l.past || l.future) {
        for (int i = 0; i < 4; i++) {
            const float w = 9.0f - i * 2.2f;
            p.rect(-w * 0.5f, -72, w, 122, with_alpha(l.light.lightened(i * 0.25f), 0.22f * l.beat));
        }
    }
    energy_core(p, l, core, 27.0f);

    ring_half(p, inner, true, l.hull.lightened(0.08f), l.rim);
    ring_half(p, outer, true, l.trim.lerp(l.hull, 0.35f), l.rim, out_from, TAU);
    clock_marks(p, l, outer, spin, true, out_from, TAU);

    ring_half(p, home, true, l.hull, l.rim, from, to);
    ring_joins(p, l, home, 16, turn, true, from, to);
    ring_windows(p, l, home, 112, turn, 77, from, to);
    moms_window(p, l, 0, 102, 24, 13);

    if (l.future) {
        crack(p, l, points({ -22, -152, -8, -140, -14, -130, 6, -116 }));
        crack(p, l, points({ -150, 44, -132, 52, -128, 64, -106, 62 }));
        crack(p, l, points({ 30, 90, 20, 100, 28, 110, 16, 124 }));
        for (int i = 0; i < 3; i++) {
            // Sparks jump from the core to the inner ring.
            const int k = (int)(l.time * 9.0f) + i * 40;
            const Vector2 end = inner.at + inner.point(noise(k, 2) * TAU).flat();
            PackedVector2Array bolt;
            for (int j = 0; j <= 6; j++) {
                const float u = j / 6.0f;
                bolt.push_back(core.lerp(end, u) + Vector2(noise(k, j + 5) - 0.5f, noise(k, j + 15) - 0.5f) * 20.0f * Math::sin(u * PI));
            }
            p.c->draw_polyline(bolt, with_alpha(VIOLET.lightened(0.6f), 0.8f), 1.5f, true);
        }
    }
}

} // namespace

void space_art::draw_station(const Pen &p, int era, float time, bool mom_window) {
    station(p, look_for(era, time, mom_window));
}

void space_art::draw_rocket(const Pen &p, float time, const Color &hull, const Color &trim, const Color &window,
        const Color &rim, int windows) {
    const Color fire(0.5f, 0.85f, 1.0f, 1.0f);

    // A trail that narrows and fades behind it, in two layers.
    for (int layer = 0; layer < 2; layer++) {
        const float wide = layer == 0 ? 6.0f : 2.5f;
        const Color near = with_alpha(layer == 0 ? fire : fire.lightened(0.5f), layer == 0 ? 0.35f : 0.5f);
        const Color gone = with_alpha(fire, 0.0f);
        Triangles trail;
        const int top = trail.add(Vector2(-40, -wide), gone), mid = trail.add(Vector2(-40, 0), near);
        const int low = trail.add(Vector2(-40, wide), gone), end = trail.add(Vector2(layer == 0 ? -235.0f : -150.0f, 0), gone);
        const int order[6] = { top, mid, end, mid, low, end };
        for (int i : order) trail.idx.push_back(i);
        trail.draw(p);
    }

    // The flame, then the engine it comes out of.
    const float flame = 18.0f + 4.0f * Math::sin(time * 30.0f) + 2.0f * Math::sin(time * 47.0f);
    glow(p, -44, 0, 34, fire, 0.9f);
    p.c->draw_colored_polygon(points({ -38, -5.5f, -38, 5.5f, -43, 4.5f, -38 - flame, 0, -43, -4.5f }), with_alpha(fire, 0.8f));
    p.c->draw_colored_polygon(points({ -38, -3, -38, 3, -38 - flame * 0.6f, 0 }), Color(0.95f, 1.0f, 1.0f, 1.0f));
    turned(p, Vector2(-40, 0), Vector2(1, 0), { 0, 7.0f, 3, 6.2f, 8, 4.8f, 12, 6.5f }, Color(0.34f, 0.37f, 0.44f, 1), rim);

    // Fins above and below, swept back. The third one faces the viewer.
    for (int side = -1; side <= 1; side += 2) {
        const Color lit = side < 0 ? trim.lightened(0.15f) : trim.darkened(0.45f);
        PackedColorArray shade;
        shade.push_back(lit); shade.push_back(lit.darkened(0.35f)); shade.push_back(lit.darkened(0.2f)); shade.push_back(lit.lightened(0.1f));
        p.c->draw_polygon(points({ -10, side * 8.0f, -33, side * 23.0f, -38, side * 22.0f, -31, side * 8.0f }), shade);
        p.c->draw_polyline(points({ -10, side * 8.0f, -33, side * 23.0f, -38, side * 22.0f }), with_alpha(lit.lightened(0.35f), 0.8f), 1.0f, true);
    }

    turned(p, Vector2(-31, 0), Vector2(1, 0), { 0, 8.0f, 5, 10.2f, 12, 11.2f, 36, 11.2f, 48, 9.4f, 58, 6.2f, 65, 2.8f, 68, 0.8f }, hull, rim);
    tube(p, Vector2(-24, 0), Vector2(-21, 0), 11.2f, 11.6f, trim, rim);
    tube(p, Vector2(8, 0), Vector2(10, 0), 11.5f, 11.2f, trim, rim);
    tube(p, Vector2(-34, 1.5f), Vector2(-15, 1.0f), 1.7f, 1.2f, trim, rim);

    // Round windows, and the glass of the cockpit.
    const float gap = windows > 2 ? 6.6f : 9.0f;
    for (int i = 0; i < windows; i++) {
        const float x = -7.0f + (i - (windows - 1) * 0.5f) * gap;
        glow(p, x, -1.5f, 9, window, 0.6f);
        p.c->draw_circle(Vector2(x, -1.5f), 3.0f, hull.darkened(0.6f), true, -1.0f, true);
        p.c->draw_circle(Vector2(x, -1.5f), 2.2f, window, true, -1.0f, true);
    }
    const PackedVector2Array glass = points({ 13, -7.8f, 19, -7.2f, 26, -4.6f, 30, -1.6f, 25, -0.6f, 14, -1.2f });
    p.c->draw_colored_polygon(glass, window.darkened(0.25f));
    p.c->draw_colored_polygon(points({ 14, -7, 19, -6.4f, 24, -4.4f, 14, -4.6f }), window.lightened(0.45f));
    PackedVector2Array frame = glass;
    frame.push_back(glass[0]);
    p.c->draw_polyline(frame, hull.darkened(0.55f), 1.1f, true);
}

void space_art::draw_lost_ship(const Pen &p, float time, float age) {
    const float WINDOW_SECONDS = 0.16f;  // between two windows
    const Color hull(0.56f, 0.60f, 0.69f, 1.0f), trim(0.50f, 0.36f, 0.26f, 1.0f);
    const int lit = (int)Math::clamp((age - 1.0f) / WINDOW_SECONDS, 0.0f, (float)LOST_CREW);
    const float awake = (float)lit / LOST_CREW;
    const Color rim = COLD.darkened(0.3f).lerp(AMBER, awake * 0.6f);
    if (awake > 0.0f) glow(p, 0, 0, 420, AMBER, 0.45f * awake);

    // Cold engines, then fins like the rocket's.
    for (int i = -1; i <= 1; i++) {
        turned(p, Vector2(-404, i * 43.0f), Vector2(1, 0), { 0, 18, 10, 16, 26, 11, 44, 17, 56, 17 }, Color(0.30f, 0.33f, 0.40f, 1), rim);
        p.oval(-404, i * 43.0f, 4, 14, HOLE);
    }
    for (int side = -1; side <= 1; side += 2) {
        const Color lit_fin = side < 0 ? trim.lightened(0.1f) : trim.darkened(0.45f);
        PackedColorArray shade;
        shade.push_back(lit_fin); shade.push_back(lit_fin.darkened(0.35f)); shade.push_back(lit_fin.darkened(0.2f)); shade.push_back(lit_fin);
        p.c->draw_polygon(points({ -190, side * 78.0f, -356, side * 148.0f, -390, side * 144.0f, -336, side * 74.0f }), shade);
        p.c->draw_polyline(points({ -190, side * 78.0f, -356, side * 148.0f, -390, side * 144.0f }), with_alpha(lit_fin.lightened(0.3f), 0.8f), 1.5f, true);
    }

    turned(p, Vector2(-356, 0), Vector2(1, 0), { 0, 68, 24, 78, 70, 84, 560, 88, 620, 78, 668, 60, 704, 38, 724, 18, 732, 4 }, hull, rim);
    tube(p, Vector2(-318, 0), Vector2(-306, 0), 82.5f, 83.5f, trim, rim);
    tube(p, Vector2(222, 0), Vector2(232, 0), 87.5f, 86.0f, trim, rim);
    for (int i = 0; i < 3; i++) {
        const float x = -160.0f + i * 125.0f;
        p.line(x, -85, x, 85, Color(0.03f, 0.04f, 0.07f, 0.4f), 1.5f);
    }

    // The cockpit, which lights up with the rest.
    const Color dark_glass(0.06f, 0.09f, 0.14f, 1.0f);
    const Color bright = AMBER.lerp(WARM_WHITE, 0.4f);
    p.c->draw_colored_polygon(points({ 244, -60, 284, -52, 322, -36, 348, -14, 312, -8, 246, -12 }), hull.darkened(0.6f));
    p.c->draw_colored_polygon(points({ 249, -55, 283, -47, 318, -32, 338, -17, 310, -13, 250, -17 }), dark_glass.lerp(bright.darkened(0.15f), awake));
    p.c->draw_colored_polygon(points({ 252, -52, 282, -44, 312, -31, 254, -35 }), with_alpha(dark_glass.lightened(0.25f).lerp(WARM_WHITE, awake), 0.8f));

    // Damage from long ago: a torn hole, and scorch marks round it.
    for (int i = 0; i < 4; i++) p.oval(-160, 58, 48.0f - i * 8.0f, 17.0f - i * 2.5f, Color(0.02f, 0.02f, 0.04f, 0.16f));
    p.c->draw_colored_polygon(points({ -190, 52, -168, 45, -152, 55, -134, 50, -144, 68, -164, 64, -180, 69 }), Color(0.02f, 0.03f, 0.05f, 1));
    p.c->draw_polyline(points({ -190, 52, -180, 69, -164, 64, -144, 68, -134, 50 }), with_alpha(hull.lightened(0.2f), 0.55f), 1.2f, true);

    // One window for each of the crew, in three rows of eleven.
    for (int i = 0; i < LOST_CREW; i++) {
        const float x = -276.0f + (i % 11) * 45.0f;
        const float y = -56.0f + (i / 11) * 33.0f;
        p.shade(x - 2.5f, y - 2.5f, 25, 21, 6, hull.darkened(0.7f), hull.darkened(0.45f));
        if (i < lit) {
            const float fresh = Math::clamp(1.0f - (age - 1.0f - (i + 1) * WINDOW_SECONDS) * 2.0f, 0.0f, 1.0f);
            glow(p, x + 10, y + 8, 24.0f + fresh * 26.0f, AMBER, 0.7f + fresh);
            p.shade(x, y, 20, 16, 4, AMBER.lightened(0.6f + fresh * 0.3f), AMBER.lightened(0.25f + fresh * 0.4f));
        } else {
            p.shade(x, y, 20, 16, 4, Color(0.05f, 0.07f, 0.11f, 1), Color(0.10f, 0.13f, 0.19f, 1));
        }
    }
}
