#include "story_scene.h"
#include "art.h"
#include "pen.h"
#include "timeline.h"
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/gradient.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

using namespace godot;
using namespace godot::pen;

namespace {

const float W = 1152.0f;
const float H = 648.0f;

const float ERA_SECONDS = 5.0f;    // title: how long each time stays
const float ERA_CHANGE = 0.7f;     // title: how long the change takes
const float FADE_SECONDS = 0.8f;   // every scene fades in
const float FLASH_SECONDS = 1.8f;
const float WINDOW_SECONDS = 0.16f;  // lost ship: between two windows
const int LOST_CREW = 33;            // one window each

const char *const TITLE = "A CALL FROM TOMORROW";
const int TITLE_SIZE = 60;

const Color AMBER(1.0f, 0.72f, 0.3f, 1.0f);
const Color COLD(0.5f, 0.68f, 0.85f, 1.0f);
const Color VIOLET(0.72f, 0.55f, 1.0f, 1.0f);
const Color WARM_WHITE(1.0f, 0.96f, 0.88f, 1.0f);

// A repeatable random number from 0 to 1.
float noise(int a, int b = 0) {
    const float v = Math::sin((float)a * 12.9898f + (float)b * 78.233f) * 43758.5453f;
    return v - Math::floor(v);
}

float ease(float x) {
    x = Math::clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

Color era_color(int era) {
    return era == TIMELINE_PAST ? AMBER : (era == TIMELINE_FUTURE ? VIOLET : COLD);
}

// The scene being drawn lends its texture to glow() for the length of _draw().
// Not a Ref: one that outlived the engine would crash the game as it closes.
Texture2D *glow_source = nullptr;

// A soft round light.
void glow(const Pen &p, float x, float y, float radius, const Color &col, float strength) {
    if (!glow_source) return;
    p.c->draw_texture_rect(Ref<Texture2D>(glow_source), Rect2(x - radius, y - radius, radius * 2.0f, radius * 2.0f),
        false, with_alpha(col, Math::min(1.0f, strength)));
}

// Part of an ellipse, as points to draw a line through.
PackedVector2Array arc(float rx, float ry, float from, float to) {
    PackedVector2Array pts;
    for (int i = 0; i <= 48; i++) {
        const float a = Math::lerp(from, to, i / 48.0f);
        pts.push_back(Vector2(Math::cos(a) * rx, Math::sin(a) * ry));
    }
    return pts;
}

// The station: a tower with its core at the bottom, inside a wide ring, with
// solar panels near the top. About 520 across, centred on the ring.
// `mom_window` lights only the window of the Core Chamber.
void station(const Pen &p, int era, float time, bool mom_window = false) {
    const bool past = era == TIMELINE_PAST;
    const bool future = era == TIMELINE_FUTURE;
    const Color hull = past ? Color(0.66f, 0.57f, 0.5f, 1) : (future ? Color(0.33f, 0.27f, 0.45f, 1) : Color(0.27f, 0.33f, 0.42f, 1));
    const Color dark = hull.darkened(0.45f);
    const Color panel = past ? Color(0.25f, 0.4f, 0.62f, 1) : (future ? Color(0.24f, 0.16f, 0.4f, 1) : Color(0.14f, 0.2f, 0.3f, 1));
    const Color light = era_color(era);
    const Color unlit(0.05f, 0.07f, 0.11f, 1.0f);

    const float ring_x = 205.0f, ring_y = 50.0f;

    // Back half of the ring.
    p.c->draw_polyline(arc(ring_x, ring_y, PI, TAU), dark.darkened(0.25f), 15.0f, true);

    // Solar panels on two arms.
    for (int side = -1; side <= 1; side += 2) {
        p.line(side * 20.0f, -92, side * 236.0f, -92, dark, 6.0f);
        for (int i = 0; i < 3; i++) {
            // In the Future the outer right panel has broken away.
            const bool loose = future && side == 1 && i == 2;
            const float x = side * (98.0f + i * 58.0f) + (loose ? 34.0f : 0.0f);
            const float y = -92.0f + (loose ? -26.0f + Math::sin(time * 0.8f) * 5.0f : 0.0f);
            if (era != TIMELINE_PAST && side == -1 && i == 1) continue;  // lost long ago
            p.box(x - 25, y - 34, 50, 68, panel);
            for (int k = 1; k < 4; k++) p.line(x - 24, y - 34 + k * 17.0f, x + 24, y - 34 + k * 17.0f, panel.darkened(0.4f), 1.0f);
            p.line(x, y - 33, x, y + 33, panel.darkened(0.4f), 1.0f);
            if (past) p.line(x - 22, y - 30, x - 6, y - 30, Color(1, 1, 1, 0.45f), 2.0f);
        }
    }

    // Mast and dish at the top.
    p.line(0, -135, 0, -205, dark.lightened(0.15f), 4.0f);
    p.line(-14, -172, 14, -172, dark.lightened(0.15f), 3.0f);
    p.poly(points({ 4, -186, 32, -200, 28, -170 }), hull);
    const bool blink = past ? Math::fmod(time, 1.4f) < 0.7f : (future && Math::fmod(time, 0.5f) < 0.2f);
    if (blink) {
        glow(p, 0, -207, 20, light, 0.9f);
        p.dot(0, -207, 3.5f, light.lightened(0.4f));
    }

    // Core housing under the tower, then the core.
    p.poly(points({ -30, 92, 30, 92, 17, 132, -17, 132 }), dark);
    const bool running = era != TIMELINE_PRESENT;
    const float beat = future ? 0.7f + 0.3f * Math::sin(time * 9.0f) : 0.9f + 0.1f * Math::sin(time * 2.0f);
    if (running) glow(p, 0, 142, future ? 92.0f : 64.0f, light, 1.3f * beat);
    p.ball(0, 142, 17, running ? light : unlit.lightened(0.14f));

    // Tower.
    p.oval(0, -128, 31, 24, hull.lightened(0.1f));
    p.box(-32, -130, 64, 226, hull);
    p.rect(-32, -130, 12, 226, with_alpha(Color(1, 1, 1, 1), past ? 0.14f : 0.06f));
    p.rect(16, -130, 16, 226, Color(0, 0, 0, 0.25f));
    for (int band = 0; band < 3; band++) p.rect(-32, -82 + band * 62.0f, 64, 3, dark);

    // Tower windows. The Core Chamber's is near the bottom, in the middle.
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 3; col++) {
            const float x = -19.0f + col * 15.0f;
            const float y = -120.0f + row * 25.0f + (row > 4 ? 7.0f : 0.0f) + (row == 7 ? 7.0f : 0.0f);
            const bool moms = row == 7 && col == 1;
            bool lit = past && noise(row, col) > 0.12f;
            if (future) lit = noise(row + 9, col) > 0.72f && noise(row * 3 + col, (int)(time * 7.0f)) > 0.35f;
            if (mom_window) lit = moms;
            if (lit) {
                const Color w = mom_window ? AMBER : light;
                glow(p, x + 4, y + 5, mom_window ? 34.0f : 11.0f, w, mom_window ? 1.1f : 0.5f);
                p.rect(x, y, 8, 10, w.lightened(0.45f));
            } else {
                p.rect(x, y, 8, 10, unlit);
            }
        }
    }

    // Rooms at the ends of the ring, then its front half, across the tower.
    for (int side = -1; side <= 1; side += 2) {
        p.box(side * ring_x - 22, -19, 44, 38, hull);
        p.rect(side * ring_x - 12, -5, 24, 8, past ? light.lightened(0.4f) : unlit);
    }
    p.c->draw_polyline(arc(ring_x, ring_y, 0.0f, PI), Pen::edge(hull), 27.0f, true);
    p.c->draw_polyline(arc(ring_x, ring_y, 0.0f, PI), hull, 23.0f, true);
    p.c->draw_polyline(arc(ring_x, ring_y - 8.0f, 0.12f, PI - 0.12f), hull.lightened(0.25f), 2.5f, true);
    for (int i = 0; i < 25; i++) {
        const float a = 0.26f + (PI - 0.52f) * i / 24.0f;
        const float x = Math::cos(a) * ring_x, y = Math::sin(a) * ring_y;
        bool lit = past && noise(i, 77) > 0.1f;
        if (future) lit = noise(i, 41) > 0.75f && noise(i, (int)(time * 6.0f)) > 0.4f;
        if (mom_window) lit = false;
        if (lit) glow(p, x, y + 1, 9, light, 0.45f);
        p.rect(x - 3.5f, y - 2.5f, 7, 7, lit ? light.lightened(0.45f) : unlit);
    }

    if (future) {
        // Glowing cracks, and pieces drifting away.
        const PackedVector2Array cracks[3] = {
            points({ -30, -60, -14, -44, -20, -26, 4, -8, -4, 10 }),
            points({ 30, 44, 12, 56, 18, 72, -6, 90 }),
            points({ -150, 24, -132, 34, -126, 46, -108, 44 }),
        };
        for (const PackedVector2Array &crack : cracks) {
            p.c->draw_polyline(crack, with_alpha(VIOLET, 0.25f * beat), 8.0f, true);
            p.c->draw_polyline(crack, VIOLET.lightened(0.45f), 2.0f, true);
        }
    }
    if (!past) {
        for (int i = 0; i < (future ? 22 : 8); i++) {
            const float a = noise(i, 5) * TAU + time * (0.03f + 0.04f * noise(i, 6));
            const float d = 150.0f + noise(i, 7) * 150.0f;
            const float x = Math::cos(a) * d, y = Math::sin(a) * d * 0.6f - 10.0f;
            const float s = 2.0f + noise(i, 8) * 4.0f;
            p.c->draw_colored_polygon(points({ x - s, y + s * 0.4f, x + s * 0.2f, y - s, x + s, y + s * 0.6f }),
                future ? hull.lightened(0.2f) : hull);
        }
    }
}

// A ship flying to the right, about 70 long, with its engine on.
void small_ship(const Pen &p, float time, const Color &hull, const Color &window, int windows) {
    for (int i = 0; i < 12; i++) {
        p.oval(-40.0f - i * 13.0f, 0, 11.0f, 4.5f - i * 0.3f, Color(0.55f, 0.85f, 1.0f, 0.2f * (1.0f - i / 12.0f)));
    }
    const float flame = 14.0f + 5.0f * Math::sin(time * 30.0f);
    glow(p, -38, 0, 24, Color(0.5f, 0.85f, 1.0f, 1.0f), 0.8f);
    p.c->draw_colored_polygon(points({ -32, -6, -32, 6, -32 - flame, 0 }), Color(0.8f, 0.95f, 1.0f, 0.95f));
    p.poly(points({ -26, -8, -38, -22, -14, -10 }), hull.darkened(0.3f));
    p.poly(points({ -26, 8, -38, 22, -14, 10 }), hull.darkened(0.4f));
    p.poly(points({ -33, -10, 10, -11, 26, -6, 36, 0, 26, 6, 10, 11, -33, 10 }), hull);
    p.rect(-30, -8, 40, 3, with_alpha(Color(1, 1, 1, 1), 0.2f));
    for (int i = 0; i < windows; i++) {
        p.rect(-24.0f + i * 8.0f, -2.5f, 5, 5, window);
    }
    p.poly(points({ 14, -7, 25, -4, 29, 0, 14, 0 }), window.lightened(0.2f));
}

} // namespace

void StoryScene::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_scene", "scene"), &StoryScene::set_scene);
    ClassDB::bind_method(D_METHOD("get_scene"), &StoryScene::get_scene);
    ClassDB::bind_method(D_METHOD("next_era"), &StoryScene::next_era);
    ClassDB::bind_method(D_METHOD("get_era"), &StoryScene::get_era);
}

void StoryScene::_ready() {
    title_font.instantiate();
    title_font->set_base_font(get_theme_default_font());
    title_font->set_spacing(TextServer::SPACING_GLYPH, 9);

    // Bright in the middle, and fading to nothing at the edge.
    PackedFloat32Array offsets;
    PackedColorArray colors;
    const int STOPS = 8;
    for (int i = 0; i <= STOPS; i++) {
        const float u = (float)i / STOPS;
        offsets.push_back(u);
        colors.push_back(Color(1, 1, 1, (1.0f - u) * (1.0f - u)));
    }
    Ref<Gradient> gradient;
    gradient.instantiate();
    gradient->set_offsets(offsets);
    gradient->set_colors(colors);
    glow_texture.instantiate();
    glow_texture->set_gradient(gradient);
    glow_texture->set_width(256);
    glow_texture->set_height(256);
    glow_texture->set_fill(GradientTexture2D::FILL_RADIAL);
    glow_texture->set_fill_from(Vector2(0.5f, 0.5f));
    glow_texture->set_fill_to(Vector2(1.0f, 0.5f));
}

void StoryScene::set_scene(const String &p_scene) {
    if (p_scene == scene) return;  // the same scene carries on
    scene = p_scene;
    age = 0.0f;
    era = TIMELINE_PAST;
    era_age = ERA_CHANGE;
    queue_redraw();
}

String StoryScene::get_scene() const { return scene; }

void StoryScene::set_signal(const VoiceSignal &p_signal) {
    signal = p_signal;
    queue_redraw();
}

void StoryScene::next_era() {
    era = (era + 1) % (int)TIMELINE_COUNT;
    era_age = 0.0f;
}

int StoryScene::get_era() const { return era; }

void StoryScene::_process(double delta) {
    if (!is_visible_in_tree()) return;
    time += (float)delta;
    age += (float)delta;
    era_age += (float)delta;
    if (scene == "title" && era_age > ERA_SECONDS) next_era();
    queue_redraw();
}

void StoryScene::_at(float x, float y, float scale_x, float scale_y, float angle) {
    draw_set_transform(view_origin + Vector2(x, y) * view_scale, angle, Vector2(scale_x, scale_y) * view_scale);
}

void StoryScene::_draw() {
    const Pen p{ this };
    glow_source = glow_texture.ptr();
    const Vector2 size = get_size();
    view_scale = Math::min((float)size.x / W, (float)size.y / H);
    if (view_scale <= 0.0f) return;
    const float picture_height = H * view_scale;
    const bool tall = picture_height < size.y - 1.0f;
    view_origin = Vector2((size.x - W * view_scale) * 0.5f, 0.0f);
    extra = view_origin.x / view_scale;

    const Color warm_top(0.1f, 0.05f, 0.05f, 1), warm_bottom(0.2f, 0.1f, 0.07f, 1);
    const Color cold_top(0.02f, 0.035f, 0.07f, 1), cold_bottom(0.05f, 0.09f, 0.15f, 1);
    const Color violet_top(0.05f, 0.025f, 0.11f, 1), violet_bottom(0.13f, 0.06f, 0.23f, 1);

    if (scene == "title") {
        const float change = Math::clamp(era_age / ERA_CHANGE, 0.0f, 1.0f);
        const Color tops[3] = { warm_top, cold_top, violet_top };
        const Color bottoms[3] = { warm_bottom, cold_bottom, violet_bottom };
        const int before = (era + 2) % 3;
        const Color light = era_color(before).lerp(era_color(era), change);
        _draw_sky(tops[before].lerp(tops[era], change), bottoms[before].lerp(bottoms[era], change), light);
        _draw_planet(light);

        const float bob = Math::sin(time * 0.6f) * 5.0f;
        // While it changes, the station jumps between the two times.
        const bool flicker = change < 1.0f && noise((int)(era_age * 22.0f), 9) > change;
        const float jump = (1.0f - change) * (noise((int)(era_age * 22.0f), 4) - 0.5f) * 70.0f;
        _at(W * 0.5f + jump, 298 + bob, 0.84f);
        station(p, flicker ? before : era, time);
        if (change < 1.0f) {
            _at(0, 0);
            for (int i = 0; i < 9; i++) {
                const int k = (int)(era_age * 22.0f);
                p.rect(W * 0.18f + noise(i, k) * 240.0f, 150.0f + noise(i, k + 1) * 320.0f, 160.0f + noise(i, k + 2) * 340.0f,
                    2.0f + noise(i, k + 3) * 6.0f, with_alpha(light, 0.35f * (1.0f - change)));
            }
            p.rect(-W, -H, W * 3, H * 3, with_alpha(light, 0.28f * (1.0f - change)));
        }
        _draw_title(92);
    } else if (scene == "past" || scene == "escape") {
        _draw_sky(warm_top, warm_bottom, AMBER);
        _draw_planet(AMBER);
        _at(W * 0.5f - (scene == "escape" ? 130.0f : 0.0f), 238 + Math::sin(time * 0.6f) * 4.0f, 0.84f + Math::min(age, 20.0f) * 0.002f);
        station(p, TIMELINE_PAST, time);
        if (scene == "escape") {
            const float go = age * 0.12f + age * age * 0.012f;
            _at(W * 0.5f + 40.0f + go * 330.0f, 250.0f - go * 90.0f, 1.25f, 1.25f, -0.26f);
            small_ship(p, time, Color(0.8f, 0.82f, 0.86f, 1), AMBER.lightened(0.4f), 4);
        }
    } else if (scene == "arrive" || scene == "home") {
        const bool home = scene == "home";
        _draw_sky(cold_top, cold_bottom, COLD);
        _draw_planet(COLD);
        _at(home ? W * 0.36f : W * 0.6f, 238 + Math::sin(time * 0.6f) * 4.0f, 0.84f);
        station(p, TIMELINE_PRESENT, time, home);
        const float go = home ? ease(age / 9.0f) : ease(age / 7.0f);
        if (home) {
            _at(W * 0.55f + go * 330.0f, 262.0f - go * 120.0f, 1.1f, 1.1f, -0.3f);
        } else {
            _at(70.0f + go * 300.0f, 330.0f - go * 95.0f, 1.1f, 1.1f, -0.24f);
        }
        small_ship(p, time, Color(0.62f, 0.3f, 0.32f, 1), Color(0.7f, 0.95f, 1.0f, 1), 2);
    } else if (scene == "flash" || scene == "wake") {
        _draw_room();
    } else if (scene == "signal") {
        const bool clear = signal.glitch <= 0.0f;
        _draw_sky(violet_top, violet_bottom, signal.color);
        _at(0, 0);
        glow(p, W * 0.5f, 215, 330, clear ? AMBER : VIOLET, 0.35f);
        // Faint rings spread out from the middle, like a broadcast.
        for (int i = 0; i < 4; i++) {
            const float ring = Math::fmod(time * 0.18f + i * 0.25f, 1.0f);
            PackedVector2Array circle = arc(60.0f + ring * 460.0f, (60.0f + ring * 460.0f) * 0.42f, 0.0f, TAU);
            for (int64_t k = 0; k < circle.size(); k++) circle[k] = circle[k] + Vector2(W * 0.5f, 215);
            draw_polyline(circle, with_alpha(signal.color, 0.22f * (1.0f - ring)), 1.5f, true);
        }
        art::draw_wave(this, Rect2(96, 95, W - 192, 240), time, signal);
    } else if (scene == "rift") {
        _draw_rift();
    } else if (scene == "ship") {
        _draw_sky(cold_top, Color(0.09f, 0.08f, 0.14f, 1), Color(0.6f, 0.6f, 0.9f, 1));
        _draw_lost_ship();
    } else if (scene == "photo") {
        _draw_photo();
    } else if (scene == "end") {
        _draw_sky(Color(0.04f, 0.05f, 0.12f, 1), Color(0.24f, 0.13f, 0.14f, 1), AMBER);
        _at(0, 0);
        glow(p, W * 0.5f, 520, 420, AMBER, 0.55f);
        _draw_title(250);
    } else {
        _draw_sky(cold_top, cold_bottom, COLD);
    }

    // A soft dark strip behind the text, then the fade-in.
    draw_set_transform(Vector2(), 0.0f, Vector2(1.0f, 1.0f));
    // In a tall window the strip also covers where the picture ends.
    const float strip = size.y * 0.46f;
    const float solid_y = tall ? Math::min((float)size.y - strip * 0.5f, picture_height - 2.0f) : size.y - strip * 0.5f;
    const Color none(0.01f, 0.015f, 0.03f, 0.0f), full(0.01f, 0.015f, 0.03f, tall ? 1.0f : 0.9f);
    p.shade(0, solid_y - strip * 0.5f, size.x, strip * 0.5f, 0, none, full);
    p.rect(0, solid_y, size.x, size.y - solid_y, full);

    if (scene == "flash" && age < FLASH_SECONDS) {
        p.rect(0, 0, size.x, size.y, Color(1, 1, 1, 1.0f - ease(age / FLASH_SECONDS)));
    } else if (age < FADE_SECONDS) {
        p.rect(0, 0, size.x, size.y, Color(0, 0, 0, 1.0f - ease(age / FADE_SECONDS)));
    }
    glow_source = nullptr;
}

void StoryScene::_draw_sky(const Color &top, const Color &bottom, const Color &haze) {
    const Pen p{ this };
    _at(0, 0);
    const float wide = W + extra * 2.0f;
    p.shade(-extra - 4, -4, wide + 8, H + 8, 0, top, bottom);
    // Clouds of light, very faint.
    glow(p, 250, 150, 340, haze, 0.16f);
    glow(p, 930, 300, 420, haze, 0.14f);
    // Stars: nearer ones are bigger and drift faster.
    for (int i = 0; i < (int)(170.0f * wide / W); i++) {
        const float depth = noise(i, 3);
        const float x = Math::fmod(noise(i, 1) * wide + time * (1.0f + depth * 5.0f), wide) - extra;
        const float y = noise(i, 2) * H;
        const float twinkle = 0.55f + 0.45f * Math::sin(time * (0.8f + noise(i, 4) * 2.0f) + i);
        const Color star = WARM_WHITE.lerp(haze, noise(i, 5) * 0.6f);
        p.dot(x, y, 0.5f + depth * depth * 1.5f, with_alpha(star, (0.3f + 0.6f * depth) * twinkle));
        if (depth > 0.97f) glow(p, x, y, 9, star, 0.5f * twinkle);
    }
}

void StoryScene::_draw_planet(const Color &rim) {
    const Pen p{ this };
    _at(0, 0);
    // Only its upper edge is in view, at the bottom of the picture.
    const float x = W * 0.5f + 40.0f, y = 1290.0f, r = 860.0f;
    for (int i = 0; i < 6; i++) p.c->draw_arc(Vector2(x, y), r + 3.0f + i * 5.0f, PI * 1.15f, PI * 1.85f, 90, with_alpha(rim, 0.16f - i * 0.025f), 7.0f, true);
    p.c->draw_circle(Vector2(x, y), r, rim.darkened(0.86f));
    p.c->draw_arc(Vector2(x, y), r, PI * 1.15f, PI * 1.85f, 90, with_alpha(rim.lightened(0.3f), 0.8f), 2.0f, true);
}

void StoryScene::_draw_title(float y) {
    if (title_font.is_null()) return;
    _at(0, 0);
    const float width = title_font->get_string_size(TITLE, HORIZONTAL_ALIGNMENT_LEFT, -1, TITLE_SIZE).x;
    // The last letter's spacing is not part of what is seen.
    const Vector2 at((W - width + 9.0f) * 0.5f, y);

    const float apart = 5.0f + 2.5f * Math::sin(time * 1.3f);
    draw_string_outline(title_font, at, TITLE, HORIZONTAL_ALIGNMENT_LEFT, -1, TITLE_SIZE, 26, with_alpha(AMBER, 0.05f));
    draw_string_outline(title_font, at, TITLE, HORIZONTAL_ALIGNMENT_LEFT, -1, TITLE_SIZE, 14, with_alpha(AMBER, 0.08f));
    // Echoes of it in the Past and the Future.
    draw_string(title_font, at + Vector2(-apart, 1.0f), TITLE, HORIZONTAL_ALIGNMENT_LEFT, -1, TITLE_SIZE, with_alpha(AMBER, 0.55f));
    draw_string(title_font, at + Vector2(apart, -1.0f), TITLE, HORIZONTAL_ALIGNMENT_LEFT, -1, TITLE_SIZE, with_alpha(VIOLET, 0.65f));
    draw_string(title_font, at, TITLE, HORIZONTAL_ALIGNMENT_LEFT, -1, TITLE_SIZE, WARM_WHITE);
}

void StoryScene::_draw_room() {
    const Pen p{ this };
    _at(0, 0);
    const float floor_y = 300.0f;
    p.shade(-extra - 4, -4, W + extra * 2.0f + 8, floor_y + 4, 0, Color(0.03f, 0.045f, 0.075f, 1), Color(0.08f, 0.11f, 0.16f, 1));
    p.shade(-extra - 4, floor_y, W + extra * 2.0f + 8, H - floor_y + 4, 0, Color(0.09f, 0.115f, 0.16f, 1), Color(0.02f, 0.03f, 0.05f, 1));

    // Wall panels, and a shut door.
    const int more = (int)(extra / 142.0f) + 1;
    for (int i = -more; i < 8 + more; i++) {
        const float x = 14.0f + i * 142.0f;
        p.shade(x, 46, 130, floor_y - 62, 5, Color(0.075f, 0.1f, 0.145f, 1), Color(0.055f, 0.075f, 0.11f, 1));
        p.dot(x + 9, 56, 2, Color(0.18f, 0.22f, 0.3f, 1));
        p.dot(x + 121, 56, 2, Color(0.18f, 0.22f, 0.3f, 1));
    }
    p.box(868, 92, 124, floor_y - 92, Color(0.16f, 0.2f, 0.27f, 1));
    p.line(930, 94, 930, floor_y - 2, Color(0.04f, 0.05f, 0.08f, 1), 3.0f);
    const bool alarm = Math::fmod(time, 2.2f) < 1.1f;
    if (alarm) glow(p, 930, 76, 60, Color(1, 0.2f, 0.2f, 1), 0.6f);
    p.rect(912, 72, 36, 8, alarm ? Color(1.0f, 0.3f, 0.28f, 1) : Color(0.35f, 0.1f, 0.12f, 1));
    // Floor lines running towards the viewer, and cracks.
    for (int i = -8 - more * 3; i <= 8 + more * 3; i++) {
        p.line(W * 0.5f + i * 62.0f, floor_y, W * 0.5f + i * 210.0f, H, Color(0.04f, 0.055f, 0.085f, 1), 1.5f);
    }
    draw_polyline(points({ 250, 46, 268, 92, 244, 130, 276, 186, 262, 226 }), Color(0.02f, 0.03f, 0.05f, 1), 3.0f, true);
    draw_polyline(points({ 268, 92, 300, 112, 310, 140 }), Color(0.02f, 0.03f, 0.05f, 1), 2.0f, true);

    // One failing lamp, with Rin under it.
    const float lamp = noise((int)(time * 11.0f), 2) > 0.9f ? 0.35f : 1.0f;
    const float rin_x = W * 0.5f;
    for (int i = 0; i < 4; i++) {
        const float spread = 150.0f - i * 28.0f;
        draw_colored_polygon(points({ rin_x - 26, 30, rin_x + 26, 30, rin_x + spread, 372, rin_x - spread, 372 }),
            Color(0.55f, 0.78f, 1.0f, 0.045f * lamp));
    }
    p.oval(rin_x, 372, 150, 22, Color(0.55f, 0.78f, 1.0f, 0.1f * lamp));
    p.box(rin_x - 34, 18, 68, 13, Color(0.2f, 0.25f, 0.33f, 1));
    p.rect(rin_x - 26, 29, 52, 4, Color(0.8f, 0.93f, 1.0f, lamp));

    _at(rin_x, 314, 4.0f);
    art::draw_person(this, 0, 0.0f, time, false);
}

void StoryScene::_draw_rift() {
    const Pen p{ this };
    _at(0, 0);
    p.shade(-extra - 4, -4, W + extra * 2.0f + 8, H + 8, 0, Color(0.03f, 0.025f, 0.05f, 1), Color(0.1f, 0.06f, 0.05f, 1));

    const float x = W * 0.5f, y = 218.0f;
    glow(p, x, y, 430, AMBER, 0.9f);
    // A tear in the air whose edges never quite stay still.
    for (int layer = 0; layer < 3; layer++) {
        const float wide = (84.0f - layer * 22.0f) * ease(age / 2.0f);
        if (wide < 2.0f) continue;
        const float ripple = Math::min(4.0f, wide * 0.3f);
        PackedVector2Array tear;
        const int STEPS = 18;
        for (int side = 1; side >= -1; side -= 2) {
            for (int i = 0; i < STEPS; i++) {
                const float u = (float)i / STEPS;
                const float v = side > 0 ? u : 1.0f - u;
                const float edge = 0.5f + Math::sin(v * PI) * (wide + ripple * Math::sin(v * 21.0f + time * 3.0f + layer));
                tear.push_back(Vector2(x + side * edge, y - 158.0f + v * 316.0f));
            }
        }
        const Color fill = layer == 0 ? with_alpha(AMBER, 0.35f) : (layer == 1 ? with_alpha(AMBER.lightened(0.3f), 0.6f) : Color(1.0f, 0.95f, 0.8f, 0.95f));
        draw_colored_polygon(tear, fill);
    }
    for (int i = 0; i < 40; i++) {
        const float u = Math::fmod(noise(i, 1) + time * (0.06f + 0.1f * noise(i, 2)), 1.0f);
        p.dot(x + (noise(i, 3) - 0.5f) * 420.0f * (0.4f + u), 390.0f - u * 380.0f, 1.0f + 1.6f * noise(i, 4),
            with_alpha(AMBER.lightened(0.4f), 0.8f * Math::sin(u * PI)));
    }
    p.oval(x, 388, 210, 24, with_alpha(AMBER, 0.2f));

    // Rin, seen from behind, looking in.
    _at(x, 334, 3.6f);
    art::draw_person(this, 1, 0.0f, time, false);
}

void StoryScene::_draw_lost_ship() {
    const Pen p{ this };
    const float drift = Math::sin(time * 0.5f) * 4.0f;
    _at(W * 0.5f, 205 + drift, 1.0f, 1.0f, -0.03f);

    const Color hull(0.42f, 0.46f, 0.54f, 1.0f);
    const int lit = (int)Math::clamp((age - 1.0f) / WINDOW_SECONDS, 0.0f, (float)LOST_CREW);
    const float awake = (float)lit / LOST_CREW;
    if (awake > 0.0f) glow(p, 0, 0, 420, AMBER, 0.45f * awake);

    // Engines (cold), fins, hull and nose.
    for (int i = -1; i <= 1; i++) p.box(-392, i * 44.0f - 15, 46, 30, hull.darkened(0.5f));
    p.poly(points({ -320, -74, -372, -146, -214, -82 }), hull.darkened(0.3f));
    p.poly(points({ -320, 74, -372, 140, -214, 82 }), hull.darkened(0.45f));
    p.poly(points({ -356, -76, 214, -90, 302, -62, 366, -14, 372, 12, 310, 58, 214, 84, -356, 76 }), hull);
    p.poly(points({ -356, 28, 366, 22, 310, 58, 214, 84, -356, 76 }), hull.darkened(0.25f), false);
    p.line(-350, -70, 212, -84, hull.lightened(0.35f), 2.5f);
    for (int i = 0; i < 3; i++) p.line(-262.0f + i * 172.0f, -78.0f - i * 4.0f, -262.0f + i * 172.0f, 78, hull.darkened(0.35f), 2.0f);
    p.poly(points({ 250, -50, 300, -38, 342, -8, 262, -8 }), awake > 0.0f ? AMBER.lerp(WARM_WHITE, 0.3f).darkened(0.7f * (1.0f - awake)) : HOLE);
    // Damage from long ago.
    p.poly(points({ -190, 46, -164, 36, -150, 52, -132, 48, -146, 68, -178, 66 }), Color(0.08f, 0.09f, 0.12f, 1), false);

    // One window for each of the crew, in three rows of eleven.
    for (int i = 0; i < LOST_CREW; i++) {
        const float x = -300.0f + (i % 11) * 48.0f;
        const float y = -58.0f + (i / 11) * 32.0f;
        if (i < lit) {
            const float fresh = Math::clamp(1.0f - (age - 1.0f - (i + 1) * WINDOW_SECONDS) * 2.0f, 0.0f, 1.0f);
            glow(p, x + 10, y + 8, 24.0f + fresh * 26.0f, AMBER, 0.7f + fresh);
            p.box(x, y, 20, 16, AMBER.lightened(0.4f + fresh * 0.4f));
        } else {
            p.box(x, y, 20, 16, Color(0.1f, 0.12f, 0.17f, 1.0f));
        }
    }
}

void StoryScene::_draw_photo() {
    const Pen p{ this };
    _at(0, 0);
    p.shade(-extra - 4, -4, W + extra * 2.0f + 8, H + 8, 0, Color(0.13f, 0.085f, 0.065f, 1), Color(0.06f, 0.04f, 0.04f, 1));
    glow(p, W * 0.5f, 190, 480, AMBER, 0.6f);
    for (int i = 0; i < 26; i++) {
        const float u = Math::fmod(noise(i, 1) + time * 0.02f * (1.0f + noise(i, 2)), 1.0f);
        p.dot(noise(i, 3) * W + Math::sin(time * 0.4f + i) * 14.0f, u * 420.0f, 1.0f + noise(i, 4), with_alpha(AMBER, 0.35f * Math::sin(u * PI)));
    }

    // It turns over once, so its width shrinks to nothing and grows again.
    const float turn = ease((age - 2.2f) / 1.1f);
    const float wide = Math::max(0.02f, Math::abs(Math::cos(turn * PI)));
    const float x = W * 0.5f, y = 208.0f;
    const float zoom = 0.84f;
    const float w = 300.0f, h = 330.0f;
    const float tilt = -0.04f;

    _at(x + 8, y + 12, wide * zoom, zoom, tilt);
    p.shade(-w * 0.5f, -h * 0.5f, w, h, 6, Color(0, 0, 0, 0.4f), Color(0, 0, 0, 0.4f));
    _at(x, y, wide * zoom, zoom, tilt);
    p.shade(-w * 0.5f, -h * 0.5f, w, h, 5, Color(0.96f, 0.93f, 0.84f, 1), Color(0.86f, 0.8f, 0.68f, 1));

    if (turn < 0.5f) {
        // Front: Mom and Rin, outdoors at sunset.
        const float left = -w * 0.5f + 16.0f, top = -h * 0.5f + 16.0f;
        p.shade(left, top, w - 32, h - 80, 0, Color(0.97f, 0.72f, 0.42f, 1), Color(0.86f, 0.46f, 0.36f, 1));
        glow(p, 66, -70, 74, Color(1.0f, 0.95f, 0.75f, 1), 0.9f);
        p.dot(66, -70, 20, Color(1.0f, 0.95f, 0.78f, 1));
        p.shade(left, 48, w - 32, 53, 0, Color(0.36f, 0.4f, 0.28f, 1), Color(0.27f, 0.31f, 0.23f, 1));

        // Both at the same size and on the same ground, so that Rin is small
        // because he is six, and his hand meets hers.
        const float size = 3.3f * zoom;
        const float apart = 22.0f * size;
        const float mom_x = -48.0f * zoom, mom_y = 34.0f * zoom;
        _at(x + mom_x * wide, y + mom_y, wide * size, size, tilt);
        art::draw_mother(this, 1.0f);
        _at(x + (mom_x + apart * Math::cos(tilt)) * wide, y + mom_y + apart * Math::sin(tilt), wide * size, size, tilt);
        art::draw_young_rin(this);
    } else {
        // Back: her handwriting.
        Ref<Font> font = get_theme_default_font();
        if (font.is_valid()) {
            const Color ink(0.17f, 0.2f, 0.36f, 1.0f);
            _at(x, y, wide * zoom, zoom, tilt - 0.05f);
            draw_string(font, Vector2(-w * 0.5f, -22), "You kept", HORIZONTAL_ALIGNMENT_CENTER, w, 36, ink);
            draw_string(font, Vector2(-w * 0.5f, 24), "our promise.", HORIZONTAL_ALIGNMENT_CENTER, w, 36, ink);
            draw_string(font, Vector2(-w * 0.5f, 92), "- Mom", HORIZONTAL_ALIGNMENT_CENTER, w + 90, 26, ink);
            p.line(-92, 40, 96, 36, with_alpha(ink, 0.6f), 2.0f);
        }
    }
}
