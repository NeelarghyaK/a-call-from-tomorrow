#include "story_card.h"
#include "timeline_controller.h"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

// Seconds before the first hidden words appear, and between the rest.
static const double REVEAL_FIRST = 1.4;
static const double REVEAL_NEXT = 1.0;
static const double TYPE_SPEED = 46.0;  // characters a second
static const double FLASH_WAIT = 1.5;   // text waits for a white flash to fade

// The size the card is laid out for; it is scaled up to fill a bigger window.
static const Vector2 LAYOUT_SIZE(1152.0f, 648.0f);

static const Color TITLE_COLOR(1.0f, 0.79f, 0.36f, 1.0f);

// These pictures include the game's title, so the page does not repeat it.
static bool draws_title(const String &scene) {
    return scene == "title" || scene == "end";
}

void StoryCard::_bind_methods() {
    ClassDB::bind_method(D_METHOD("show_card", "title", "body", "restart_after"), &StoryCard::show_card);
    ClassDB::bind_method(D_METHOD("show_pages", "text", "restart_after"), &StoryCard::show_pages);
    ClassDB::bind_method(D_METHOD("show_ending", "text"), &StoryCard::show_ending);
    ClassDB::bind_method(D_METHOD("go_back"), &StoryCard::go_back);
    ClassDB::bind_method(D_METHOD("close_card"), &StoryCard::close_card);
    ClassDB::bind_method(D_METHOD("dismiss"), &StoryCard::dismiss);
    ClassDB::bind_method(D_METHOD("_fit_to_window"), &StoryCard::_fit_to_window);
    ClassDB::bind_method(D_METHOD("is_revealing"), &StoryCard::is_revealing);
    ClassDB::bind_method(D_METHOD("is_open"), &StoryCard::is_open);

    ClassDB::bind_method(D_METHOD("set_intro_title", "text"), &StoryCard::set_intro_title);
    ClassDB::bind_method(D_METHOD("get_intro_title"), &StoryCard::get_intro_title);
    ClassDB::bind_method(D_METHOD("set_intro_body", "text"), &StoryCard::set_intro_body);
    ClassDB::bind_method(D_METHOD("get_intro_body"), &StoryCard::get_intro_body);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "intro_title"), "set_intro_title", "get_intro_title");
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "intro_body", PROPERTY_HINT_MULTILINE_TEXT),
        "set_intro_body", "get_intro_body");

    ADD_SIGNAL(MethodInfo("card_opened"));
    ADD_SIGNAL(MethodInfo("card_closed"));
    // `wave` is how badly a voice message glitches; below 0, it is not one.
    ADD_SIGNAL(MethodInfo("story_page_shown", PropertyInfo(Variant::STRING, "title"),
        PropertyInfo(Variant::FLOAT, "wave")));
    ADD_SIGNAL(MethodInfo("title_shifted"));
    // The player pressed a key that did something to the text: next or back.
    ADD_SIGNAL(MethodInfo("page_turned", PropertyInfo(Variant::BOOL, "back")));
}

void StoryCard::_enter_tree() {
    Engine::get_singleton()->register_singleton("StoryCard", this);
}

void StoryCard::_exit_tree() {
    if (Engine::get_singleton()->has_singleton("StoryCard")) {
        Engine::get_singleton()->unregister_singleton("StoryCard");
    }
}

void StoryCard::_ready() {
    root = Object::cast_to<Control>(get_node_or_null("Root"));
    title_label = Object::cast_to<Label>(get_node_or_null("Root/Text/Row/VBox/TitleLabel"));
    body_label = Object::cast_to<RichTextLabel>(get_node_or_null("Root/Text/Row/VBox/BodyLabel"));
    hint_label = Object::cast_to<Label>(get_node_or_null("Root/Text/HintLabel"));
    picture = Object::cast_to<StoryScene>(get_node_or_null("Root/Picture"));
    portrait = Object::cast_to<Portrait>(get_node_or_null("Root/Text/Row/Portrait"));

    if (!root || !title_label || !body_label || !picture || !portrait) {
        UtilityFunctions::push_error("[StoryCard] Missing child nodes.");
        return;
    }
    root->hide();
    root->set_anchors_preset(Control::PRESET_TOP_LEFT);
    get_viewport()->connect("size_changed", Callable(this, "_fit_to_window"));
    _fit_to_window();

    // The game opens on the intro card, if one is set.
    if (!intro_body.is_empty()) {
        show_card(intro_title, intro_body, false);
    }
}

void StoryCard::_fit_to_window() {
    if (!root || !is_inside_tree()) return;
    const Vector2 window = get_viewport()->get_visible_rect().size;
    const float scale = Math::min(window.x / LAYOUT_SIZE.x, window.y / LAYOUT_SIZE.y);
    if (scale <= 0.0f) return;
    root->set_position(Vector2());
    root->set_scale(Vector2(scale, scale));
    root->set_size(window / scale);
}

void StoryCard::show_card(const String &title, const String &body, bool restart_after) {
    show_pages(title.is_empty() ? body : String("# ") + title + String("\n") + body, restart_after);
}

void StoryCard::show_pages(const String &text, bool restart_after) {
    if (!root || !title_label || !body_label || !picture || !portrait) return;

    pages = story_text::parse(text);
    page = 0;
    furthest_page = -1;
    restart_on_dismiss = restart_after;
    _show_page();
    root->show();

    if (!open) {
        open = true;
        emit_signal("card_opened");
    }
}

void StoryCard::_show_page() {
    const story_text::Page &current = pages[page];
    body_source = current.body;
    const bool first = page == 0;
    const bool last = page + 1 >= (int)pages.size();
    const bool has_title = draws_title(current.scene);

    picture->set_scene(current.scene);
    portrait->set_face(current.face);

    // A speaker's name is already under their portrait.
    title_label->set_text(current.title);
    title_label->set_visible(!current.title.is_empty() && !has_title
        && story_text::face_for(current.title).is_empty());
    title_label->add_theme_color_override("font_color", TITLE_COLOR);
    title_label->set_horizontal_alignment(current.face.is_empty()
        ? HORIZONTAL_ALIGNMENT_CENTER : HORIZONTAL_ALIGNMENT_LEFT);

    if (hint_label) {
        String hint = "[E]  Continue";
        if (restart_on_dismiss && last) hint = "[E]  Play again";
        else if (current.scene == "title") hint = "[E]  Start        [Shift]  Change time";
        if (!first) hint = String("[Q]  Back        ") + hint;
        hint_label->set_text(hint);
    }

    // A page seen before comes back complete, and makes no sound.
    const bool is_new = page > furthest_page;
    hidden_total = (int)body_source.count("[[");
    hidden_shown = 0;
    reveal_wait = REVEAL_FIRST;
    _render_body();
    typed_total = body_label->get_total_character_count();
    // Below 0 is time to wait before the first letter.
    const bool flashes = current.scene == "flash" && (first || pages[page - 1].scene != current.scene);
    typed = flashes ? -FLASH_WAIT * TYPE_SPEED : 0.0;
    body_label->set_visible_characters(0);
    _update_signal();
    if (!is_new || has_title) _reveal_all();

    if (is_new) {
        furthest_page = page;
        emit_signal("story_page_shown", current.title, current.wave);
    }
}

void StoryCard::_update_signal() {
    const story_text::Page &current = pages[page];
    VoiceSignal signal;
    signal.glitch = Math::max(0.0f, current.wave);
    signal.gaps = story_text::gaps(current.body);
    signal.gaps_filled = hidden_shown;
    picture->set_signal(signal);
}

bool StoryCard::is_revealing() const {
    return open && (typed < typed_total || hidden_shown < hidden_total);
}

void StoryCard::_reveal_all() {
    typed = typed_total;
    body_label->set_visible_characters(-1);
    hidden_shown = hidden_total;
    _render_body();
    _update_signal();
}

void StoryCard::_render_body() {
    // Hidden words keep their space while blank, so nothing moves as they appear.
    const PackedStringArray parts = body_source.split("[[");
    // Beside a portrait, text starts next to it. Otherwise it is centred.
    const bool centred = pages[page].face.is_empty();
    String out = String(centred ? "[center]" : "[left]") + parts[0];
    for (int i = 1; i < (int)parts.size(); i++) {
        const String part = parts[i];
        const int64_t end = part.find("]]");
        const String words = end < 0 ? part : part.substr(0, end);
        if (i <= hidden_shown) {
            out += String("[color=#ffc94d]") + words + String("[/color]");
        } else {
            out += String("[bgcolor=#1b2a36][color=#00000000]") + words + String("[/color][/bgcolor]");
        }
        if (end >= 0) out += part.substr(end + 2);
    }
    body_label->set_text(out + String(centred ? "[/center]" : "[/left]"));
}

void StoryCard::_process(double delta) {
    if (!open) return;

    // On the title, the shift key already does what it does in the game.
    if (picture->get_scene() == "title" && Input::get_singleton()->is_action_just_pressed("shift")) {
        picture->next_era();
        emit_signal("title_shifted");
    }

    if (typed < typed_total) {
        typed += delta * TYPE_SPEED;
        body_label->set_visible_characters(typed < typed_total ? Math::max(0, (int)typed) : -1);
        return;
    }
    if (hidden_shown >= hidden_total) return;
    reveal_wait -= delta;
    if (reveal_wait > 0.0) return;
    reveal_wait = REVEAL_NEXT;
    hidden_shown++;
    _render_body();
    _update_signal();
}

void StoryCard::show_ending(const String &p_text) {
    String text = p_text;
    if (Engine::get_singleton()->has_singleton("TimelineController")) {
        TimelineController *tc = TimelineController::get_singleton();
        if (tc) {
            text += String("\n\nShifts taken: ") + String::num_int64(tc->get_total_shifts());
        }
    }
    show_pages(text, true);
}

void StoryCard::dismiss() {
    if (!open) return;
    emit_signal("page_turned", false);

    // Still appearing: show all of it first, so nothing is missed.
    if (is_revealing()) {
        _reveal_all();
        return;
    }
    // More pages queued: turn the page instead of closing.
    if (page + 1 < (int)pages.size()) {
        page++;
        _show_page();
        return;
    }
    open = false;
    if (root) {
        root->hide();
    }
    emit_signal("card_closed");

    if (restart_on_dismiss) {
        restart_on_dismiss = false;
        // Deferred: we are inside the Player's _process; reloading the scene
        // right now would free the node that is calling us.
        SceneTree *tree = get_tree();
        if (tree) {
            tree->call_deferred("reload_current_scene");
        }
    }
}

void StoryCard::go_back() {
    if (!open || page == 0) return;
    emit_signal("page_turned", true);
    page--;
    _show_page();
}

void StoryCard::close_card() {
    if (!open) return;
    open = false;
    restart_on_dismiss = false;
    if (root) {
        root->hide();
    }
    emit_signal("card_closed");
}

bool StoryCard::is_open() const {
    return open;
}

void StoryCard::set_intro_title(const String &p_text) { intro_title = p_text; }
String StoryCard::get_intro_title() const { return intro_title; }
void StoryCard::set_intro_body(const String &p_text) { intro_body = p_text; }
String StoryCard::get_intro_body() const { return intro_body; }

StoryCard *StoryCard::get_singleton() {
    Engine *engine = Engine::get_singleton();
    if (!engine->has_singleton("StoryCard")) return nullptr;
    return Object::cast_to<StoryCard>(engine->get_singleton("StoryCard"));
}
