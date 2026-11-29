// The player menu in other languages (Lux Antiqua). The English text in the code is the key: it is looked up in the
// language's table (port/ui/res/lang/<code>.json, an object of "English": "translation") only where it is drawn,
// so the code keeps Holyland's words and a text without a translation shows in English. A text kept in English on
// purpose (a technical term) is listed with itself, so that kf4 --check-translations can tell it from a missing one.
//
// No SDL and no settings here: tests/ui_translate_test.cpp builds it alone.
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace ui {

// The "language" setting, the game's and the interface's (PortSettings.language, the same numbers as
// port/settings.h's PORT_LANGUAGE_SETTING_)
enum class LanguageSetting { automatic, english, french, german, italian, spanish, ask };

// The code of the language to show the interface in ("en", "it", "fr", "de", "es"). A language set shows at once, whatever the game is in
// until it starts again; automatic is the system's (`system`: "it", "fr" ... or empty); ask is the game's once the
// player has chosen it (`game`, empty before), else the system's. A run with --language (`command_line`) shows the
// game's. A language the interface has no table for shows in English.
std::string_view ui_language_code(LanguageSetting setting, bool command_line, std::string_view game,
                                  std::string_view system);

// Whether the interface has a table for a code ("en" needs none: false)
bool has_translation(std::string_view code);

// A language's table, parsed from its file's text; false, and no table, when it is not an object of strings
bool load_translation(std::string_view code, std::string_view json);

// The language tr() answers in from now on; "en" (or one with no table loaded) for the English itself
void use_translation(std::string_view code);

// The text in the language in use, or the text itself. The answer stays valid as long as the tables do (the run).
const char *tr(const char *english);

// ---- Checking a table (kf4 --check-translations, the tests) ----------------------------------------------------------
// Whether a text needs a line in the tables: it has a word, two letters or more in a row ("720p" and "2x" do not)
bool needs_translation(std::string_view english);
// A format's conversions in order ("%d", "%.0f", "%s"; not "%%"), which a translation must keep. The space flag is not
// read, so that "50% of" in a help is no conversion
std::string format_conversions(std::string_view text);
// The texts the menu draws that are not in its catalogue of rows (the keys' prompts, the formats of values)
std::vector<const char *> fixed_texts();
// What is wrong with the table of `code`, a line each: a text of `drawn` that needs one and has none, a line of the
// table no text of `drawn` uses, a translation that is empty or does not keep its format's conversions
std::vector<std::string> check_translation(std::string_view code, const std::vector<const char *> &drawn);

} // namespace ui
