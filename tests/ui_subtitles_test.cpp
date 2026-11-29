// A movie's subtitles (port/ui/subtitles.hpp, Lux Antiqua): an SRT file read and asked for a moment's line, on made-up
// lines; and the game's own files, each language with the same times.
#include "subtitles.hpp"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

namespace {

int failures;

void expect(bool good, const char *what, int line) {
    if (!good) {
        std::printf("line %d: %s\n", line, what);
        failures++;
    }
}
#define EXPECT(condition) expect((condition), #condition, __LINE__)

} // namespace

int main() {
    // a byte order mark, Windows' line ends, two lines in a block, blocks that are none
    const std::vector<ui::Subtitle> subtitles = ui::parse_srt(
        "\xEF\xBB\xBF" "1\r\n00:00:01,500 --> 00:00:03,000\r\nfirst\r\nsecond line\r\n\r\n"
        "2\r\nno times\r\n\r\n"
        "3\n00:00:05,000 --> 00:00:04,000\nends before it starts\n\n"
        "4\n00:00:06,000 --> 00:00:07,000\n\n"
        "5\n01:02:03,004 --> 01:02:04,000\nlast, with no empty line after");

    EXPECT(subtitles.size() == 2);
    if (subtitles.size() == 2) {
        EXPECT(subtitles[0].from == 1.5 && subtitles[0].to == 3.0);
        EXPECT(subtitles[0].text == "first\nsecond line");
        EXPECT(subtitles[1].from == 3723.004);
        EXPECT(subtitles[1].text == "last, with no empty line after");

        EXPECT(ui::subtitle_at(subtitles, 1.0) == nullptr);
        EXPECT(ui::subtitle_at(subtitles, 1.5) == &subtitles[0]);
        EXPECT(ui::subtitle_at(subtitles, 2.999) == &subtitles[0]);
        EXPECT(ui::subtitle_at(subtitles, 3.0) == nullptr);
        EXPECT(ui::subtitle_at(subtitles, 3723.5) == &subtitles[1]);
        EXPECT(ui::subtitle_at(subtitles, -1.0) == nullptr);
    }
    EXPECT(ui::parse_srt("").empty());

    // the game's: every language reads, with English's times, in order and never two at once
    std::vector<ui::Subtitle> english;
    for (const char *code : {"en", "fr", "de", "it", "es"}) {
        std::ifstream file(std::string(KF4_SUBTITLES_DIR) + "/opening." + code + ".srt", std::ios::binary);
        const std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        const std::vector<ui::Subtitle> lines = ui::parse_srt(text);
        if (english.empty()) {
            english = lines;
        }
        EXPECT(!lines.empty() && lines.size() == english.size());
        for (size_t i = 0; i < lines.size() && i < english.size(); i++) {
            EXPECT(lines[i].from == english[i].from && lines[i].to == english[i].to);
            EXPECT(i == 0 || lines[i].from >= lines[i - 1].to);
        }
    }

    std::printf("ui_subtitles: %d failure(s)\n", failures);
    return failures != 0;
}
