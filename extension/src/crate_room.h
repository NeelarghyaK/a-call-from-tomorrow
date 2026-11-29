#pragma once
#include "interactable.h"
#include "timeline.h"
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/static_body2d.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/vector2i.hpp>

namespace godot {

class CrateRoom;

// A crate that can be pushed one floor square at a time. It has a place in
// each of the three times. The rule of the room:
//   pushing it in one time also moves it in every LATER time, never earlier.
// So a push in the Past carries forward to the Present and the Future, and a
// push in the Present changes nothing in the Past.
// The CrateRoom it belongs to (its parent) owns the rules; this node is the
// thing the player walks up to.
class Crate : public Interactable {
    GDCLASS(Crate, Interactable)

    friend class CrateRoom;

private:
    String symbol;        // its letter in the room's layout
    String display_name;  // e.g. "Steel Crate"
    String look = "steel";
    bool movable_in[TIMELINE_COUNT] = { true, true, true };
    String stuck_message[TIMELINE_COUNT];

    Vector2i cell[TIMELINE_COUNT];
    Timeline timeline = TIMELINE_PRESENT;
    bool sunk = false;  // sitting in a gap in the floor, as a bridge
    Label *name_label = nullptr;

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _draw() override;
    void interact() override;
    String get_prompt_text() const override;

    void set_symbol(const String &p_symbol);
    String get_symbol() const;
    void set_display_name(const String &p_name);
    String get_display_name() const;
    void set_look(const String &p_look);
    String get_look() const;
    void set_movable_in(int p_timeline, bool p_movable);
    bool get_movable_in(int p_timeline) const;
    void set_stuck_message(int p_timeline, const String &p_message);
    String get_stuck_message(int p_timeline) const;
};

// A room laid out on a grid of floor squares, with crates to push, floor
// plates to hold down, and things in the way that differ from time to time.
//
// `layout` is one string per row, one character per square:
//   .  floor                     #  wall, in every time
//   r  rubble (Present, Future)  c  cargo (Past only)   g  gate (Past only)
//   A  floor plate that has fallen in by the Future (a gap)
//   2  floor plate
//   any other letter: the starting square of the Crate with that `symbol`
//
// When every plate has a crate on it in the Present, `goal_flag` is set.
// Crate positions are kept in GameState, so they survive leaving the room.
class CrateRoom : public Node2D {
    GDCLASS(CrateRoom, Node2D)

private:
    PackedStringArray layout;
    float cell_size = 64.0f;
    StringName goal_flag;
    String state_key = "crates";
    // Where the [R] key puts the player back. Empty: the player stays put.
    NodePath reset_spawn;

    int columns = 0;
    int rows = 0;
    Timeline timeline = TIMELINE_PRESENT;
    float time = 0.0f;
    Vector<Crate *> crates;
    StaticBody2D *blocks = nullptr;
    Label *hint = nullptr;  // the HUD key line, which gains "[R] reset room" here
    String hint_before;

    bool _inside(const Vector2i &c) const;
    char32_t _symbol(const Vector2i &c) const;
    bool _is_plate(const Vector2i &c) const;
    bool _is_gap(const Vector2i &c, int t) const;       // fallen floor, at time t
    bool _is_obstacle(const Vector2i &c, int t) const;  // fixed thing in the way
    Crate *_crate_at(const Vector2i &c, int t) const;
    bool _is_walkable(const Vector2i &c, int t) const;
    Vector2 _cell_centre(const Vector2i &c) const;
    Vector2i _cell_of(const Vector2 &local) const;

    void _load_positions();
    void _save_positions();
    void _refresh(bool animate);
    void _check_goal();

protected:
    static void _bind_methods();

public:
    void _ready() override;
    void _exit_tree() override;
    void _process(double delta) override;
    void _draw() override;

    // Called by a Crate when the player uses it.
    void push(Crate *crate);
    // Puts every crate back where it started, in every time.
    void reset();
    // The [R] key: reset() from anywhere in the room, and put the player back
    // at the entrance, since a crate can wall them off from the lever.
    void restart();

    void _on_timeline_changed(int p_timeline);
    // Asked by the TimelineController before each shift. Returns a message
    // if the player is standing where something solid is in that time.
    String _shift_guard(int p_target);

    void set_layout(const PackedStringArray &p_layout);
    PackedStringArray get_layout() const;
    void set_cell_size(float p_size);
    float get_cell_size() const;
    void set_goal_flag(const StringName &p_flag);
    StringName get_goal_flag() const;
    void set_state_key(const String &p_key);
    String get_state_key() const;
    void set_reset_spawn(const NodePath &p_path);
    NodePath get_reset_spawn() const;
};

// A lever that resets the CrateRoom it is a child of. Pushing crates can
// leave one stuck in a corner; this is the way out.
class CrateReset : public Interactable {
    GDCLASS(CrateReset, Interactable)

protected:
    static void _bind_methods();
    void _finish_work() override;

public:
    void _ready() override;
    void interact() override;
    String get_prompt_text() const override;
};

} // namespace godot
