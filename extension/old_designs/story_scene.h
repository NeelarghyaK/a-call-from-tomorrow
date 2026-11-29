#pragma once
#include "voice_wave.h"
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/font_variation.hpp>
#include <godot_cpp/classes/gradient_texture2d.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

// The animated picture behind the story card's text, drawn in code.
// Scenes, by name:
//   title    the station, changing between the three times, and the title
//   past     the station in the Past, lit and warm
//   arrive   the station in the Present, with Rin's ship arriving
//   flash    a white flash, then Rin alone in a dark room
//   wake     the same room, without the flash
//   signal   a large sound wave among the stars (a voice message)
//   escape   the station in the Past, with the escape ship leaving
//   rift     Rin in front of a way into the Past
//   home     Rin's ship leaving the dark station, where one window is lit
//   ship     the lost ship, as its 33 windows light up one by one
//   photo    the old photo, which turns over
//   end      a calm sky and the title
// Any other name is a plain starry sky.
class StoryScene : public Control {
    GDCLASS(StoryScene, Control)

private:
    String scene;
    float time = 0.0f;  // seconds since the start, for things that never stop
    float age = 0.0f;   // seconds in this scene

    int era = 1;            // title: which time the station is in
    float era_age = 99.0f;  // title: seconds since it changed

    VoiceSignal signal;
    Ref<FontVariation> title_font;
    Ref<GradientTexture2D> glow_texture;  // a soft round light, used for every glow

    // Everything is drawn on a 1152 x 648 canvas, scaled so that all of it fits
    // the window. In a wider window the background carries on for `extra` more
    // on each side; in a taller one, the text is below the picture.
    float extra = 0.0f;
    float view_scale = 1.0f;
    Vector2 view_origin;
    void _at(float x, float y, float scale_x, float scale_y, float angle = 0.0f);
    void _at(float x, float y, float scale = 1.0f) { _at(x, y, scale, scale); }

    void _draw_sky(const Color &top, const Color &bottom, const Color &haze);
    void _draw_planet(const Color &rim);
    void _draw_room();
    void _draw_title(float y);
    void _draw_lost_ship();
    void _draw_photo();
    void _draw_rift();

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _process(double delta) override;
    void _draw() override;

    void set_scene(const String &p_scene);
    String get_scene() const;
    void set_signal(const VoiceSignal &p_signal);

    // Title only: moves the station on to the next time.
    void next_era();
    int get_era() const;
};

} // namespace godot
