#include "sound_test.h"
#include "sound_board.h"
#include <godot_cpp/classes/grid_container.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const int FONT_SIZE = 13;
static const char *const BACK_HINT = "[S] Back";
static const int WALK_STEPS = 8;
static const double STEP_SECONDS = 0.26;  // as fast as the player's legs move
static const Color HEADING(0.6f, 0.68f, 0.72f, 1.0f);
static const Color RECORDED(0.98f, 0.8f, 0.25f, 1.0f);
static const Color ORIGINAL(0.45f, 0.9f, 0.95f, 1.0f);

void SoundTest::_bind_methods() {
    ClassDB::bind_method(D_METHOD("open"), &SoundTest::open);
    ClassDB::bind_method(D_METHOD("stop"), &SoundTest::stop);
    ClassDB::bind_method(D_METHOD("_on_listen", "sound_name", "recorded"), &SoundTest::_on_listen);
    ClassDB::bind_method(D_METHOD("_on_choice", "sound_name"), &SoundTest::_on_choice);
    ClassDB::bind_method(D_METHOD("_on_choose_all", "recorded"), &SoundTest::_on_choose_all);
    ClassDB::bind_method(D_METHOD("set_sound_board_path", "path"), &SoundTest::set_sound_board_path);
    ClassDB::bind_method(D_METHOD("get_sound_board_path"), &SoundTest::get_sound_board_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "sound_board_path", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "SoundBoard"),
        "set_sound_board_path", "get_sound_board_path");
}

void SoundTest::_ready() {
    player = memnew(AudioStreamPlayer);
    player->set_name("Preview");  // not "Player", which is how rooms find Rin
    add_child(player);
}

SoundBoard *SoundTest::_board() const {
    return Object::cast_to<SoundBoard>(get_node_or_null(sound_board_path));
}

Button *SoundTest::_add_button(Node *parent, const String &text, const Callable &pressed) {
    Button *button = memnew(Button);
    button->set_text(text);
    button->add_theme_font_size_override("font_size", FONT_SIZE);
    // So that it looks like a button against the dark panel.
    Ref<StyleBoxFlat> box;
    box.instantiate();
    box->set_bg_color(Color(0.13f, 0.2f, 0.27f, 1.0f));
    box->set_corner_radius_all(3);
    box->set_content_margin_all(3.0f);
    box->set_content_margin(SIDE_LEFT, 8.0f);
    box->set_content_margin(SIDE_RIGHT, 8.0f);
    button->add_theme_stylebox_override("normal", box);
    Ref<StyleBoxFlat> hover = box->duplicate();
    hover->set_bg_color(Color(0.2f, 0.31f, 0.4f, 1.0f));
    button->add_theme_stylebox_override("hover", hover);
    button->connect("pressed", pressed);
    parent->add_child(button);
    return button;
}

static Label *add_label(Node *parent, const String &text, const Color &color) {
    Label *label = memnew(Label);
    label->set_text(text);
    label->add_theme_font_size_override("font_size", FONT_SIZE);
    label->add_theme_color_override("font_color", color);
    parent->add_child(label);
    return label;
}

void SoundTest::_build() {
    SoundBoard *board = _board();
    if (!board || first_button) return;

    GridContainer *grid = memnew(GridContainer);
    grid->set_name("Grid");
    grid->set_columns(4);
    grid->add_theme_constant_override("h_separation", 12);
    grid->add_theme_constant_override("v_separation", 2);
    add_child(grid);
    add_label(grid, "Sound", HEADING);
    add_label(grid, "Listen", HEADING);
    add_label(grid, "Listen", HEADING);
    add_label(grid, "Used in the game (press to change)", HEADING);

    // Sounds with only one version have nothing to choose, so they share a row.
    HBoxContainer *others = memnew(HBoxContainer);
    others->set_name("Others");
    add_label(others, "No recording:", HEADING);

    const PackedStringArray names = board->get_sound_names();
    for (int i = 0; i < names.size(); i++) {
        const String name = names[i];
        const bool has_original = board->get_version(name, false).is_valid();
        const Callable play_original = Callable(this, "_on_listen").bind(name, false);
        if (board->get_version(name, true).is_null()) {
            if (has_original) {
                _add_button(others, board->get_sound_label(name), play_original)->set_name(name);
            }
            continue;
        }
        add_label(grid, board->get_sound_label(name), Color(1, 1, 1, 1));
        Button *original = _add_button(grid, has_original ? "Play original" : "No original", play_original);
        original->set_name(name + String("_original"));
        original->set_disabled(!has_original);
        original->set_focus_mode(has_original ? FOCUS_ALL : FOCUS_NONE);
        Button *recording = _add_button(grid, "Play recording", Callable(this, "_on_listen").bind(name, true));
        recording->set_name(name + String("_recording"));
        if (!first_button) first_button = has_original ? original : recording;

        Row row;
        row.name = name;
        row.choice = _add_button(grid, String(), Callable(this, "_on_choice").bind(name));
        row.choice->set_name(name + String("_choice"));
        rows.push_back(row);
    }
    add_child(others);

    HBoxContainer *actions = memnew(HBoxContainer);
    actions->set_name("Actions");
    add_child(actions);
    _add_button(actions, "Use all originals", Callable(this, "_on_choose_all").bind(false))->set_name("AllOriginals");
    _add_button(actions, "Use all recordings", Callable(this, "_on_choose_all").bind(true))->set_name("AllRecordings");
    Button *stop_button = _add_button(actions, "Stop sound", Callable(this, "stop"));
    stop_button->set_name("Stop");
    if (!first_button) first_button = stop_button;
    status = add_label(actions, String(), HEADING);
    status->set_name("Status");
}

void SoundTest::_refresh() {
    SoundBoard *board = _board();
    if (!board) return;
    for (const Row &row : rows) {
        const bool recorded = board->is_recorded(row.name);
        const bool silent = !recorded && board->get_version(row.name, false).is_null();
        row.choice->set_text(recorded ? "RECORDING" : (silent ? "NO SOUND" : "ORIGINAL"));
        const Color color = recorded ? RECORDED : (silent ? HEADING : ORIGINAL);
        row.choice->add_theme_color_override("font_color", color);
        row.choice->add_theme_color_override("font_focus_color", color);
        row.choice->add_theme_color_override("font_hover_color", color);
    }
}

void SoundTest::open() {
    _build();
    _refresh();
    show();
    if (status) status->set_text(BACK_HINT);
    if (first_button) first_button->grab_focus();
}

void SoundTest::stop() {
    repeats_left = 0;
    if (player) player->stop();
}

void SoundTest::_on_listen(const String &sound_name, bool recorded) {
    stop();
    SoundBoard *board = _board();
    if (!board || !player) return;
    Ref<AudioStream> stream = board->get_version(sound_name, recorded);
    if (stream.is_null()) return;

    player->set_stream(stream);
    player->set_volume_db(board->get_volume(sound_name));
    player->play();
    if (sound_name == String("step")) {
        repeats_left = WALK_STEPS - 1;
        next_repeat = STEP_SECONDS;
    }
}

void SoundTest::_process(double delta) {
    if (repeats_left <= 0) return;
    next_repeat -= delta;
    if (next_repeat > 0.0) return;
    next_repeat += STEP_SECONDS;
    repeats_left--;
    player->play();
}

void SoundTest::_show_saved(bool saved) {
    _refresh();
    if (status) status->set_text(saved ? "Saved.   [S] Back" : "Could not save: lasts until you restart.");
}

void SoundTest::_on_choice(const String &sound_name) {
    if (SoundBoard *board = _board()) {
        board->use_recorded(sound_name, !board->is_recorded(sound_name));
        _show_saved(board->save_choices());
    }
}

void SoundTest::_on_choose_all(bool recorded) {
    if (SoundBoard *board = _board()) {
        for (const Row &row : rows) board->use_recorded(row.name, recorded);
        _show_saved(board->save_choices());
    }
}

void SoundTest::set_sound_board_path(const NodePath &p_path) { sound_board_path = p_path; }
NodePath SoundTest::get_sound_board_path() const { return sound_board_path; }
