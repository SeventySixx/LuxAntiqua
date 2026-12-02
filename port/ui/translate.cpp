// The player menu in other languages (port/ui/translate.hpp)
#include "translate.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <map>
#include <set>

#include "cJSON.h"
#include "port/tr.h"

namespace ui {

namespace {

using Table = std::map<std::string, std::string, std::less<>>;

// (the tables are only added to, and never freed: tr's answers stay valid)
std::map<std::string, Table, std::less<>> &tables() {
    static std::map<std::string, Table, std::less<>> all;
    return all;
}

// (read by the game's thread and the overlay's for the mods' texts, set by the menu's: the tables themselves are
// never changed once made)
std::atomic<const Table *> in_use{nullptr};
std::atomic<const Table *> mods_in_use{nullptr}; // the table "mods/<code>": the automap's and the stats'

// The codes the interface has a table for (a new language: its file, a line here and in the check)
constexpr std::string_view kTranslated[] = {"it", "fr", "de", "es"};

// The menu's texts outside its catalogue of rows (port/ui/settings_rows.cpp), each drawn through tr()
const char *const kFixed[] = {
    // the key bindings' rows named after the game's actions (Lux Antiqua; controls.c, rows_rml.cpp)
    "Forward / menu up",
    "Back / menu down",
    "Turn left / menu left",
    "Turn right / menu right",
    "Step left / previous page",
    "Step right / next page",
    "Look up",
    "Look down",
    "Attack",
    "Magic",
    "Action / confirm",
    "Menu / back",
    "Shortcut",
    "Pause",
    "Menu up",
    "Menu down",
    "Menu left",
    "Menu right",
    "PS2 button: %s.",
    // the notes of the USA text's import (Lux Antiqua; settings_rows.cpp)
    "Not imported yet.",
    "Imported.",
    "Imported. It takes effect at the next start.",
    "Choose the image of the USA disc.",
    "That disc image cannot be read.",
    "That is not the disc of the USA release (SLUS-20318).",
    "The data folder cannot be written.",
    "The file chooser could not open.",
    // the notes of an optional translation's import (Lux Antiqua; settings_rows.cpp)
    "A translation is imported for this language.",
    "No translation is imported for this language.",
    "Imported: %s. It takes effect at the next start.",
    "Choose the translation's file.",
    "That file is not a translation the game can show.",
    // the line over the window while a setting the game takes at its start only has changed (Lux Antiqua; player_ui.cpp)
    "Restart the game to apply the changes.",
    // the keys' prompts, under the page (player_ui.cpp)
    "Move", "Slot", "Change", "Clear", "Sections", "Close", "Choose", "Pick", "Cancel", "Select",
    "Press a controller button", "Press a key or mouse button",
    // the hint of the menu's keys, and the line of a newer release
    "Settings", "An update is out: Sound & Menu",
    // a row's marks and the help's notes (rows_rml.cpp), a binding's slot waiting
    "command line", "Enter", "This run's value was set on the command line. A change here is kept for the next start.",
    "Changed from the default.", "Press...",
    // the values and notes written with numbers (settings_rows.cpp)
    "%d x %d (resized)", "64 (default)", "Auto (%dx)", "Refresh Rate (%d Hz)", "Unlocked (%.0f FPS)", "Off",
    "Auto (%gx)", "Slot %d: level %d, HP %d/%d", "Slot %d: empty", "Restart the game to use it. Now: %s.",
    "The longer distances are not ready yet: this release draws 1x.",
    "Medium and High are not ready yet: this release draws Low.",
    "asked for: taken once you are in play",
    // over the game while the renderer gets ready (player_ui.cpp)
    "Preparing shaders... %d%%",
    // the quick save history's ages and note (settings_rows.cpp)
    "Just now", "%lld min ago", "%lld h ago", "%lld h %lld min ago", "1 day ago", "%lld days ago",
    "%s%sLevel %d, HP %d/%d. Played %u:%02u:%02u.",
    // the first-start setup: its keys' prompts (player_ui.cpp)
    "Next", "Back",
    // its previews (setup_view.cpp)
    "Shows more at the sides. Menus and messages stay 4:3.", "4:3 with black bars at the sides.",
    "Quick slots off. Equip items from the menu.", "Spell, item and weapon slots, shown larger than in game.",
    "Move and Strafe", "Move and Turn", "Look", "Look Up and Down", "Swap Quick Slots", "Run (Hold)", "Interact",
    "Rebind keys and buttons in F1 > Key Bindings.",
    // the emulators' saves it imports (emulator_saves.cpp)
    "Save %d, Level %d",
    "Imports save %d from %s: level %d, %s played. Goes into an empty slot; never replaces a Lux Antiqua save.",
    "Imported to slot %d", "Already in slot %d", "Import to slot %d", "No free slot", "No file chooser",
    "Already listed", "Cannot read the file", "Not a PS2 memory card", "No King's Field IV saves", "Saves damaged",
    "1 save found", "%d saves found",
};

} // namespace

std::string_view ui_language_code(LanguageSetting setting, bool command_line, std::string_view game,
                                  std::string_view system) {
    std::string_view wanted;
    if (command_line) {
        wanted = game;
    } else {
        switch (setting) {
        case LanguageSetting::automatic: wanted = system; break;
        case LanguageSetting::english: wanted = "en"; break;
        case LanguageSetting::french: wanted = "fr"; break;
        case LanguageSetting::german: wanted = "de"; break;
        case LanguageSetting::italian: wanted = "it"; break;
        case LanguageSetting::spanish: wanted = "es"; break;
        case LanguageSetting::ask: wanted = game.empty() ? system : game; break;
        }
    }
    return has_translation(wanted) ? wanted : std::string_view("en");
}

bool has_translation(std::string_view code) {
    return std::find(std::begin(kTranslated), std::end(kTranslated), code) != std::end(kTranslated);
}

bool load_translation(std::string_view code, std::string_view json) {
    cJSON *document = cJSON_ParseWithLength(json.data(), json.size());
    Table table;
    bool good = cJSON_IsObject(document);
    if (good) {
        for (const cJSON *line = document->child; line != nullptr; line = line->next) {
            if (!cJSON_IsString(line) || !table.emplace(line->string, line->valuestring).second) {
                good = false; // (not a string, or the same English twice)
                break;
            }
        }
    }
    cJSON_Delete(document);
    if (!good) {
        return false;
    }
    tables().emplace(std::string(code), std::move(table));
    return true;
}

void use_translation(std::string_view code) {
    const auto table = [](std::string_view name) -> const Table * {
        auto found = tables().find(name);
        return found == tables().end() ? nullptr : &found->second;
    };
    in_use = table(code);
    mods_in_use = table("mods/" + std::string(code));
}

namespace {
const char *looked_up(const Table *table, std::string_view key) {
    if (table == nullptr) {
        return nullptr;
    }
    auto found = table->find(key);
    return found == table->end() ? nullptr : found->second.c_str();
}
} // namespace

const char *tr(const char *english) {
    if (english == nullptr) {
        return english;
    }
    const char *found = looked_up(in_use, english);
    return found != nullptr ? found : english;
}

bool needs_translation(std::string_view english) {
    int letters = 0;
    for (size_t i = 0; i < english.size(); i++) {
        if (english[i] == '%') { // (a conversion's letters are no word)
            while (i + 1 < english.size() && std::isalpha(static_cast<unsigned char>(english[i + 1])) == 0 &&
                   english[i + 1] != ' ') {
                i++;
            }
            i++;
            letters = 0;
            continue;
        }
        letters = std::isalpha(static_cast<unsigned char>(english[i])) != 0 ? letters + 1 : 0;
        if (letters >= 2) {
            return true;
        }
    }
    return false;
}

namespace {
// how many "%%" a text has, when it is a format: one lost would print rubbish
size_t percent_signs(std::string_view text) {
    size_t count = 0;
    for (size_t at = text.find("%%"); at != std::string_view::npos; at = text.find("%%", at + 2)) {
        count++;
    }
    return count;
}
} // namespace

std::string format_conversions(std::string_view text) {
    std::string out;
    for (size_t i = 0; i + 1 < text.size(); i++) {
        if (text[i] != '%') {
            continue;
        }
        size_t at = i + 1;
        if (text[at] == '%') {
            i = at;
            continue;
        }
        while (at < text.size() && std::string_view("-+#0123456789.l").find(text[at]) != std::string_view::npos) {
            at++;
        }
        if (at < text.size() && std::string_view("diouxXfFeEgGcsp").find(text[at]) != std::string_view::npos) {
            out += text.substr(i, at - i + 1);
            i = at;
        }
    }
    return out;
}

std::vector<const char *> fixed_texts() {
    return {std::begin(kFixed), std::end(kFixed)};
}

std::vector<std::string> check_translation(std::string_view code, const std::vector<const char *> &drawn) {
    std::vector<std::string> wrong;
    auto found = tables().find(code);
    if (found == tables().end()) {
        wrong.push_back("no table for " + std::string(code));
        return wrong;
    }
    const Table &table = found->second;
    std::set<std::string_view> used;
    for (const char *english : drawn) {
        if (english == nullptr || !used.insert(english).second) {
            continue;
        }
        if (needs_translation(english) && table.find(std::string_view(english)) == table.end()) {
            wrong.push_back("missing: " + std::string(english));
        }
    }
    for (const auto &[english, translated] : table) {
        if (used.find(english) == used.end()) {
            wrong.push_back("not used: " + english);
        }
        if (translated.empty()) {
            wrong.push_back("empty: " + english);
        } else if (format_conversions(english) != format_conversions(translated) ||
                   percent_signs(english) != percent_signs(translated)) { // (a "%%" of a format is one too)
            wrong.push_back("not the same format conversions: " + english);
        }
    }
    return wrong;
}

} // namespace ui

// ---- For the mods' C and C++ (port/include/port/tr.h) ---------------------------------------------------------------
extern "C" const char *port_tr(const char *english) {
    if (english == nullptr || *english == 0) {
        return english;
    }
    const char *found = ui::looked_up(ui::mods_in_use, english);
    return found != nullptr ? found : ui::tr(english);
}

extern "C" const char *port_trc(const char *context, const char *english) {
    const char *found = ui::looked_up(ui::mods_in_use, std::string(context) + "|" + english);
    return found != nullptr ? found : english;
}
