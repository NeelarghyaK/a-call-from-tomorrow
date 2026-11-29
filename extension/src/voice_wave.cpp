#include "voice_wave.h"
#include "pen.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

using namespace godot;
using namespace godot::pen;

namespace {

const int PIECES = 48;           // the wave is drawn in this many pieces
const int POINTS_PER_PIECE = 6;
const float GLITCH_RATE = 9.0f;  // how many times a second the glitches move

const Color FILLED(1.0f, 0.79f, 0.3f, 1.0f);
const Color SPLIT_RED(1.0f, 0.25f, 0.4f, 1.0f);
const Color SPLIT_BLUE(0.25f, 0.85f, 1.0f, 1.0f);

// A repeatable random number from 0 to 1.
float noise(int a, int b) {
    const float v = Math::sin((float)a * 12.9898f + (float)b * 78.233f) * 43758.5453f;
    return v - Math::floor(v);
}

// The height of the voice at `x` (0 to 1), from -1 to 1.
float voice(float x, float time) {
    // Words: the loudness rises and falls along the message.
    const float words = 0.3f + 0.7f * Math::abs(Math::sin(x * 23.0f) * Math::sin(x * 9.0f + 0.8f));
    const float ends = Math::min(1.0f, Math::min(x, 1.0f - x) * 12.0f);
    const float tone = Math::sin(x * 150.0f - time * 9.0f) * 0.55f
            + Math::sin(x * 87.0f + time * 6.0f) * 0.3f
            + Math::sin(x * 260.0f - time * 14.0f) * 0.15f;
    return tone * words * ends;
}

// One stretch of wave: wide and faint first, then narrow and bright, so it glows.
void glow_line(CanvasItem *c, const PackedVector2Array &pts, const Color &col) {
    if (pts.size() < 2) return;
    c->draw_polyline(pts, with_alpha(col, 0.07f * col.a), 16.0f, true);
    c->draw_polyline(pts, with_alpha(col, 0.14f * col.a), 9.0f, true);
    c->draw_polyline(pts, with_alpha(col, 0.35f * col.a), 4.5f, true);
    c->draw_polyline(pts, with_alpha(col.lightened(0.55f), col.a), 1.8f, true);
}

} // namespace

void art::draw_wave(CanvasItem *canvas, const Rect2 &area, float time, const VoiceSignal &signal) {
    if (!canvas || area.size.x < 10.0f || area.size.y < 4.0f) return;

    const float left = area.position.x;
    const float width = area.size.x;
    const float mid = area.position.y + area.size.y * 0.5f;
    const float tall = area.size.y * 0.58f;
    const float piece_width = width / PIECES;
    const int step = (int)(time * GLITCH_RATE);
    // Glitches come in bursts, with calmer moments between them.
    const float burst = signal.glitch * (0.35f + 0.65f * noise(step / 4, 3));

    canvas->draw_line(Vector2(left, mid), Vector2(left + width, mid), with_alpha(signal.color, 0.16f), 1.0f);

    PackedVector2Array run;
    Color run_color = signal.color;
    for (int i = 0; i < PIECES; i++) {
        const float middle = (i + 0.5f) / PIECES;
        int gap = -1;
        for (int64_t g = 0; g < signal.gaps.size(); g++) {
            if (middle >= signal.gaps[g].x && middle <= signal.gaps[g].y) gap = (int)g;
        }
        const bool missing = gap >= signal.gaps_filled;
        const bool torn = !missing && noise(i / 2, step) < burst * 0.4f;
        const Color col = gap >= 0 && !missing ? FILLED : signal.color;

        // Draw what has built up before anything that interrupts it.
        if (missing || torn || col != run_color) {
            glow_line(canvas, run, run_color);
            const bool joins = !missing && !torn && run.size() > 0;
            const Vector2 last = joins ? run[run.size() - 1] : Vector2();
            run.clear();
            if (joins) run.push_back(last);
            run_color = col;
        }

        const float x0 = left + i * piece_width;
        if (missing) {
            // Static: a flat line, with specks and short bars that jump about.
            canvas->draw_line(Vector2(x0, mid), Vector2(x0 + piece_width * 0.7f, mid),
                with_alpha(signal.color, 0.3f), 1.5f);
            for (int k = 0; k < 3; k++) {
                const float r = noise(i * 7 + k, step * 2 + k);
                if (r < 0.45f) continue;
                const float x = x0 + piece_width * noise(i + k * 31, step);
                const float h = 2.0f + tall * 0.55f * noise(i + k * 17, step + 5);
                const Color speck = k == 0 ? SPLIT_RED : (k == 1 ? SPLIT_BLUE : signal.color);
                canvas->draw_rect(Rect2(x, mid - h * 0.5f, 2.0f, h), with_alpha(speck, 0.25f + 0.45f * r));
            }
            continue;
        }

        PackedVector2Array piece;
        for (int k = 0; k <= POINTS_PER_PIECE; k++) {
            const float u = (i + (float)k / POINTS_PER_PIECE) / PIECES;
            piece.push_back(Vector2(left + u * width, mid + voice(u, time) * tall));
        }

        if (torn) {
            // Torn out of line, with its colours pulled apart.
            const float dy = (noise(i / 2 + 50, step) - 0.5f) * tall * 1.3f;
            PackedVector2Array red, blue, white;
            for (int64_t k = 0; k < piece.size(); k++) {
                const Vector2 pt = piece[k] + Vector2(0.0f, dy);
                red.push_back(pt + Vector2(-4.0f, 0.0f));
                blue.push_back(pt + Vector2(4.0f, 0.0f));
                white.push_back(pt);
            }
            canvas->draw_polyline(red, with_alpha(SPLIT_RED, 0.8f), 2.0f, true);
            canvas->draw_polyline(blue, with_alpha(SPLIT_BLUE, 0.8f), 2.0f, true);
            canvas->draw_polyline(white, Color(1, 1, 1, 0.75f), 1.2f, true);
            canvas->draw_rect(Rect2(x0, mid + dy - 1.0f, piece_width, 2.0f), with_alpha(SPLIT_BLUE, 0.3f));
        } else {
            for (int64_t k = run.is_empty() ? 0 : 1; k < piece.size(); k++) {
                run.push_back(piece[k]);
            }
        }
    }
    glow_line(canvas, run, run_color);
}

void VoiceWave::_bind_methods() {}

void VoiceWave::_process(double delta) {
    if (!is_visible_in_tree()) return;
    time += (float)delta;
    queue_redraw();
}

void VoiceWave::_draw() {
    art::draw_wave(this, Rect2(Vector2(), get_size()), time, signal);
}

void VoiceWave::set_signal(const VoiceSignal &p_signal) {
    signal = p_signal;
    queue_redraw();
}
