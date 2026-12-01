#include "crate_room.h"
#include "game_state.h"
#include "log_display.h"
#include "pen.h"
#include "story_card.h"
#include "work_bar.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/classes/character_body2d.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/property_tweener.hpp>
#include <godot_cpp/classes/rectangle_shape2d.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/tween.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>

using namespace godot;
using namespace godot::pen;

static const char *const TIME_NAMES[TIMELINE_COUNT] = { "Past", "Present", "Future" };
static const Color VIOLET(0.72f, 0.5f, 1.0f, 1.0f);
static const Color RUST(0.55f, 0.3f, 0.18f, 1.0f);

// ======================= Crate =======================

void Crate::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_symbol", "symbol"), &Crate::set_symbol);
    ClassDB::bind_method(D_METHOD("get_symbol"), &Crate::get_symbol);
    ClassDB::bind_method(D_METHOD("set_display_name", "name"), &Crate::set_display_name);
    ClassDB::bind_method(D_METHOD("get_display_name"), &Crate::get_display_name);
    ClassDB::bind_method(D_METHOD("set_look", "look"), &Crate::set_look);
    ClassDB::bind_method(D_METHOD("get_look"), &Crate::get_look);
    ClassDB::bind_method(D_METHOD("set_movable_in", "timeline", "movable"), &Crate::set_movable_in);
    ClassDB::bind_method(D_METHOD("get_movable_in", "timeline"), &Crate::get_movable_in);
    ClassDB::bind_method(D_METHOD("set_stuck_message", "timeline", "message"), &Crate::set_stuck_message);
    ClassDB::bind_method(D_METHOD("get_stuck_message", "timeline"), &Crate::get_stuck_message);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "symbol"), "set_symbol", "get_symbol");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "display_name"), "set_display_name", "get_display_name");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "look", PROPERTY_HINT_ENUM, "steel,wood"), "set_look", "get_look");

    ADD_GROUP("Past", "past_");
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "past_movable"), "set_movable_in", "get_movable_in", TIMELINE_PAST);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "past_stuck_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_stuck_message", "get_stuck_message", TIMELINE_PAST);
    ADD_GROUP("Present", "present_");
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "present_movable"), "set_movable_in", "get_movable_in", TIMELINE_PRESENT);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "present_stuck_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_stuck_message", "get_stuck_message", TIMELINE_PRESENT);
    ADD_GROUP("Future", "future_");
    ADD_PROPERTYI(PropertyInfo(Variant::BOOL, "future_movable"), "set_movable_in", "get_movable_in", TIMELINE_FUTURE);
    ADD_PROPERTYI(PropertyInfo(Variant::STRING, "future_stuck_message", PROPERTY_HINT_MULTILINE_TEXT),
        "set_stuck_message", "get_stuck_message", TIMELINE_FUTURE);
}

void Crate::_ready() {
    name_label = Object::cast_to<Label>(get_node_or_null("NameLabel"));
    if (name_label) {
        name_label->set_text(display_name.to_upper());
    }
}

void Crate::interact() {
    CrateRoom *room = Object::cast_to<CrateRoom>(get_parent());
    if (room) room->push(this);
}

String Crate::get_prompt_text() const {
    if (!sunk && movable_in[timeline]) return String("Push ") + display_name;
    return String("Examine ") + display_name;
}

void Crate::_draw() {
    const Pen p{ this };
    const bool steel = look == "steel";
    const bool movable = movable_in[timeline];

    if (sunk) {
        // Dropped into the gap: only its top shows, level with the floor.
        p.box(-25, -25, 50, 50, steel ? METAL_DARK : WOOD_DARK);
        p.shade(-20, -20, 40, 40, 3, Color(0, 0, 0, 0.05f), Color(0, 0, 0, 0.3f));
        p.line(-18, -18, 18, 18, HOLE, 2.0f);
        p.line(18, -18, -18, 18, HOLE, 2.0f);
        return;
    }

    p.shadow(0, 25, 30, 6);
    if (steel) {
        const Color body = timeline == TIMELINE_PAST ? METAL : METAL.lerp(RUST, 0.65f);
        p.block(-24, -28, 48, 52, body, 16);
        // A pressed panel on the lid, and one on the front.
        p.shade(-18, -24, 36, 8, 2, body.lightened(0.3f), body.lightened(0.16f));
        p.shade(-18, -6, 36, 24, 2, body.darkened(0.2f), body.darkened(0.36f));
        p.rect(-18, -6, 36, 1.5f, Color(0, 0, 0, 0.25f));
        p.box(-7, 3, 14, 4, body.darkened(0.5f));          // the handle
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {
                p.dot(-21 + i * 42.0f, -9 + j * 30.0f, 1.6f, body.lightened(0.3f));
            }
        }
        if (timeline == TIMELINE_PAST) {
            // Wheels: in the Past it still rolls.
            p.ball(-15, 24, 4, HOLE);
            p.ball(15, 24, 4, HOLE);
        } else {
            p.oval(-14, 25, 13, 3, with_alpha(RUST, 0.7f));
            p.oval(15, 26, 10, 2.5f, with_alpha(RUST, 0.7f));
        }
    } else {
        p.block(-24, -28, 48, 52, WOOD, 16);
        for (int i = 1; i < 4; i++) {                       // planks on the lid
            p.rect(-24 + i * 12.0f, -28, 1.0f, 16, WOOD.darkened(0.12f));
        }
        p.line(-20, -9, 20, 20, WOOD_DARK, 4.0f);           // the brace on the front
        p.line(20, -9, -20, 20, WOOD_DARK, 4.0f);
        p.line(-20, -10, 20, 19, WOOD.darkened(0.1f), 1.0f);
        p.box(-24, -10, 4, 34, WOOD.darkened(0.15f));       // the frame
        p.box(20, -10, 4, 34, WOOD.darkened(0.15f));
        p.box(-24, 20, 48, 4, WOOD.darkened(0.15f));
        if (timeline == TIMELINE_PAST) {
            // Strapped to the floor.
            p.rect(-30, -8, 60, 5, GOLD.darkened(0.15f));
            p.rect(-30, 10, 60, 5, GOLD.darkened(0.15f));
            p.box(-33, 20, 7, 6, METAL_DARK);
            p.box(26, 20, 7, 6, METAL_DARK);
        } else if (timeline == TIMELINE_PRESENT) {
            p.line(-30, 18, -22, 26, GOLD.darkened(0.4f), 2.0f);  // a rotted strap end
            p.line(30, 20, 23, 27, GOLD.darkened(0.4f), 2.0f);
        }
    }
    if (!movable && timeline == TIMELINE_FUTURE) {
        p.c->draw_arc(Vector2(0, 22), 30, 0.2f, PI - 0.2f, 12, with_alpha(VIOLET, 0.5f), 2.0f);
    }
}

void Crate::set_symbol(const String &p_symbol) { symbol = p_symbol; }
String Crate::get_symbol() const { return symbol; }
void Crate::set_display_name(const String &p_name) { display_name = p_name; }
String Crate::get_display_name() const { return display_name; }
void Crate::set_look(const String &p_look) { look = p_look; queue_redraw(); }
String Crate::get_look() const { return look; }
void Crate::set_movable_in(int t, bool p_movable) {
    ERR_FAIL_INDEX(t, (int)TIMELINE_COUNT);
    movable_in[t] = p_movable;
}
bool Crate::get_movable_in(int t) const {
    ERR_FAIL_INDEX_V(t, (int)TIMELINE_COUNT, false);
    return movable_in[t];
}
void Crate::set_stuck_message(int t, const String &p_message) {
    ERR_FAIL_INDEX(t, (int)TIMELINE_COUNT);
    stuck_message[t] = p_message;
}
String Crate::get_stuck_message(int t) const {
    ERR_FAIL_INDEX_V(t, (int)TIMELINE_COUNT, String());
    return stuck_message[t];
}

// ======================= CrateRoom =======================

void CrateRoom::_bind_methods() {
    ADD_SIGNAL(MethodInfo("crate_pushed", PropertyInfo(Variant::STRING, "look")));

    ClassDB::bind_method(D_METHOD("_on_timeline_changed", "timeline"), &CrateRoom::_on_timeline_changed);
    ClassDB::bind_method(D_METHOD("_shift_guard", "target"), &CrateRoom::_shift_guard);
    ClassDB::bind_method(D_METHOD("reset"), &CrateRoom::reset);
    ClassDB::bind_method(D_METHOD("restart"), &CrateRoom::restart);
    ClassDB::bind_method(D_METHOD("set_reset_spawn", "path"), &CrateRoom::set_reset_spawn);
    ClassDB::bind_method(D_METHOD("get_reset_spawn"), &CrateRoom::get_reset_spawn);

    ClassDB::bind_method(D_METHOD("set_layout", "layout"), &CrateRoom::set_layout);
    ClassDB::bind_method(D_METHOD("get_layout"), &CrateRoom::get_layout);
    ClassDB::bind_method(D_METHOD("set_cell_size", "size"), &CrateRoom::set_cell_size);
    ClassDB::bind_method(D_METHOD("get_cell_size"), &CrateRoom::get_cell_size);
    ClassDB::bind_method(D_METHOD("set_goal_flag", "flag"), &CrateRoom::set_goal_flag);
    ClassDB::bind_method(D_METHOD("get_goal_flag"), &CrateRoom::get_goal_flag);
    ClassDB::bind_method(D_METHOD("set_state_key", "key"), &CrateRoom::set_state_key);
    ClassDB::bind_method(D_METHOD("get_state_key"), &CrateRoom::get_state_key);

    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "layout"), "set_layout", "get_layout");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "cell_size"), "set_cell_size", "get_cell_size");
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "goal_flag"), "set_goal_flag", "get_goal_flag");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "state_key"), "set_state_key", "get_state_key");
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "reset_spawn", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "Node2D"),
        "set_reset_spawn", "get_reset_spawn");
}

void CrateRoom::_ready() {
    add_to_group("crate_rooms");

    rows = (int)layout.size();
    columns = rows > 0 ? (int)layout[0].length() : 0;

    blocks = memnew(StaticBody2D);
    blocks->set_name("Blocks");
    add_child(blocks);

    for (int i = 0; i < get_child_count(); i++) {
        Crate *crate = Object::cast_to<Crate>(get_child(i));
        if (crate) crates.push_back(crate);
    }
    _load_positions();

    TimelineController *tc = TimelineController::get_singleton();
    if (tc) {
        tc->connect("timeline_changed", Callable(this, "_on_timeline_changed"));
        timeline = (Timeline)tc->get_timeline();
        tc->set_shift_guard(Callable(this, "_shift_guard"));
    }
    _refresh(false);

    hint = Object::cast_to<Label>(get_tree()->get_root()->find_child("ShiftHint", true, false));
    if (hint) {
        hint_before = hint->get_text();
        hint->set_text(hint_before + String("      [R]  reset room"));
    }
}

void CrateRoom::_exit_tree() {
    TimelineController *tc = TimelineController::get_singleton();
    if (tc) tc->set_shift_guard(Callable());
    if (hint) {
        hint->set_text(hint_before);
        hint = nullptr;
    }
}

void CrateRoom::_process(double delta) {
    if (Input::get_singleton()->is_action_just_pressed("reset_room")) {
        // Not while a log or card is up, or halfway through pulling something.
        LogDisplay *log = LogDisplay::get_singleton();
        StoryCard *card = StoryCard::get_singleton();
        if (!(log && log->is_open()) && !(card && card->is_open()) && !WorkBar::busy()) {
            restart();
        }
    }

    time += (float)delta;
    if (timeline == TIMELINE_FUTURE) queue_redraw();  // the gap glows
}

bool CrateRoom::_inside(const Vector2i &c) const {
    return c.x >= 0 && c.y >= 0 && c.x < columns && c.y < rows;
}

char32_t CrateRoom::_symbol(const Vector2i &c) const {
    if (!_inside(c)) return U'#';
    const String row = layout[c.y];
    return c.x < row.length() ? row[c.x] : U'#';
}

bool CrateRoom::_is_plate(const Vector2i &c) const {
    const char32_t s = _symbol(c);
    return s == U'A' || s == U'2';
}

bool CrateRoom::_is_gap(const Vector2i &c, int t) const {
    return _symbol(c) == U'A' && t == TIMELINE_FUTURE;
}

bool CrateRoom::_is_obstacle(const Vector2i &c, int t) const {
    switch (_symbol(c)) {
        case U'#': return true;
        case U'r': return t != TIMELINE_PAST;
        case U'c':
        case U'g': return t == TIMELINE_PAST;
        default:   return false;
    }
}

Crate *CrateRoom::_crate_at(const Vector2i &c, int t) const {
    for (int i = 0; i < crates.size(); i++) {
        if (crates[i]->cell[t] == c) return crates[i];
    }
    return nullptr;
}

bool CrateRoom::_is_walkable(const Vector2i &c, int t) const {
    if (!_inside(c) || _is_obstacle(c, t)) return false;
    const bool crate_here = _crate_at(c, t) != nullptr;
    // A crate in a gap is a bridge; a crate anywhere else is in the way.
    return _is_gap(c, t) ? crate_here : !crate_here;
}

Vector2 CrateRoom::_cell_centre(const Vector2i &c) const {
    return Vector2((c.x - columns * 0.5f + 0.5f) * cell_size, (c.y - rows * 0.5f + 0.5f) * cell_size);
}

Vector2i CrateRoom::_cell_of(const Vector2 &local) const {
    return Vector2i((int)Math::floor(local.x / cell_size + columns * 0.5f),
        (int)Math::floor(local.y / cell_size + rows * 0.5f));
}

void CrateRoom::_load_positions() {
    GameState *gs = GameState::get_singleton();
    for (int i = 0; i < crates.size(); i++) {
        Crate *crate = crates[i];
        // Start square: wherever the crate's letter is in the layout.
        Vector2i start;
        for (int y = 0; y < rows; y++) {
            const int x = layout[y].find(crate->symbol);
            if (x >= 0 && !crate->symbol.is_empty()) start = Vector2i(x, y);
        }
        for (int t = 0; t < TIMELINE_COUNT; t++) crate->cell[t] = start;

        const StringName key = StringName(state_key + String("_") + crate->symbol);
        if (gs && gs->has_value(key)) {
            const Array saved = gs->get_value(key, Array());
            for (int t = 0; t < TIMELINE_COUNT && t < saved.size(); t++) {
                crate->cell[t] = saved[t];
            }
        }
    }
}

void CrateRoom::_save_positions() {
    GameState *gs = GameState::get_singleton();
    if (!gs) return;
    for (int i = 0; i < crates.size(); i++) {
        Array cells;
        for (int t = 0; t < TIMELINE_COUNT; t++) cells.push_back(crates[i]->cell[t]);
        gs->set_value(StringName(state_key + String("_") + crates[i]->symbol), cells);
    }
}

// Brings what is on screen and what is solid into line with the current time.
void CrateRoom::_refresh(bool animate) {
    for (int i = 0; i < crates.size(); i++) {
        Crate *crate = crates[i];
        crate->timeline = timeline;
        crate->sunk = _is_gap(crate->cell[timeline], timeline);
        crate->set_z_index(crate->sunk ? 0 : 1);
        const Vector2 target = _cell_centre(crate->cell[timeline]);
        if (animate) {
            Ref<Tween> tween = create_tween();
            tween->set_trans(Tween::TRANS_SINE);
            tween->tween_property(crate, NodePath("position"), target, 0.16);
        } else {
            crate->set_position(target);
        }
        if (crate->name_label) crate->name_label->set_visible(!crate->sunk);
        crate->queue_redraw();
    }

    // One solid square for everything the player cannot walk through.
    while (blocks->get_child_count() > 0) {
        Node *old = blocks->get_child(0);
        blocks->remove_child(old);
        old->queue_free();
    }
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < columns; x++) {
            const Vector2i c(x, y);
            if (_is_walkable(c, timeline)) continue;
            Ref<RectangleShape2D> shape;
            shape.instantiate();
            shape->set_size(Vector2(cell_size, cell_size));
            CollisionShape2D *solid = memnew(CollisionShape2D);
            solid->set_shape(shape);
            solid->set_position(_cell_centre(c));
            blocks->add_child(solid);
        }
    }

    _check_goal();
    queue_redraw();
}

void CrateRoom::_check_goal() {
    // The plates are only wired up in the Present.
    if (timeline != TIMELINE_PRESENT || goal_flag.is_empty()) return;
    GameState *gs = GameState::get_singleton();
    if (!gs || gs->has_flag(goal_flag)) return;

    bool any = false;
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < columns; x++) {
            const Vector2i c(x, y);
            if (!_is_plate(c)) continue;
            any = true;
            if (!_crate_at(c, TIMELINE_PRESENT)) return;
        }
    }
    if (any) gs->set_flag(goal_flag);
}

void CrateRoom::push(Crate *crate) {
    const String title = crate->display_name.to_upper();
    const int t = (int)timeline;

    if (crate->sunk) {
        LogDisplay::present(title, "It has dropped into the gap in the floor and wedged there.\n"
            "You can walk across it.");
        return;
    }
    if (!crate->movable_in[t]) {
        LogDisplay::present(title, crate->stuck_message[t]);
        return;
    }

    // Pushed straight away from wherever the player is standing.
    Vector2 from = crate->get_position();
    Node2D *player = Object::cast_to<Node2D>(get_tree()->get_root()->find_child("Player", true, false));
    if (player) from = to_local(player->get_global_position());
    const Vector2 away = crate->get_position() - from;
    Vector2i step;
    if (Math::abs(away.x) >= Math::abs(away.y)) {
        step = Vector2i(away.x >= 0.0f ? 1 : -1, 0);
    } else {
        step = Vector2i(0, away.y >= 0.0f ? 1 : -1);
    }
    const Vector2i target = crate->cell[t] + step;

    if (!_inside(target) || _is_obstacle(target, t) || _crate_at(target, t)) {
        LogDisplay::present(title, "It will not go that way. Something is in the way.");
        return;
    }
    // The push carries into every later time, so the square has to be free
    // in those times too.
    for (int later = t + 1; later < TIMELINE_COUNT; later++) {
        Crate *other = _crate_at(target, later);
        if (_is_obstacle(target, later) || (other && other != crate)) {
            LogDisplay::present(title, String("It will not go that way.\nIn the ") + String(TIME_NAMES[later])
                + String(", something else is already in that place."));
            return;
        }
    }

    for (int later = t; later < TIMELINE_COUNT; later++) {
        crate->cell[later] = target;
    }
    _save_positions();
    _refresh(true);
    emit_signal("crate_pushed", crate->look);
}

void CrateRoom::reset() {
    GameState *gs = GameState::get_singleton();
    for (int i = 0; i < crates.size(); i++) {
        if (gs) gs->erase_value(StringName(state_key + String("_") + crates[i]->symbol));
    }
    _load_positions();
    _refresh(false);
}

void CrateRoom::restart() {
    reset();
    Node2D *spawn = reset_spawn.is_empty() ? nullptr : Object::cast_to<Node2D>(get_node_or_null(reset_spawn));
    Node2D *player = Object::cast_to<Node2D>(get_tree()->get_root()->find_child("Player", true, false));
    if (spawn && player) {
        player->set_global_position(spawn->get_global_position());
        CharacterBody2D *body = Object::cast_to<CharacterBody2D>(player);
        if (body) body->set_velocity(Vector2());
    }
    LogDisplay::present("ROOM RESET", "Every crate is back where it started, in every time.\n"
        "You are back at the door you came in by.");
}

void CrateRoom::_on_timeline_changed(int p_timeline) {
    timeline = (Timeline)p_timeline;
    _refresh(false);
}

String CrateRoom::_shift_guard(int p_target) {
    Node2D *player = Object::cast_to<Node2D>(get_tree()->get_root()->find_child("Player", true, false));
    if (!player) return String();
    const Vector2 at = to_local(player->get_global_position());
    // The player's body is 12 pixels in radius and can overlap two squares.
    const float r = 13.0f;
    const Vector2 corners[5] = { at, at + Vector2(r, 0), at + Vector2(-r, 0), at + Vector2(0, r), at + Vector2(0, -r) };
    for (int i = 0; i < 5; i++) {
        const Vector2i c = _cell_of(corners[i]);
        if (_inside(c) && !_is_walkable(c, p_target)) {
            return String("You cannot shift while standing here.\nIn the ") + String(TIME_NAMES[p_target])
                + String(", something solid is in this spot. Step aside first.");
        }
    }
    return String();
}

void CrateRoom::_draw() {
    const Pen p{ this };
    const int t = (int)timeline;
    const float h = cell_size * 0.5f;

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < columns; x++) {
            const Vector2i c(x, y);
            const Vector2 o = _cell_centre(c);
            const char32_t s = _symbol(c);

            if (_is_plate(c) && !_is_gap(c, t)) {
                const bool held = _crate_at(c, t) != nullptr;
                p.box(o.x - 24, o.y - 24, 48, 48, METAL_DARK);
                p.rect(o.x - 20, o.y - 20, 40, 40, held ? GREEN.darkened(0.35f) : GOLD.darkened(0.45f));
                p.rect(o.x - 20, o.y - 20, 40, 4, held ? GREEN : GOLD);
                p.rect(o.x - 20, o.y + 16, 40, 4, held ? GREEN : GOLD);
                if (s == U'A' && t == TIMELINE_PRESENT) {
                    // The floor here is already giving way.
                    p.line(o.x - 30, o.y - 12, o.x - 8, o.y - 2, HOLE, 2.0f);
                    p.line(o.x - 8, o.y - 2, o.x - 14, o.y + 20, HOLE, 2.0f);
                    p.line(o.x - 8, o.y - 2, o.x + 28, o.y + 8, HOLE, 2.0f);
                }
            }
            if (_is_gap(c, t)) {
                const float g = 0.5f + 0.5f * Math::sin(time * 2.5f);
                p.rect(o.x - h, o.y - h, cell_size, cell_size, HOLE);
                p.rect(o.x - h + 5, o.y - h + 5, cell_size - 10, cell_size - 10, Color(0, 0, 0, 1));
                p.c->draw_rect(Rect2(o.x - h + 1, o.y - h + 1, cell_size - 2, cell_size - 2),
                    with_alpha(VIOLET, 0.45f + 0.4f * g), false, 2.0f);
            }

            if (s == U'#') {
                p.block(o.x - h + 1, o.y - h + 1, cell_size - 2, cell_size - 2, METAL.darkened(0.12f), 18);
                p.rect(o.x - h + 8, o.y + 6, cell_size - 16, 3, HOLE);
                p.dot(o.x - h + 9, o.y + h - 9, 2, HOLE);
                p.dot(o.x + h - 9, o.y + h - 9, 2, HOLE);
            } else if (s == U'r' && t != TIMELINE_PAST) {
                const Color rock = t == TIMELINE_FUTURE ? Color(0.36f, 0.32f, 0.46f, 1.0f) : Color(0.4f, 0.42f, 0.46f, 1.0f);
                p.poly(points({ o.x - 28, o.y + 26, o.x - 22, o.y - 6, o.x - 4, o.y - 24, o.x + 14, o.y - 14,
                                o.x + 28, o.y + 8, o.x + 26, o.y + 26 }), rock);
                p.poly(points({ o.x - 22, o.y - 6, o.x - 4, o.y - 24, o.x + 2, o.y - 2, o.x - 12, o.y + 6 }),
                    rock.lightened(0.18f), false);
                p.poly(points({ o.x + 4, o.y + 26, o.x + 10, o.y + 6, o.x + 24, o.y + 10, o.x + 26, o.y + 26 }),
                    rock.darkened(0.25f), false);
            } else if (s == U'c' && t == TIMELINE_PAST) {
                // Crew cargo, netted down.
                p.shadow(o.x, o.y + 25, 30, 5);
                p.block(o.x - 26, o.y - 4, 26, 28, WOOD.darkened(0.1f), 8);
                p.block(o.x + 2, o.y - 10, 24, 34, WOOD, 9);
                p.block(o.x - 16, o.y - 26, 30, 22, WOOD.lightened(0.1f), 8);
                p.line(o.x - 28, o.y - 26, o.x + 28, o.y + 24, GOLD.darkened(0.2f), 1.5f);
                p.line(o.x + 28, o.y - 26, o.x - 28, o.y + 24, GOLD.darkened(0.2f), 1.5f);
            } else if (s == U'g') {
                if (t == TIMELINE_PAST) {
                    // A barred gate, shut.
                    p.box(o.x - h + 2, o.y - h + 2, cell_size - 4, 6, METAL);
                    p.box(o.x - h + 2, o.y + h - 8, cell_size - 4, 6, METAL);
                    for (int i = 0; i < 5; i++) {
                        p.box(o.x - 24 + i * 12.0f - 1.5f, o.y - h + 6, 3, cell_size - 12, METAL_LIGHT);
                    }
                    p.box(o.x - 6, o.y - 5, 12, 10, GOLD);
                } else {
                    // What is left of it: the frame, hanging open.
                    p.rect(o.x - h + 2, o.y - h + 2, cell_size - 4, 4, METAL.lerp(RUST, 0.6f));
                    p.rect(o.x - h + 2, o.y + h - 6, cell_size - 4, 4, METAL.lerp(RUST, 0.6f));
                }
            }
        }
    }
}

void CrateRoom::set_layout(const PackedStringArray &p_layout) { layout = p_layout; }
PackedStringArray CrateRoom::get_layout() const { return layout; }
void CrateRoom::set_cell_size(float p_size) { cell_size = p_size; }
float CrateRoom::get_cell_size() const { return cell_size; }
void CrateRoom::set_goal_flag(const StringName &p_flag) { goal_flag = p_flag; }
StringName CrateRoom::get_goal_flag() const { return goal_flag; }
void CrateRoom::set_state_key(const String &p_key) { state_key = p_key; }
String CrateRoom::get_state_key() const { return state_key; }
void CrateRoom::set_reset_spawn(const NodePath &p_path) { reset_spawn = p_path; }
NodePath CrateRoom::get_reset_spawn() const { return reset_spawn; }

// ======================= CrateReset =======================

void CrateReset::_bind_methods() {}

void CrateReset::_ready() {
    _find_art("LeverVisual");
}

void CrateReset::interact() {
    _begin_work("RESETTING...", 0.8, Object::cast_to<Art>(get_node_or_null("LeverVisual")));
}

void CrateReset::_finish_work() {
    CrateRoom *room = Object::cast_to<CrateRoom>(get_parent());
    if (room) room->reset();
    LogDisplay::present("RESET LEVER", "Every crate is back where it started, in every time.");
}

String CrateReset::get_prompt_text() const {
    return "Pull Reset Lever";
}
