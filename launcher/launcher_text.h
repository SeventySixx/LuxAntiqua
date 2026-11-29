// The launcher in the system's language (Lux Antiqua), the player menu's way (port/ui/translate.hpp): the English in
// the code and the pages is the key, looked up in launcher/res/lang/<code>.json where a text is shown. With no table
// loaded, as in the tests and --build-only, every text is the English itself. tests/launcher_lang_test.cpp finds the
// texts in the sources by these names, so a new one is written as tr("..."), trf("...", ...) or tr_mark("...").
#pragma once

#include <functional>
#include <string>
#include <string_view>

#include "translate.hpp"

namespace launcher {

using ui::tr;

// a text translated later, where it is shown (it is kept in English meanwhile)
constexpr const char *tr_mark(const char *english) {
    return english;
}

// tr(format), its %s and %d filled as printf does
std::string trf(const char *format, ...) __attribute__((format(printf, 1, 2)));

// A page's RML with each of its texts that has a word given to `text`, and what it answers put in its place; tags,
// comments and the <title>, which is not shown, are left as they are
std::string translate_rml(std::string_view rml, const std::function<std::string(const std::string &)> &text);

// the same, into the language in use
std::string translate_rml(std::string_view rml);

} // namespace launcher
