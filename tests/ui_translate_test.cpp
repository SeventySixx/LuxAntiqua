// The player menu's translations (port/ui/translate.hpp, Lux Antiqua): the language chosen, a table read and looked up,
// and what the check finds. The real tables are checked against the real menu by kf4 --check-translations.
#include "translate.hpp"

#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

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
    using ui::LanguageSetting;

    // a language set shows whatever the game is in; automatic is the system's; ask follows the game once it is
    // chosen; --language follows the game; English for one with no table
    EXPECT(ui::ui_language_code(LanguageSetting::italian, false, "de", "de") == "it");
    EXPECT(ui::ui_language_code(LanguageSetting::english, false, "it", "it") == "en");
    EXPECT(ui::ui_language_code(LanguageSetting::french, false, "it", "it") == "fr");
    EXPECT(ui::ui_language_code(LanguageSetting::german, false, "it", "it") == "de");
    EXPECT(ui::ui_language_code(LanguageSetting::spanish, false, "", "") == "es");
    EXPECT(ui::ui_language_code(LanguageSetting::automatic, false, "de", "it") == "it");
    EXPECT(ui::ui_language_code(LanguageSetting::automatic, false, "", "fr") == "fr");
    EXPECT(ui::ui_language_code(LanguageSetting::automatic, false, "", "pt") == "en");
    EXPECT(ui::ui_language_code(LanguageSetting::automatic, false, "", "") == "en");
    EXPECT(ui::ui_language_code(LanguageSetting::ask, false, "it", "en") == "it");
    EXPECT(ui::ui_language_code(LanguageSetting::ask, false, "", "it") == "it");
    EXPECT(ui::ui_language_code(LanguageSetting::ask, false, "en", "it") == "en");
    EXPECT(ui::ui_language_code(LanguageSetting::english, true, "it", "en") == "it");
    EXPECT(ui::ui_language_code(LanguageSetting::italian, true, "de", "it") == "de");
    EXPECT(ui::ui_language_code(LanguageSetting::italian, true, "", "it") == "en");

    // a table that is not an object of strings, or has an English text twice, is not taken
    EXPECT(!ui::load_translation("xx", "["));
    EXPECT(!ui::load_translation("xx", "[\"a\"]"));
    EXPECT(!ui::load_translation("xx", "{\"Move\": 1}"));
    EXPECT(!ui::load_translation("xx", "{\"Move\": \"a\", \"Move\": \"b\"}"));

    const std::string_view table = "{\"Move\": \"Sposta\", \"Slot %d\": \"Casella %d\", \"Off\": \"Off\","
                                   " \"Two\\nlines\": \"Due\\nrighe\", \"Gone\": \"Andato\", \"At %d\": \"A %s\","
                                   " \"Empty\": \"\"}";
    EXPECT(ui::load_translation("it", table));

    // before a language is in use, and for a text with no line, the English itself
    const char *move = "Move";
    EXPECT(ui::tr(move) == move);
    ui::use_translation("it");
    EXPECT(std::string_view(ui::tr(move)) == "Sposta");
    EXPECT(std::string_view(ui::tr("Two\nlines")) == "Due\nrighe");
    const char *unknown = "Unknown";
    EXPECT(ui::tr(unknown) == unknown);
    EXPECT(ui::tr(nullptr) == nullptr);
    ui::use_translation("en");
    EXPECT(ui::tr(move) == move);

    EXPECT(ui::needs_translation("Move"));
    EXPECT(ui::needs_translation("%.0f FPS"));
    EXPECT(!ui::needs_translation(""));
    EXPECT(!ui::needs_translation("720p"));
    EXPECT(!ui::needs_translation("%d x %d"));
    EXPECT(!ui::needs_translation("%.2fx"));
    EXPECT(!ui::needs_translation("%d%%"));

    EXPECT(ui::format_conversions("Slot %d: HP %d/%d, %s") == "%d%d%d%s");
    EXPECT(ui::format_conversions("%.0f FPS, 100%%") == "%.0f");
    EXPECT(ui::format_conversions("50% off") == "");

    // missing, not used, empty, and a format not kept
    const std::vector<const char *> drawn = {"Move", "Slot %d", "Off", "Two\nlines", "At %d", "Empty", "New", "2x"};
    const std::vector<std::string> wrong = ui::check_translation("it", drawn);
    const std::vector<std::string> expected = {"missing: New", "not the same format conversions: At %d", "empty: Empty",
                                               "not used: Gone"};
    EXPECT(wrong.size() == expected.size());
    for (const std::string &line : expected) {
        bool found = false;
        for (const std::string &one : wrong) {
            found = found || one == line;
        }
        expect(found, line.c_str(), __LINE__);
    }

    std::printf("ui_translate: %d failure(s)\n", failures);
    return failures != 0;
}
