#include "portrait.h"
#include "art.h"
#include "pen.h"
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>

using namespace godot;
using namespace godot::pen;

static const float NAME_HEIGHT = 26.0f;
static const int NAME_SIZE = 13;
// How much bigger the person is drawn than in the rooms' own units.
static const float ZOOM = 3.2f;

void Portrait::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_face", "face"), &Portrait::set_face);
    ClassDB::bind_method(D_METHOD("get_face"), &Portrait::get_face);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "face"), "set_face", "get_face");
}

void Portrait::_ready() {
    // The person is drawn whole; everything outside the frame is cut off.
    set_clip_contents(true);
}

String Portrait::name_of(const String &face) {
    if (face == "rin") return "RIN";
    if (face == "mom") return "HALE";
    if (face == "hale") return "CAPTAIN HALE";
    if (face == "unknown") return "UNKNOWN";
    return String();
}

Color Portrait::color_of(const String &face) {
    if (face == "rin") return Color(0.95f, 0.42f, 0.4f, 1.0f);      // his scarf
    if (face == "unknown") return Color(0.7f, 0.6f, 1.0f, 1.0f);    // the radio
    return Color(1.0f, 0.79f, 0.36f, 1.0f);                         // her gold trim
}

void Portrait::set_face(const String &p_face) {
    face = p_face;
    set_visible(!name_of(face).is_empty());
    queue_redraw();
}

String Portrait::get_face() const { return face; }

void Portrait::_process(double delta) {
    if (!is_visible_in_tree()) return;
    time += (float)delta;
    queue_redraw();  // they breathe and blink
}

void Portrait::_draw() {
    const Pen p{ this };
    const Vector2 size = get_size();
    const float photo_height = size.y - NAME_HEIGHT;
    const Color accent = color_of(face);
    const float cx = size.x * 0.5f;

    // Behind them: their colour, dark, with a soft light.
    const bool unknown = face == "unknown";
    p.shade(0, 0, size.x, size.y, 0, accent.darkened(unknown ? 0.8f : 0.62f), accent.darkened(0.88f));
    for (int i = 0; i < 6; i++) {
        p.dot(cx, photo_height * 0.5f, size.x * (0.55f - i * 0.07f), with_alpha(accent, 0.05f));
    }

    if (unknown) {
        const int step = (int)(time * 10.0f);
        // The outline slips sideways for a moment, like the signal.
        const float slip = step % 17 == 0 ? 5.0f : 0.0f;
        const Color shape(0.05f, 0.04f, 0.1f, 1.0f);
        const Color rim = with_alpha(accent, 0.55f);
        p.oval(cx + slip, photo_height + 6.0f, size.x * 0.40f, photo_height * 0.40f, rim);
        p.oval(cx + slip, photo_height * 0.42f, size.x * 0.215f, photo_height * 0.265f, rim);
        p.oval(cx + slip, photo_height + 8.0f, size.x * 0.385f, photo_height * 0.39f, shape);
        p.oval(cx + slip, photo_height * 0.42f, size.x * 0.20f, photo_height * 0.25f, shape);

        Ref<Font> font = get_theme_default_font();
        if (font.is_valid()) {
            const int mark = (int)(photo_height * 0.32f);
            draw_string(font, Vector2(slip, photo_height * 0.42f + mark * 0.36f), "?",
                HORIZONTAL_ALIGNMENT_CENTER, size.x, mark, accent);
        }
        for (float y = 0.0f; y < photo_height; y += 4.0f) {
            p.rect(0, y, size.x, 1, Color(0, 0, 0, 0.28f));
        }
        // A band of interference rolls down the picture.
        const float band = Math::fmod(time * 38.0f, photo_height + 30.0f) - 15.0f;
        p.rect(0, band, size.x, 7, with_alpha(accent, 0.16f));
    } else {
        // Placed so the face is in the middle of the photo.
        draw_set_transform(Vector2(cx, photo_height * 0.60f + 18.0f * ZOOM), 0.0f, Vector2(ZOOM, ZOOM));
        if (face == "rin") {
            art::draw_person(this, 0, 0.0f, time, false);
        } else {
            art::draw_mother(this, time);
        }
        draw_set_transform(Vector2(), 0.0f, Vector2(1.0f, 1.0f));
    }

    // Name plate, then the frame.
    p.rect(0, photo_height, size.x, NAME_HEIGHT, Color(0.03f, 0.04f, 0.07f, 1.0f));
    p.rect(0, photo_height, size.x, 2, accent);
    Ref<Font> font = get_theme_default_font();
    if (font.is_valid()) {
        draw_string(font, Vector2(0, photo_height + 18.5f), name_of(face),
            HORIZONTAL_ALIGNMENT_CENTER, size.x, NAME_SIZE, accent.lightened(0.25f));
    }
    draw_rect(Rect2(1, 1, size.x - 2, size.y - 2), accent, false, 2.0f);
}
