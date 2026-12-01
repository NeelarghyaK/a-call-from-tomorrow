#pragma once
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <vector>

// Story text is written as plain text in the scenes and shared by the story
// card and the log display. A line containing only "---" starts a new page.
// A page may begin with any of these lines, in any order:
//   # Title       its title, or the name of whoever is speaking
//   @scene name   the picture behind it (story card only; see StoryScene)
//   @wave 0.6     it is a voice message: shows the sound wave. The number is
//                 how badly it glitches, from 0 (clear) to 1
//   @face name    whose portrait to show: rin, mom, hale, unknown or none.
//                 Not needed for RIN, HALE and UNKNOWN VOICE
namespace godot {
namespace story_text {

// What a page is read on.
enum Look {
    LOOK_BOX,     // the text box
    LOOK_PAPER,   // a note
    LOOK_SCREEN,  // a log on a computer
};

struct Page {
    String title;
    String scene;
    String face;
    float wave = -1.0f;  // below 0: not a voice message
    Look look = LOOK_BOX;
    // Whose handwriting each line of a note is in, separated by commas. The
    // last is used for any lines left over. "print", or none, is not handwritten.
    String writers;
    String body;
};

inline String face_for(const String &title) {
    if (title == "RIN") return "rin";
    if (title == "HALE") return "mom";
    if (title == "UNKNOWN VOICE") return "unknown";
    return String();
}

inline Page parse_page(const String &text) {
    Page page;
    String rest = text;
    bool face_set = false;
    while (rest.begins_with("# ") || rest.begins_with("@")) {
        const int64_t end = rest.find("\n");
        const String line = (end < 0 ? rest : rest.substr(0, end)).strip_edges();
        rest = end < 0 ? String() : rest.substr(end + 1);

        if (line.begins_with("# ")) {
            page.title = line.substr(2);
        } else if (line.begins_with("@scene ")) {
            page.scene = line.substr(7);
        } else if (line.begins_with("@wave ")) {
            page.wave = (float)line.substr(6).to_float();
        } else if (line.begins_with("@face ")) {
            page.face = line.substr(6);
            face_set = true;
        }
    }
    if (!face_set) page.face = face_for(page.title);
    page.body = rest;
    return page;
}

inline std::vector<Page> parse(const String &text) {
    std::vector<Page> pages;
    const PackedStringArray parts = text.replace("\r\n", "\n").split("\n---\n");
    for (int64_t i = 0; i < parts.size(); i++) {
        pages.push_back(parse_page(parts[i]));
    }
    return pages;
}

// Where words are missing from a voice message, as (start, end) pairs from 0
// to 1 along the message. They are its [[hidden words]] or, if it has none,
// each "...". The sound wave breaks up in the same places.
inline PackedVector2Array gaps(const String &body) {
    PackedVector2Array found;
    String plain;
    if (body.find("[[") >= 0) {
        const PackedStringArray parts = body.split("[[");
        plain = parts[0];
        for (int64_t i = 1; i < parts.size(); i++) {
            const String part = parts[i];
            const int64_t end = part.find("]]");
            const String words = end < 0 ? part : part.substr(0, end);
            found.push_back(Vector2(plain.length(), plain.length() + words.length()));
            plain += words;
            if (end >= 0) plain += part.substr(end + 2);
        }
    } else {
        plain = body;
        for (int64_t at = plain.find("..."); at >= 0; at = plain.find("...", at + 3)) {
            // Wider than the dots themselves: they stand for whole words.
            found.push_back(Vector2(at - 2, at + 5));
        }
    }
    const float length = Math::max(1.0f, (float)plain.length());
    for (int64_t i = 0; i < found.size(); i++) {
        const Vector2 g = found[i];
        found[i] = Vector2(Math::max(0.0f, (float)g.x / length), Math::min(1.0f, (float)g.y / length));
    }
    return found;
}

} // namespace story_text
} // namespace godot
