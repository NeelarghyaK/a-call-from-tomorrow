#include "work_bar.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/rect2.hpp>

using namespace godot;

int WorkBar::active_count = 0;

static const float BAR_WIDTH = 84.0f;
static const float BAR_HEIGHT = 8.0f;
static const Color BAR_BACK(0.04f, 0.06f, 0.09f, 0.95f);
static const Color BAR_FILL(0.2f, 0.95f, 0.95f, 1.0f);

void WorkBar::_bind_methods() {}

bool WorkBar::busy() {
    return active_count > 0;
}

void WorkBar::start(Node2D *owner, const String &caption, double seconds,
        const Callable &on_done, Art *picture) {
    if (!owner) return;

    WorkBar *bar = memnew(WorkBar);
    bar->duration = seconds > 0.05 ? seconds : 0.05;
    bar->on_done = on_done;
    bar->picture = picture;
    bar->set_position(Vector2(0.0f, -52.0f));
    bar->set_z_index(20);
    bar->add_to_group("working");

    Label *label = memnew(Label);
    label->set_text(caption);
    label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    label->set_position(Vector2(-120.0f, -24.0f));
    label->set_size(Vector2(240.0f, 20.0f));
    label->add_theme_font_size_override("font_size", 13);
    label->add_theme_color_override("font_outline_color", BAR_BACK);
    label->add_theme_constant_override("outline_size", 6);
    bar->add_child(label);

    owner->add_child(bar);
}

void WorkBar::_enter_tree() {
    active_count++;
}

void WorkBar::_exit_tree() {
    // Also runs if the room is torn down mid-bar, so the count cannot stick.
    active_count--;
    if (picture) {
        picture->set_level(0.0f);
    }
}

void WorkBar::_process(double delta) {
    elapsed += delta;
    const float done = (float)(elapsed / duration);
    if (picture) {
        picture->set_level(done < 1.0f ? done : 1.0f);
    }
    queue_redraw();

    if (elapsed < duration) return;

    // Leave the tree first: the outcome usually opens a log, and by then this
    // bar must no longer count as "busy".
    set_process(false);
    Callable done_call = on_done;
    if (picture) {
        picture->set_level(0.0f);
        picture = nullptr;
    }
    get_parent()->remove_child(this);
    queue_free();
    if (done_call.is_valid()) {
        done_call.call();
    }
}

void WorkBar::_draw() {
    const float done = (float)(elapsed / duration);
    const float x = -BAR_WIDTH * 0.5f;
    draw_rect(Rect2(x - 2.0f, -2.0f, BAR_WIDTH + 4.0f, BAR_HEIGHT + 4.0f), BAR_BACK);
    draw_rect(Rect2(x, 0.0f, BAR_WIDTH * (done < 1.0f ? done : 1.0f), BAR_HEIGHT), BAR_FILL);
    draw_rect(Rect2(x - 2.0f, -2.0f, BAR_WIDTH + 4.0f, BAR_HEIGHT + 4.0f), BAR_FILL, false, 1.0f);
}
