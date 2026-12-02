// The automap's and the extended stats' translations (Lux Antiqua, port/include/port/tr.h): every text of their sources
// in every language's table (port/ui/res/lang/mods/<code>.json), no line of a table unused, and each format's
// conversions kept. A text is what is written as port_tr("..."), PORT_TR_MARK("..."), port_trc("context", "...") or
// PORT_TRC_MARK("context", "..."); the last two are looked up as "context|text".
#include "translate.hpp"

#include <algorithm>
#include <cstdio>
#include <deque>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {

int failures;

void expect(bool good, const std::string &what) {
    if (!good) {
        std::string one = what; // (one line each: a text's own lines shown as \n)
        for (std::size_t at; (at = one.find('\n')) != std::string::npos;)
            one.replace(at, 1, "\\n");
        std::printf("FAIL %s\n", one.c_str());
        failures++;
    }
}

std::string read(const std::string &path) {
    std::ifstream file(path, std::ios::binary);
    std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}

// the adjacent string literals at source[i], joined; false when there is none
bool literal(const std::string &source, std::size_t &i, std::string &text) {
    bool any = false;
    text.clear();
    for (;;) {
        while (i < source.size() && std::string(" \t\n").find(source[i]) != std::string::npos)
            i++;
        if (i >= source.size() || source[i] != '"')
            return any;
        for (i++; i < source.size() && source[i] != '"'; i++) {
            if (source[i] == '\\' && i + 1 < source.size()) {
                i++;
                text += source[i] == 'n' ? '\n' : source[i];
            } else {
                text += source[i];
            }
        }
        i++;
        any = true;
    }
}

void source_texts(const std::string &source, std::deque<std::string> &out) {
    for (const std::string name : {"port_tr(", "PORT_TR_MARK(", "port_trc(", "PORT_TRC_MARK("}) {
        const bool with_context = name == "port_trc(" || name == "PORT_TRC_MARK(";
        for (std::size_t at = source.find(name); at != std::string::npos; at = source.find(name, at + 1)) {
            std::size_t i = at + name.size();
            std::string first, second;
            if (!literal(source, i, first))
                continue; // (a text held in a variable: its table is marked where it is written)
            if (!with_context) {
                out.push_back(first);
                continue;
            }
            while (i < source.size() && std::string(" \t\n,").find(source[i]) != std::string::npos)
                i++;
            if (literal(source, i, second))
                out.push_back(first + "|" + second);
        }
    }
}

} // namespace

int main() {
    const std::string root = SOURCE_DIR;
    std::deque<std::string> texts; // (a deque: its strings stay where they are for the pointers below)
    for (const char *file : {"game/stats.c", "game/automap.c", "game/automap_guide.c",
                             "game/interact_prompt.c", "game/hands_put.c", "port/overlay/stats_menus.cpp",
                             "port/overlay/stats_panel.cpp", "port/overlay/stats_timers.cpp",
                             "port/overlay/automap_view.cpp"}) {
        const std::string source = read(root + "/" + file);
        expect(!source.empty(), std::string(file) + " reads");
        source_texts(source, texts);
    }
    expect(texts.size() > 250, "texts found: " + std::to_string(texts.size()));
    std::vector<const char *> drawn;
    for (const std::string &text : texts)
        drawn.push_back(text.c_str());
    for (const char *code : {"it", "fr", "de", "es"}) {
        const std::string name = std::string("mods/") + code;
        expect(ui::load_translation(name, read(root + "/port/ui/res/lang/" + name + ".json")), name + ".json reads");
        for (const std::string &line : ui::check_translation(name, drawn))
            expect(false, name + ": " + line);
    }
    std::printf("mods_lang: %zu texts, %d failure(s)\n", texts.size(), failures);
    return failures != 0;
}
