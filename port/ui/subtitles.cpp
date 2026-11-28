// A movie's subtitles (port/ui/subtitles.hpp)
#include "subtitles.hpp"

#include <cstdio>

namespace ui {

namespace {

// The next line of `rest` without its end, taken off it
std::string_view take_line(std::string_view &rest) {
    const size_t end = rest.find('\n');
    std::string_view line = rest.substr(0, end);
    rest.remove_prefix(end == std::string_view::npos ? rest.size() : end + 1);
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) {
        line.remove_suffix(1);
    }
    return line;
}

// "00:01:02,900 --> 00:01:05,100"
bool read_times(std::string_view line, double &from, double &to) {
    int h1 = 0, m1 = 0, s1 = 0, t1 = 0, h2 = 0, m2 = 0, s2 = 0, t2 = 0;
    const std::string text(line);
    if (std::sscanf(text.c_str(), "%d:%d:%d,%d --> %d:%d:%d,%d", &h1, &m1, &s1, &t1, &h2, &m2, &s2, &t2) != 8) {
        return false;
    }
    from = h1 * 3600 + m1 * 60 + s1 + t1 / 1000.0;
    to = h2 * 3600 + m2 * 60 + s2 + t2 / 1000.0;
    return to > from;
}

} // namespace

std::vector<Subtitle> parse_srt(std::string_view srt) {
    std::vector<Subtitle> out;
    if (srt.substr(0, 3) == "\xEF\xBB\xBF") { // (Notepad's byte order mark)
        srt.remove_prefix(3);
    }
    while (!srt.empty()) {
        Subtitle one;
        // a block: its number, its times, its lines, then an empty line
        if (!read_times(take_line(srt), one.from, one.to)) {
            continue; // (the number, an empty line, or a block with no times: on to the next line)
        }
        while (!srt.empty()) {
            const std::string_view line = take_line(srt);
            if (line.empty()) {
                break;
            }
            if (!one.text.empty()) {
                one.text += '\n';
            }
            one.text += line;
        }
        if (!one.text.empty()) {
            out.push_back(std::move(one));
        }
    }
    return out;
}

const Subtitle *subtitle_at(const std::vector<Subtitle> &subtitles, double seconds) {
    for (const Subtitle &one : subtitles) {
        if (seconds >= one.from && seconds < one.to) {
            return &one;
        }
    }
    return nullptr;
}

} // namespace ui
