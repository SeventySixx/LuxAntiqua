// The launcher in the system's language (launcher_text.h)
#include "launcher_text.h"

#include <cstdarg>
#include <cstdio>

#include "rml_text.h"

namespace launcher {

std::string trf(const char *format, ...) {
    const char *translated = tr(format); // (a table's formats keep the English's conversions: launcher_lang_test)
    va_list args, again;
    va_start(args, format);
    va_copy(again, args);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
    int length = std::vsnprintf(nullptr, 0, translated, args);
    std::string out(length > 0 ? static_cast<std::size_t>(length) : 0, '\0');
    if (length > 0)
        std::vsnprintf(out.data(), out.size() + 1, translated, again);
#pragma GCC diagnostic pop
    va_end(again);
    va_end(args);
    return out;
}

std::string translate_rml(std::string_view rml, const std::function<std::string(const std::string &)> &text) {
    std::string out;
    out.reserve(rml.size());
    std::size_t at = 0;
    bool in_title = false;
    while (at < rml.size()) {
        if (rml[at] == '<') {
            const bool comment = rml.compare(at, 4, "<!--") == 0;
            std::size_t end = rml.find(comment ? "-->" : ">", at);
            end = end == std::string_view::npos ? rml.size() : end + (comment ? 3 : 1);
            const std::string_view tag = rml.substr(at, end - at);
            if (tag.compare(0, 6, "<title") == 0)
                in_title = true;
            else if (tag.compare(0, 7, "</title") == 0)
                in_title = false;
            out += tag;
            at = end;
            continue;
        }
        std::size_t end = rml.find('<', at);
        if (end == std::string_view::npos)
            end = rml.size();
        const std::string_view run = rml.substr(at, end - at);
        const std::size_t first = run.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos || in_title) {
            out += run;
        } else {
            const std::size_t last = run.find_last_not_of(" \t\r\n");
            const std::string english(run.substr(first, last - first + 1));
            const std::string shown = ui::needs_translation(english) ? text(english) : english;
            out += run.substr(0, first);
            out += shown == english ? english : rml_escaped(shown);
            out += run.substr(last + 1);
        }
        at = end;
    }
    return out;
}

std::string translate_rml(std::string_view rml) {
    return translate_rml(rml, [](const std::string &english) { return std::string(tr(english.c_str())); });
}

} // namespace launcher
