#pragma once
#include <godot_cpp/classes/character_body2d.hpp>
#include <godot_cpp/classes/area2d.hpp>
#include <godot_cpp/classes/camera2d.hpp>
#include <godot_cpp/classes/label.hpp>
#include "interactable.h"

namespace godot {

class Player : public CharacterBody2D {
    GDCLASS(Player, CharacterBody2D)

private:
    float speed = 200.0f;
    Interactable *current_interactable = nullptr;
    Label *interaction_label = nullptr;
    Camera2D *camera = nullptr;

    // Shows the prompt for the current interactable, or hides it when there
    // is none or a log is covering the screen.
    void _refresh_prompt();

protected:
    static void _bind_methods();

public:
    Player();
    ~Player();

    void _ready() override;
    void _process(double delta) override;
    void _physics_process(double delta) override;

    void set_speed(float p_speed);
    float get_speed() const;

    // Drops the current interactable without waiting for area_exited, which
    // may arrive after the interactable's room has already been freed.
    void clear_interaction();

    void _on_area_entered(Area2D *area);
    void _on_area_exited(Area2D *area);
    void _on_timeline_changed(int timeline);
    void _on_log_visibility_changed();
};

} // namespace godot
