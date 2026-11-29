#include "art.h"
#include "pen.h"

using namespace godot;
using namespace godot::pen;

// The player: an explorer with swept silver hair and a cyan streak, goggles
// pushed up on the forehead, a long red scarf and a dark field coat. The
// scarf and the hair are what make the outline readable at a glance.
namespace {

const Color COAT(0.13f, 0.17f, 0.3f, 1.0f);
const Color COAT_DARK(0.09f, 0.12f, 0.22f, 1.0f);
const Color TRIM(0.25f, 0.9f, 0.95f, 1.0f);
const Color SCARF(0.9f, 0.22f, 0.26f, 1.0f);
const Color SCARF_DARK(0.66f, 0.13f, 0.2f, 1.0f);
const Color SILVER(0.9f, 0.92f, 0.98f, 1.0f);
const Color SILVER_DARK(0.66f, 0.7f, 0.82f, 1.0f);
const Color LENS(1.0f, 0.62f, 0.15f, 1.0f);
const Color IRIS(0.15f, 0.75f, 0.9f, 1.0f);
const Color BLUSH(0.95f, 0.5f, 0.5f, 0.55f);
const Color PACK(0.42f, 0.33f, 0.22f, 1.0f);

// One eye. Blinks by collapsing to a line.
void eye(const Pen &p, float x, float y, bool shut, float look) {
    if (shut) {
        p.line(x - 2.0f, y + 0.5f, x + 2.0f, y + 0.5f, OUTLINE, 1.3f);
        return;
    }
    p.oval(x, y, 2.3f, 2.9f, OUTLINE);
    p.oval(x, y + 0.2f, 1.8f, 2.4f, Color(1, 1, 1, 1));
    p.oval(x + look, y + 0.7f, 1.4f, 1.8f, IRIS);
    p.dot(x + look, y + 0.9f, 0.7f, OUTLINE);
    p.dot(x + look - 0.6f, y - 0.4f, 0.55f, Color(1, 1, 1, 1));
}

// The scarf tail: a ribbon from the neck that trails to one side and waves.
void scarf_tail(const Pen &p, float from_x, float from_y, float dir, float wave, float length) {
    const float a = wave * 2.5f;
    const float b = wave * -3.5f;
    p.poly(points({
        from_x, from_y - 2.0f,
        from_x + dir * length * 0.5f, from_y - 3.0f + a,
        from_x + dir * length, from_y - 1.0f + b,
        from_x + dir * (length - 2.0f), from_y + 3.5f + b,
        from_x + dir * length * 0.5f, from_y + 1.5f + a,
        from_x, from_y + 2.5f,
    }), SCARF_DARK);
}

} // namespace

void art::draw_person(CanvasItem *canvas, int facing, float phase, float time, bool working) {
    if (!canvas) return;
    const Pen p{ canvas };

    const bool walking = phase != 0.0f;
    const float swing = Math::sin(phase);
    // Walking bounces; standing still breathes, slowly.
    const float bob = walking ? -Math::abs(swing) * 1.6f : Math::sin(time * 2.2f) * 0.6f;
    const bool sideways = facing == 2 || facing == 3;
    const float side = facing == 2 ? -1.0f : 1.0f;
    const float wave = Math::sin(time * (walking ? 9.0f : 3.0f));
    // A blink every few seconds, a tenth of a second long.
    const bool blink = Math::fmod(time, 3.4f) > 3.28f;

    p.oval(0, 15, 11, 4, Color(0, 0, 0, 0.35f));

    // --- Scarf tail, when it hangs behind the body ---
    if (facing == 0) {
        scarf_tail(p, -6, -9 + bob, -1.0f, wave, walking ? 13.0f : 10.0f);
    } else if (sideways) {
        scarf_tail(p, -side * 4.0f, -10 + bob, -side, wave, walking ? 17.0f : 11.0f);
    }

    // --- Legs ---
    float left_x = -6.0f, right_x = 1.0f, left_len = 10.0f, right_len = 10.0f;
    if (sideways) {
        left_x = -2.5f + swing * 4.0f;
        right_x = -2.5f - swing * 4.0f;
    } else {
        left_len += swing * 2.5f;
        right_len -= swing * 2.5f;
    }
    p.box(left_x, 4 + bob, 5, left_len, COAT_DARK);
    p.rect(left_x, 4 + bob + left_len - 4, 5, 4, BOOT);
    p.rect(left_x, 4 + bob + left_len - 4, 5, 1, TRIM);
    p.box(right_x, 4 + bob, 5, right_len, COAT_DARK);
    p.rect(right_x, 4 + bob + right_len - 4, 5, 4, BOOT);
    p.rect(right_x, 4 + bob + right_len - 4, 5, 1, TRIM);

    // --- Backpack, seen from the side or from behind ---
    if (sideways) {
        p.box(-side * 9.5f - 2.5f, -8 + bob, 5, 11, PACK);
    }

    // --- Arms (front and back views) ---
    const float arm_l = walking && !sideways ? -swing * 2.0f : 0.0f;
    const float arm_r = walking && !sideways ? swing * 2.0f : 0.0f;
    if (!sideways) {
        p.box(-12, -9 + bob + arm_l, 3.5f, 11, COAT);
        p.dot(-10.2f, 3.5f + bob + arm_l, 2.2f, SKIN);
        if (working) {
            // Reaching forward to operate something.
            p.box(8.5f, -13 + bob, 3.5f, 9, COAT);
            p.dot(10.2f, -14 + bob, 2.2f, SKIN);
        } else {
            p.box(8.5f, -9 + bob + arm_r, 3.5f, 11, COAT);
            p.dot(10.2f, 3.5f + bob + arm_r, 2.2f, SKIN);
        }
    }

    // --- Coat: flares out toward the hem ---
    const float w = sideways ? 6.0f : 8.5f;
    p.poly(points({ -w, -10 + bob, w, -10 + bob, w + 2.0f, 6 + bob, -w - 2.0f, 6 + bob }), COAT);
    p.rect(-w - 1.5f, 4.5f + bob, (w + 1.5f) * 2.0f, 1.2f, TRIM);
    p.rect(-w, 0 + bob, w * 2.0f, 1.8f, BOOT);
    if (facing == 0) {
        p.rect(-0.6f, -9 + bob, 1.2f, 13, TRIM);
        p.rect(-1.5f, -0.4f + bob, 3, 2.6f, GOLD);
    } else if (facing == 1) {
        p.box(-5.5f, -9 + bob, 11, 10, PACK);
        p.rect(-5.5f, -5 + bob, 11, 1.2f, WOOD_DARK);
        p.line(4, -9 + bob, 4, -17 + bob, METAL_LIGHT, 1.2f);
        p.dot(4, -17.5f + bob, 1.2f, TRIM);
    }

    // --- Arm on top (side view) ---
    if (sideways) {
        if (working) {
            p.box(side * 2.0f - (side < 0 ? 9.0f : 0.0f), -7 + bob, 9, 3.5f, COAT);
            p.dot(side * 12.0f, -5.2f + bob, 2.2f, SKIN);
        } else {
            const float ax = swing * 3.0f;
            p.box(-1.75f + ax, -8 + bob, 3.5f, 11, COAT);
            p.dot(ax, 4.5f + bob, 2.2f, SKIN);
        }
    }

    // --- Scarf, wrapped round the neck ---
    p.box(-w + 0.5f, -12.5f + bob, (w - 0.5f) * 2.0f, 4, SCARF);
    if (facing == 1) {
        // From behind the tail hangs down the back.
        p.poly(points({ -3, -9 + bob, 2, -9 + bob, 3 + wave * 1.5f, 4 + bob, -2 + wave * 1.5f, 5 + bob }), SCARF_DARK);
    }

    // --- Head ---
    const float hy = -20.0f + bob;
    if (facing == 1) {
        // Back of the head: all hair, spiking outward at the bottom.
        p.poly(points({ -9, hy + 2, -12, hy + 8, -7, hy + 7, -5, hy + 11, -1.5f, hy + 7.5f,
                        2, hy + 11, 5, hy + 7, 9, hy + 9, 11, hy + 3, 10, hy - 5, 5, hy - 10,
                        -1, hy - 12, -7, hy - 9, -10, hy - 4 }), SILVER);
        p.poly(points({ -1, hy - 12, 2, hy - 15.5f, 1.5f, hy - 11.5f }), TRIM, false);
        p.rect(-10, hy - 3, 20, 2.2f, BOOT);  // goggle strap
        return;
    }

    if (sideways) {
        const float s = side;
        // Hair behind the face, swept back into spikes.
        p.poly(points({ s * 8, hy - 6, s * 3, hy - 11, -s * 4, hy - 11.5f, -s * 9, hy - 7,
                        -s * 13, hy - 6.5f, -s * 10, hy - 2, -s * 14, hy + 1, -s * 9.5f, hy + 3,
                        -s * 11, hy + 8, -s * 5, hy + 6, s * 1, hy + 8, s * 8, hy + 4 }), SILVER);
        p.oval(s * 2.5f, hy + 2, 7.0f, 7.0f, OUTLINE);
        p.oval(s * 2.5f, hy + 2, 6.0f, 6.0f, SKIN);
        // Fringe falling over the forehead, with the cyan streak at the front.
        p.poly(points({ -s * 5, hy - 9.5f, s * 6, hy - 8, s * 9.5f, hy - 3, s * 7, hy - 1,
                        s * 5.5f, hy - 4, s * 2.5f, hy - 0.5f, s * 0.5f, hy - 4, -s * 3, hy - 1,
                        -s * 5, hy - 4 }), SILVER);
        p.poly(points({ s * 6, hy - 8, s * 9.5f, hy - 3, s * 7, hy - 1, s * 5.5f, hy - 4.5f }), TRIM, false);
        p.poly(points({ s * 0, hy - 11, s * 3.5f, hy - 15.5f, s * 3, hy - 10.5f }), SILVER);
        // Goggles on the forehead.
        p.rect(-6, hy - 8.5f, 12, 2.0f, BOOT);
        p.ball(s * 5.0f, hy - 7.5f, 2.4f, LENS);
        p.dot(s * 4.4f, hy - 8.1f, 0.8f, Color(1, 1, 1, 0.9f));
        eye(p, s * 5.2f, hy + 2.2f, blink, s * 0.5f);
        p.dot(s * 3.0f, hy + 5.2f, 1.5f, BLUSH);
        p.line(s * 6.0f, hy + 6.0f, s * 7.6f, hy + 5.6f, OUTLINE, 1.0f);
        return;
    }

    // Facing the camera.
    // Hair behind the head, spiking out at both sides.
    p.poly(points({ -9, hy - 6, -13.5f, hy - 4, -10.5f, hy, -14, hy + 4, -10, hy + 5,
                    -11, hy + 9, -6, hy + 7, 6, hy + 7, 11, hy + 9, 10, hy + 5, 14, hy + 4,
                    10.5f, hy, 13.5f, hy - 4, 9, hy - 6, 5, hy - 11, -5, hy - 11 }), SILVER);
    p.oval(0, hy + 2.5f, 8.2f, 7.4f, OUTLINE);
    p.oval(0, hy + 2.5f, 7.2f, 6.4f, SKIN);
    // Jagged fringe, one spike of it cyan.
    p.poly(points({ -8.5f, hy - 5, -8.2f, hy - 0.5f, -6, hy - 3.5f, -4, hy - 0.5f, -1.5f, hy - 3.5f,
                    1, hy - 1, 3.5f, hy - 3.5f, 6, hy - 1, 8.2f, hy - 3, 8.5f, hy - 5,
                    5, hy - 10, 0, hy - 11.5f, -5, hy - 10 }), SILVER);
    p.poly(points({ 1, hy - 1, 3.5f, hy - 3.5f, 6, hy - 1, 5.2f, hy - 6.5f, 2.2f, hy - 7 }), TRIM, false);
    p.line(-6.5f, hy - 6.5f, -4.5f, hy - 2.5f, SILVER_DARK, 1.0f);
    // The one lock that will not lie flat.
    p.poly(points({ -1.5f, hy - 11, 1.5f, hy - 16, 2, hy - 11 }), SILVER);
    // Goggles pushed up on the forehead.
    p.rect(-8.5f, hy - 8, 17, 2.0f, BOOT);
    p.ball(-3.6f, hy - 7.2f, 2.5f, LENS);
    p.ball(3.6f, hy - 7.2f, 2.5f, LENS);
    p.dot(-4.3f, hy - 7.9f, 0.8f, Color(1, 1, 1, 0.9f));
    p.dot(2.9f, hy - 7.9f, 0.8f, Color(1, 1, 1, 0.9f));
    // Face.
    eye(p, -3.3f, hy + 3.0f, blink, 0.0f);
    eye(p, 3.3f, hy + 3.0f, blink, 0.0f);
    p.dot(-5.6f, hy + 6.0f, 1.5f, BLUSH);
    p.dot(5.6f, hy + 6.0f, 1.5f, BLUSH);
    p.line(-1.2f, hy + 7.0f, 1.2f, hy + 7.0f, OUTLINE, 1.0f);
}

// Rin's mother: the same silver hair, worn long with a red ribbon, and a
// captain's long white coat with gold trim. She only ever faces the camera.
void art::draw_mother(CanvasItem *canvas, float time) {
    if (!canvas) return;
    const Pen p{ canvas };

    const Color coat(0.86f, 0.89f, 0.94f, 1.0f);
    const Color coat_dark(0.66f, 0.71f, 0.8f, 1.0f);
    const Color shirt(0.16f, 0.36f, 0.42f, 1.0f);
    const float bob = Math::sin(time * 2.0f) * 0.6f;
    const float sway = Math::sin(time * 1.6f);
    const bool blink = Math::fmod(time, 3.8f) > 3.68f;
    const float hy = -21.0f + bob;

    p.oval(0, 15, 11, 4, Color(0, 0, 0, 0.35f));

    // Long hair, falling behind the shoulders.
    p.poly(points({ -9, hy - 6, -11, hy + 2, -11.5f, hy + 12, -9 + sway, hy + 22, -4, hy + 18,
                    4, hy + 18, 9 + sway, hy + 22, 11.5f, hy + 12, 11, hy + 2, 9, hy - 6,
                    5, hy - 10.5f, -5, hy - 10.5f }), SILVER_DARK);

    // Legs and boots.
    p.box(-5.5f, 4 + bob, 4.5f, 10, COAT_DARK);
    p.rect(-5.5f, 10 + bob, 4.5f, 4, BOOT);
    p.box(1, 4 + bob, 4.5f, 10, COAT_DARK);
    p.rect(1, 10 + bob, 4.5f, 4, BOOT);

    // Arms.
    p.box(-11.5f, -9 + bob, 3.5f, 11, coat_dark);
    p.dot(-9.8f, 3.5f + bob, 2.1f, SKIN);
    p.rect(-11.5f, -0.5f + bob, 3.5f, 1.2f, GOLD);
    p.box(8, -9 + bob, 3.5f, 11, coat_dark);
    p.dot(9.8f, 3.5f + bob, 2.1f, SKIN);
    p.rect(8, -0.5f + bob, 3.5f, 1.2f, GOLD);

    // Long coat, open over a dark shirt.
    p.poly(points({ -8, -10 + bob, 8, -10 + bob, 10.5f, 9 + bob, -10.5f, 9 + bob }), coat);
    p.poly(points({ -2.5f, -10 + bob, 2.5f, -10 + bob, 1.5f, 8.5f + bob, -1.5f, 8.5f + bob }), shirt, false);
    p.rect(-10, 7.6f + bob, 20, 1.2f, GOLD);
    p.rect(-8, -9.5f + bob, 4, 1.8f, GOLD);
    p.rect(4, -9.5f + bob, 4, 1.8f, GOLD);
    p.dot(5, -4 + bob, 1.4f, GOLD);

    // Head.
    p.oval(0, hy + 2.5f, 8.0f, 7.6f, OUTLINE);
    p.oval(0, hy + 2.5f, 7.0f, 6.6f, SKIN);
    // A soft fringe, parted to one side, with a lock down each side of the face.
    p.poly(points({ -8.8f, hy + 5, -8.8f, hy - 5, -5, hy - 10, 0, hy - 11, 5, hy - 10, 8.8f, hy - 5,
                    8.8f, hy + 5, 7, hy + 1, 6, hy - 2, 0, hy - 4.5f, -3, hy - 6, -5, hy - 2,
                    -7, hy + 1 }), SILVER);
    // The ribbon, as red as Rin's scarf.
    p.poly(points({ 5, hy - 9, 10.5f, hy - 13, 10, hy - 7 }), SCARF);
    p.poly(points({ 5, hy - 9, 11.5f, hy - 6.5f, 8, hy - 3.5f }), SCARF_DARK);
    p.dot(5.5f, hy - 8.8f, 1.6f, SCARF);
    // Face, with a small smile.
    eye(p, -3.2f, hy + 2.8f, blink, 0.0f);
    eye(p, 3.2f, hy + 2.8f, blink, 0.0f);
    p.dot(-5.4f, hy + 5.8f, 1.4f, BLUSH);
    p.dot(5.4f, hy + 5.8f, 1.4f, BLUSH);
    p.line(-1.8f, hy + 6.2f, 0, hy + 7.0f, OUTLINE, 1.0f);
    p.line(0, hy + 7.0f, 1.8f, hy + 6.2f, OUTLINE, 1.0f);
}

// Rin at six. He has the same silver hair and blue eyes, but none of the
// explorer's gear: just dungarees, a red shirt, a toy rocket and a big grin.
void art::draw_young_rin(CanvasItem *canvas) {
    if (!canvas) return;
    const Pen p{ canvas };

    const Color denim(0.27f, 0.47f, 0.72f, 1.0f);
    const Color denim_dark(0.19f, 0.35f, 0.57f, 1.0f);
    const float hy = -8.0f;

    p.oval(0, 15, 8, 3, Color(0, 0, 0, 0.35f));

    // Legs and shoes.
    p.box(-4.3f, 7, 3.6f, 6, denim_dark);
    p.box(0.7f, 7, 3.6f, 6, denim_dark);
    p.box(-5.0f, 12, 4.4f, 2.2f, SCARF);
    p.box(0.6f, 12, 4.4f, 2.2f, SCARF);

    // One arm reaches across to his mother's hand.
    p.line(-4.5f, 2.8f, -12.0f, 4.0f, Pen::edge(SKIN), 4.4f);
    p.line(-4.5f, 2.8f, -12.0f, 4.0f, SKIN, 2.6f);
    p.dot(-12.0f, 4.0f, 2.0f, SKIN);
    p.line(-4.0f, 2.6f, -7.2f, 3.2f, SCARF, 4.0f);

    // The other holds up a toy rocket.
    p.line(4.5f, 3.0f, 11.0f, 0.0f, Pen::edge(SKIN), 4.4f);
    p.line(4.5f, 3.0f, 11.0f, 0.0f, SKIN, 2.6f);
    p.line(4.0f, 3.2f, 7.0f, 1.9f, SCARF, 4.0f);
    p.poly(points({ 9.4f, -3, 7.2f, 0.4f, 9.6f, -0.4f }), SCARF);
    p.poly(points({ 13.6f, -3, 15.8f, 0.4f, 13.4f, -0.4f }), SCARF);
    p.box(9.6f, -8, 3.8f, 8, SILVER);
    p.poly(points({ 9.2f, -8, 11.5f, -12.5f, 13.8f, -8 }), SCARF);
    p.dot(11.5f, -5.4f, 1.1f, IRIS);
    p.dot(11.2f, 0.4f, 1.8f, SKIN);

    // A red shirt under dungarees.
    p.box(-5, 0, 10, 8, SCARF);
    p.rect(-3.4f, 2.6f, 6.8f, 5.6f, denim);
    p.rect(-5, 5.2f, 10, 3.2f, denim);
    p.line(-3.0f, -0.5f, -2.6f, 3.2f, denim, 1.4f);
    p.line(3.0f, -0.5f, 2.6f, 3.2f, denim, 1.4f);
    p.dot(-2.6f, 3.4f, 0.75f, GOLD);
    p.dot(2.6f, 3.4f, 0.75f, GOLD);
    p.rect(-1.5f, 4.3f, 3.0f, 2.0f, denim_dark);

    // A round head, big for his body, with short, soft hair.
    p.poly(points({ -8.6f, hy + 4.5f, -9.8f, hy + 1, -9.2f, hy - 4, -6, hy - 8, -1, hy - 9.6f,
                    4.5f, hy - 8.8f, 8.4f, hy - 5.5f, 9.8f, hy, 8.6f, hy + 4.5f }), SILVER_DARK);
    p.dot(-8.1f, hy + 3.4f, 1.7f, SKIN);
    p.dot(8.1f, hy + 3.4f, 1.7f, SKIN);
    p.oval(0, hy + 2.2f, 8.5f, 7.5f, OUTLINE);
    p.oval(0, hy + 2.2f, 7.7f, 6.7f, SKIN);
    p.poly(points({ -8.9f, hy + 1.6f, -9, hy - 3.6f, -6, hy - 7.6f, -1, hy - 9.2f, 4.5f, hy - 8.4f,
                    8.2f, hy - 5.2f, 8.9f, hy + 1.6f, 6.8f, hy - 2.2f, 3.6f, hy - 1.0f,
                    1.4f, hy - 2.8f, -2.2f, hy - 0.8f, -4.6f, hy - 2.8f, -6.8f, hy - 1.4f }), SILVER);
    // The lock that will not lie flat, even then.
    p.poly(points({ -2, hy - 8.8f, -0.5f, hy - 13, 2, hy - 8.8f }), SILVER);

    // Face: wide eyes, round cheeks and a grin with a tooth missing.
    eye(p, -3.4f, hy + 2.4f, false, 0.0f);
    eye(p, 3.4f, hy + 2.4f, false, 0.0f);
    p.dot(-5.4f, hy + 5.6f, 1.5f, BLUSH);
    p.dot(5.4f, hy + 5.6f, 1.5f, BLUSH);
    p.poly(points({ -2.2f, hy + 5.4f, 2.2f, hy + 5.4f, 1.2f, hy + 7.6f, -1.2f, hy + 7.6f }),
        Color(0.5f, 0.12f, 0.16f, 1.0f), false);
    p.rect(-1.7f, hy + 5.4f, 1.5f, 0.9f, Color(1, 1, 1, 1));
    p.rect(0.7f, hy + 5.4f, 1.0f, 0.9f, Color(1, 1, 1, 1));
}
