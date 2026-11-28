// A movie's subtitles (HolyPAL): an SRT file read and asked for the line of a moment. The files are the player's own,
// in the data folder's subtitles/ (opening.<language>.srt); the game carries none.
//
// No SDL and no game here: tests/ui_subtitles_test.cpp builds it alone.
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace ui {

struct Subtitle {
    double from = 0, to = 0; // seconds of the movie's sound
    std::string text;        // its lines, '\n' between them
};

// The subtitles of an SRT file's text, UTF-8, in its order. A block that is not one (no times, no words, an end not
// after its start) is left out.
std::vector<Subtitle> parse_srt(std::string_view srt);

// The subtitle shown at that moment, or nullptr
const Subtitle *subtitle_at(const std::vector<Subtitle> &subtitles, double seconds);

} // namespace ui
