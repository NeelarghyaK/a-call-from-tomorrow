#include "story_scene.h"
#include "art.h"
#include "pen.h"
#include "space_art.h"
#include "timeline.h"
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/gradient.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

using namespace godot;
using namespace godot::pen;
using namespace godot::space_art;

namespace {

const float W = 1152.0f;
const float H = 648.0f;

const float ERA_SECONDS = 5.0f;    // title: how long each time stays
const float ERA_CHANGE = 0.7f;     // title: how long the change takes
const float FADE_SECONDS = 0.8f;   // every scene fades in
const float FLASH_SECONDS = 1.8f;

const char *const TITLE = "A CALL FROM TOMORROW";
const int TITLE_SIZE = 60;

float ease(float x) {
    x = Math::clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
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
    set_glow(glow_texture.ptr());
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
        draw_station(p, flicker ? before : era, time);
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
        draw_station(p, TIMELINE_PAST, time);
        if (scene == "escape") {
            const float go = age * 0.12f + age * age * 0.012f;
            _at(W * 0.5f + 40.0f + go * 330.0f, 250.0f - go * 90.0f, 1.25f, 1.25f, -0.26f);
            draw_rocket(p, time, Color(0.86f, 0.87f, 0.9f, 1), Color(0.86f, 0.52f, 0.24f, 1), AMBER.lightened(0.5f), AMBER.darkened(0.2f), 4);
        }
    } else if (scene == "arrive" || scene == "home") {
        const bool home = scene == "home";
        _draw_sky(cold_top, cold_bottom, COLD);
        _draw_planet(COLD);
        _at(home ? W * 0.36f : W * 0.6f, 238 + Math::sin(time * 0.6f) * 4.0f, 0.84f);
        draw_station(p, TIMELINE_PRESENT, time, home);
        const float go = home ? ease(age / 9.0f) : ease(age / 7.0f);
        if (home) {
            _at(W * 0.55f + go * 330.0f, 262.0f - go * 120.0f, 1.1f, 1.1f, -0.3f);
        } else {
            _at(70.0f + go * 300.0f, 330.0f - go * 95.0f, 1.1f, 1.1f, -0.24f);
        }
        draw_rocket(p, time, Color(0.86f, 0.27f, 0.29f, 1), Color(0.78f, 0.8f, 0.86f, 1), Color(0.7f, 0.95f, 1.0f, 1), COLD.darkened(0.2f), 2);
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
        _at(W * 0.5f, 205 + Math::sin(time * 0.5f) * 4.0f, 1.0f, 1.0f, -0.03f);
        draw_lost_ship(p, time, age);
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
    set_glow(nullptr);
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
