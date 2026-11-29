// The launcher's translations (Lux Antiqua, ../launcher_text.h): every text of the sources and the pages in every
// language's table, no line of a table unused, and each format's conversions kept. A text of the sources is what is
// written as tr("..."), trf("...", ...) or tr_mark("..."); the pages' are what translate_rml takes from res/*.rml and
// from the disc page's RML in setup_pages.cpp.
#include "launcher_text.h"

#include <algorithm>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

int failures;

void expect(bool good, const std::string &what) {
    if (!good) {
        std::printf("FAIL %s\n", what.c_str());
        failures++;
    }
}

std::string read(const fs::path &path) {
    std::ifstream file(path, std::ios::binary);
    std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}

bool name_part(char c) {
    return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

// the string literals (adjacent ones joined) that open the calls of tr, trf and tr_mark
void source_texts(const std::string &source, std::deque<std::string> &out) {
    for (const std::string name : {"tr(", "trf(", "tr_mark("}) {
        for (std::size_t at = source.find(name); at != std::string::npos; at = source.find(name, at + 1)) {
            if (at > 0 && name_part(source[at - 1]))
                continue;
            std::size_t i = at + name.size();
            std::string text;
            bool any = false;
            for (;;) {
                while (i < source.size() && std::string(" \t\n").find(source[i]) != std::string::npos)
                    i++;
                if (i >= source.size() || source[i] != '"')
                    break;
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
            if (any)
                out.push_back(text);
        }
    }
}

} // namespace

int main() {
    const fs::path root = LAUNCHER_SOURCE_DIR;

    // translate_rml: texts with a word only, not tags, comments or the title; what it answers is escaped
    const std::string made = launcher::translate_rml(
        "<head><title>Kept</title></head><!-- not me --><p class=\"a b\">\n  Play now\n</p><b>720p</b>",
        [](const std::string &english) { return "<" + english + ">"; });
    expect(made == "<head><title>Kept</title></head><!-- not me --><p class=\"a b\">\n  &lt;Play now&gt;\n</p><b>720p</b>",
           "translate_rml: " + made);
    expect(launcher::trf("%s of %d", "two", 3) == "two of 3", "trf without a table");

    std::deque<std::string> texts; // (a deque: its strings stay where they are for the pointers below)
    for (const fs::path &folder : {root, root / "platform"}) {
        for (const fs::directory_entry &entry : fs::directory_iterator(folder)) {
            const std::string extension = entry.path().extension().string();
            // (launcher_text: the functions themselves; linux.cpp is not translated, Lux Antiqua being for Windows)
            if ((extension == ".cpp" || extension == ".h") && entry.path().stem() != "launcher_text" &&
                entry.path().filename() != "linux.cpp")
                source_texts(read(entry.path()), texts);
        }
    }
    const auto collect = [&texts](const std::string &english) {
        texts.push_back(english);
        return english;
    };
    for (const fs::directory_entry &entry : fs::directory_iterator(root / "res")) {
        if (entry.path().extension() == ".rml")
            launcher::translate_rml(read(entry.path()), collect);
    }
    const std::string pages = read(root / "setup_pages.cpp");
    const std::size_t from = pages.find("R\"(");
    const std::size_t to = pages.find(")\";", from);
    expect(from != std::string::npos && to != std::string::npos, "the disc page's RML in setup_pages.cpp");
    if (from != std::string::npos && to != std::string::npos)
        launcher::translate_rml(pages.substr(from + 3, to - from - 3), collect);
    expect(texts.size() > 80, "texts found: " + std::to_string(texts.size()));

    std::vector<const char *> drawn;
    for (const std::string &text : texts)
        drawn.push_back(text.c_str());
    for (const char *code : {"it", "fr", "de", "es"}) {
        const std::string table = read(root / "res" / "lang" / (std::string(code) + ".json"));
        expect(ui::load_translation(code, table), std::string(code) + ".json reads");
        for (const std::string &line : ui::check_translation(code, drawn))
            expect(false, std::string(code) + ": " + line);
    }
    std::printf("launcher_lang: %zu texts, %d failure(s)\n", texts.size(), failures);
    return failures != 0;
}
