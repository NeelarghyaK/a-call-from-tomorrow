#include "test_menu.h"
#include "carry.h"
#include "game_state.h"
#include "log_display.h"
#include "room_manager.h"
#include "story_card.h"
#include "timeline_controller.h"
#include "work_bar.h"
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <vector>

using namespace godot;

namespace {

// Everything solving a level leaves behind, so that a level passed from the
// menu ends up the same as one that was played.
struct Level {
    const char *scene;
    const char *spawn;  // where the player stands on arriving
    std::vector<const char *> flags;
    std::vector<const char *> used_items;
};

const std::vector<Level> &levels() {
    static const std::vector<Level> LEVELS = {
        { "res://scenes/rooms/room_01.tscn", "SpawnFromHub", { "room01_lockdown" }, {} },
        { "res://scenes/rooms/room_02.tscn", "SpawnFromEntry", { "room02_bulkhead" }, {} },
        { "res://scenes/rooms/room_03.tscn", "SpawnFromHub", { "room03_power" }, {} },
        { "res://scenes/rooms/room_04.tscn", "SpawnFromMaintenance",
            { "room04_locker_open", "room04_lens", "room04_cell", "room04_array" },
            { "keycard", "lens", "cell" } },
        { "res://scenes/rooms/room_storage.tscn", "SpawnFromLab", { "storage_plates" }, {} },
        { "res://scenes/rooms/room_05.tscn", "SpawnFromLab",
            { "room05_breaker", "room05_cradle_open", "room05_key", "room05_core" },
            { "fuse", "badge", "key" } },
    };
    return LEVELS;
}

// Stays true until the game is closed, even when the game restarts itself.
bool unlocked = false;

void solve(int index) {
    GameState *gs = GameState::get_singleton();
    const Level &level = levels()[index];
    for (const char *item : level.used_items) {
        carry::set_item_state(item, carry::STATE_USED);
    }
    // Room 3 also remembers which cable was chosen.
    if (index == 2) gs->set_value("room03_route", "B");
    for (const char *flag : level.flags) {
        gs->set_flag(flag);
    }
}

} // namespace

void TestMenu::_bind_methods() {
    ClassDB::bind_method(D_METHOD("_on_password_submitted", "text"), &TestMenu::_on_password_submitted);
    ClassDB::bind_method(D_METHOD("_clear_text"), &TestMenu::_clear_text);
    ClassDB::bind_method(D_METHOD("set_password_file", "path"), &TestMenu::set_password_file);
    ClassDB::bind_method(D_METHOD("get_password_file"), &TestMenu::get_password_file);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "password_file"), "set_password_file", "get_password_file");
}

void TestMenu::_ready() {
    set_process_mode(PROCESS_MODE_ALWAYS);
    root = Object::cast_to<Control>(get_node_or_null("Root"));
    locked_box = Object::cast_to<Control>(get_node_or_null("Root/Center/Panel/Margin/VBox/Locked"));
    menu_box = Object::cast_to<Control>(get_node_or_null("Root/Center/Panel/Margin/VBox/Menu"));
    password_edit = Object::cast_to<LineEdit>(get_node_or_null("Root/Center/Panel/Margin/VBox/Locked/Password"));
    sounds_box = Object::cast_to<SoundTest>(get_node_or_null("Root/Center/Panel/Margin/VBox/Sounds"));
    message_label = Object::cast_to<Label>(get_node_or_null("Root/Center/Panel/Margin/VBox/Message"));

    if (!root || !locked_box || !menu_box || !sounds_box || !password_edit || !message_label) {
        UtilityFunctions::push_error("[TestMenu] Missing child nodes.");
        root = nullptr;
        return;
    }
    root->hide();
    password_edit->connect("text_submitted", Callable(this, "_on_password_submitted"));
}

String TestMenu::_password() const {
    if (!OS::get_singleton()->is_debug_build()) return String();
    Ref<FileAccess> file = FileAccess::open(password_file, FileAccess::READ);
    return file.is_valid() ? file->get_line().strip_edges() : String();
}

void TestMenu::_open() {
    // Not halfway through an action: the room it belongs to may be about to go.
    if (WorkBar::busy() || _password().is_empty()) return;

    sounds_box->hide();
    root->show();
    get_tree()->set_pause(true);
    message_label->set_text(String());
    locked_box->set_visible(!unlocked);
    menu_box->set_visible(unlocked);
    if (!unlocked) {
        password_edit->clear();
        password_edit->grab_focus();
    }
}

void TestMenu::_show_sounds(bool p_show) {
    sounds_box->stop();
    message_label->set_text(String());
    menu_box->set_visible(!p_show);
    if (p_show) sounds_box->open();
    else sounds_box->hide();
}

void TestMenu::_close() {
    sounds_box->stop();
    password_edit->release_focus();
    root->hide();
    get_tree()->set_pause(false);
}

void TestMenu::_input(const Ref<InputEvent> &event) {
    Ref<InputEventKey> key = event;
    if (!root || key.is_null() || !key->is_pressed() || key->is_echo()) return;

    const Key code = key->get_keycode();
    const bool is_open = root->is_visible();
    if (code == KEY_F2) {
        if (is_open) _close();
        else _open();
    } else if (is_open && code == KEY_ESCAPE) {
        _close();
    } else if (is_open && unlocked && code == KEY_S) {
        _show_sounds(!sounds_box->is_visible());
    } else if (sounds_box->is_visible()) {
        return;  // the arrows and Enter work its buttons
    } else if (is_open && unlocked && code == KEY_P) {
        _pass_level();
    } else if (is_open && unlocked && code >= KEY_1 && code <= KEY_6) {
        _go_to_level((int)code - (int)KEY_1);
    } else if (is_open && unlocked && code >= KEY_KP_1 && code <= KEY_KP_6) {
        _go_to_level((int)code - (int)KEY_KP_1);
    } else {
        return;
    }
    if (Viewport *viewport = get_viewport()) viewport->set_input_as_handled();
}

void TestMenu::_on_password_submitted(const String &text) {
    const String password = _password();
    if (password.is_empty() || text.strip_edges() != password) {
        message_label->set_text("Wrong password.");
        password_edit->clear();
        password_edit->grab_focus();
        return;
    }
    unlocked = true;
    password_edit->release_focus();
    message_label->set_text(String());
    locked_box->hide();
    menu_box->show();
}

void TestMenu::_pass_level() {
    RoomManager *rm = RoomManager::get_singleton();
    GameState *gs = GameState::get_singleton();
    StoryCard *card = StoryCard::get_singleton();
    if (!rm || !gs || !next_scene.is_empty()) return;

    int index = -1;
    for (int i = 0; i < (int)levels().size(); i++) {
        if (rm->get_room_path() == String(levels()[i].scene)) index = i;
    }
    if (index < 0) return;

    const int last = (int)levels().size() - 1;
    if (index == last && gs->has_flag("room05_core")) {
        message_label->set_text("This puzzle is already solved. The rest is the ending.");
        return;
    }

    _close();
    if (card) card->close_card();
    // Whatever is in hand belongs to a puzzle that is now over.
    if (carry::is_holding()) carry::release();
    solve(index);

    // The last level has nowhere to go: rebuild it, so it looks solved.
    const Level &next = levels()[MIN(index + 1, last)];
    next_scene = next.scene;
    next_spawn = next.spawn;
    wait_frames = 3;  // time for the level's story to appear
}

void TestMenu::_process(double delta) {
    if (next_scene.is_empty() || get_tree()->is_paused()) return;
    if (wait_frames > 0) {
        wait_frames--;
        return;
    }
    LogDisplay *log = LogDisplay::get_singleton();
    StoryCard *card = StoryCard::get_singleton();
    if ((log && log->is_open()) || (card && card->is_open()) || WorkBar::busy()) return;

    if (TimelineController *tc = TimelineController::get_singleton()) {
        tc->set_timeline(TIMELINE_PRESENT);
    }
    if (RoomManager *rm = RoomManager::get_singleton()) {
        rm->change_room(next_scene, next_spawn);
    }
    next_scene = String();
}

void TestMenu::_go_to_level(int index) {
    RoomManager *rm = RoomManager::get_singleton();
    GameState *gs = GameState::get_singleton();
    TimelineController *tc = TimelineController::get_singleton();
    if (!rm || !gs || !tc || index < 0 || index >= (int)levels().size()) return;

    _close();
    next_scene = String();
    if (StoryCard *card = StoryCard::get_singleton()) card->close_card();
    _clear_text();

    // Start again from nothing, then solve only the levels before this one.
    if (carry::is_holding()) carry::release();
    gs->clear_flags();
    tc->set_timeline(TIMELINE_PRESENT);
    for (int i = 0; i < index; i++) {
        solve(i);
    }
    rm->change_room(levels()[index].scene, levels()[index].spawn);
    // The room being left may react to those flags with its own story. This
    // runs after that, and before the new room's story.
    call_deferred("_clear_text");
}

void TestMenu::_clear_text() {
    if (LogDisplay *log = LogDisplay::get_singleton()) log->close_log();
}

void TestMenu::set_password_file(const String &p_path) { password_file = p_path; }
String TestMenu::get_password_file() const { return password_file; }
