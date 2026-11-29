/* port/include/port/translation_file.h */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#include "cJSON.h"
#include "port/game_text.h"
#include "port/translation_file.h"

#define NEW_LINE 0x8000
#define MOST_BYTES 0x1000000

static const char *const codes[TRANSLATION_LANGUAGES] = {"en", "fr", "de", "it", "es"};
static const char *const names[TRANSLATION_LANGUAGES] = {"English", "Fran\xC3\xA7" "ais", "Deutsch", "Italiano",
                                                         "Espa\xC3\xB1" "ol"};

const char *translation_language_code(int language) {
    return language >= 0 && language < TRANSLATION_LANGUAGES ? codes[language] : "";
}

const char *translation_language_name(int language) {
    return language >= 0 && language < TRANSLATION_LANGUAGES ? names[language] : "";
}

/* the UTF-8 text as the game's codes, ended: their number with the end, or 0 with the character that has none (0: too
   long) */
static int encode(const char *text, uint16_t *out, int room, unsigned *unknown) {
    const unsigned char *p = (const unsigned char *)text;
    int n = 0;

    while (*p != 0) {
        unsigned c = *p, code;

        if (n + 1 >= room) {
            *unknown = 0;
            return 0;
        }
        if (c == '{' && strlen((const char *)p) >= 6 && p[5] == '}') {
            char digits[5];
            char *end;

            memcpy(digits, p + 1, 4);
            digits[4] = 0;
            code = (unsigned)strtoul(digits, &end, 16);
            if (*end == 0 && code != TRANSLATION_TEXT_END) {
                out[n++] = (uint16_t)code;
                p += 6;
                continue;
            }
        }
        if (c == '\n') {
            out[n++] = NEW_LINE;
            p++;
            continue;
        }
        if (c >= 0xC0 && c < 0xE0 && (p[1] & 0xC0) == 0x80) {
            c = (c & 0x1F) << 6 | (p[1] & 0x3F);
            p += 2;
        } else {
            p++;
        }
        code = port_game_text_code(c);
        if (code == 0) {
            *unknown = c;
            return 0;
        }
        out[n++] = (uint16_t)code;
    }
    out[n++] = TRANSLATION_TEXT_END;
    return n;
}

/* The menus' font (as the executable's words use it): digits, a few signs, a to z, A to Z, a space, and the accented
   small letters in the dialogue font's order */
uint16_t translation_menu_code(unsigned c) {
    static const uint8_t accented[] = {0xE1, 0xE0, 0xE4, 0xE2, 0xE7, 0xE9, 0xE8, 0xEB, 0xEA, 0xED, 0xEC,
                                       0xEF, 0xEE, 0xF1, 0xF3, 0xF2, 0xF6, 0xF4, 0xFA, 0xF9, 0xFC, 0xFB}; /* from 0xB1 */
    static const struct {
        unsigned character;
        uint16_t code;
    } signs[] = {{'(', 0x0A}, {')', 0x0B}, {'.', 0x0D}, {'-', 0x12}, {'!', 0xEC}, {'?', 0xED},
                 {'/', 0xF3},  {'\'', 0xFC}, {' ', 0x48},
                 /* the only capitals with a mark the menus' font was given, and Spanish's turned exclamation mark */
                 {0xC4, 0x9D}, {0xC9, 0xA0}, {0xDC, 0xAF}, {0xA1, 0xE3}};
    size_t i;

    if (c >= '0' && c <= '9') {
        return (uint16_t)(c - '0');
    }
    if (c >= 'a' && c <= 'z') {
        return (uint16_t)(0x14 + c - 'a');
    }
    if (c >= 'A' && c <= 'Z') {
        return (uint16_t)(0x2E + c - 'A');
    }
    for (i = 0; i < sizeof(accented); i++) {
        if (c == accented[i]) {
            return (uint16_t)(0xB1 + i);
        }
    }
    for (i = 0; i < sizeof(signs) / sizeof(signs[0]); i++) {
        if (c == signs[i].character) {
            return signs[i].code;
        }
    }
    return TRANSLATION_TEXT_END;
}

/* a menu word as the menus' font's codes, ended ({XXXX}: a code as it is): their number with the end, 0 as encode */
static int encode_word(const char *text, uint16_t *out, int room, unsigned *unknown) {
    const unsigned char *p = (const unsigned char *)text;
    int n = 0;

    while (*p != 0) {
        unsigned c = *p;
        uint16_t code;

        if (n + 1 >= room) {
            *unknown = 0;
            return 0;
        }
        if (c == '{' && strlen((const char *)p) >= 6 && p[5] == '}') {
            char digits[5];
            char *end;
            unsigned long value;

            memcpy(digits, p + 1, 4);
            digits[4] = 0;
            value = strtoul(digits, &end, 16);
            if (*end == 0 && value < 0x800) { /* (past the pages of the menus' font) */
                out[n++] = (uint16_t)value;
                p += 6;
                continue;
            }
        }
        if (c >= 0xC0 && c < 0xE0 && (p[1] & 0xC0) == 0x80) {
            c = (c & 0x1F) << 6 | (p[1] & 0x3F);
            p += 2;
        } else {
            p++;
        }
        code = translation_menu_code(c);
        if (code == TRANSLATION_TEXT_END) {
            *unknown = c;
            return 0;
        }
        out[n++] = code;
    }
    if (n == 0) {
        *unknown = 0;
        return 0;
    }
    out[n++] = TRANSLATION_TEXT_END;
    return n;
}

/* a drawn word as Latin-1: 1, or 0 when it is empty, too long or has a character past Latin-1 */
static int latin1(const char *text, char *out, size_t room) {
    const unsigned char *p = (const unsigned char *)text;
    size_t n = 0;

    while (*p != 0) {
        unsigned c = *p;

        if (c >= 0xC0 && c < 0xE0 && (p[1] & 0xC0) == 0x80) {
            c = (c & 0x1F) << 6 | (p[1] & 0x3F);
            p += 2;
        } else {
            p++;
        }
        if (c < 0x20 || c > 0xFF || (c >= 0x7F && c < 0xA0) || n + 1 >= room) {
            return 0;
        }
        out[n++] = (char)c;
    }
    out[n] = 0;
    return n != 0;
}

static int base64_value(unsigned c) {
    if (c >= 'A' && c <= 'Z') {
        return (int)(c - 'A');
    }
    if (c >= 'a' && c <= 'z') {
        return (int)(c - 'a') + 26;
    }
    if (c >= '0' && c <= '9') {
        return (int)(c - '0') + 52;
    }
    return c == '+' ? 62 : c == '/' ? 63 : -1;
}

/* exactly `bytes` bytes from the base64 text into `out`: 1, or 0 */
static int from_base64(const char *text, uint8_t *out, size_t bytes) {
    uint32_t held = 0;
    int bits = 0;
    size_t n = 0;

    for (; *text != 0 && *text != '='; text++) {
        int v = base64_value((unsigned char)*text);

        if (v < 0) {
            return 0;
        }
        held = held << 6 | (uint32_t)v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            if (n >= bytes) {
                return 0;
            }
            out[n++] = (uint8_t)(held >> bits);
        }
    }
    return n == bytes;
}

static char *read_bytes(const char *path, size_t *size) {
    FILE *file = fopen(path, "rb");
    long bytes;
    char *data = NULL;

    if (file == NULL) {
        return NULL;
    }
    bytes = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : -1;
    if (bytes > 0 && bytes < MOST_BYTES && fseek(file, 0, SEEK_SET) == 0 && (data = malloc((size_t)bytes + 1)) != NULL) {
        if (fread(data, 1, (size_t)bytes, file) != (size_t)bytes) {
            free(data);
            data = NULL;
        } else {
            data[bytes] = 0;
            *size = (size_t)bytes;
        }
    }
    fclose(file);
    return data;
}

static int number_below(const char *key, int limit) {
    char *end;
    long value = strtol(key, &end, 10);

    return *key != 0 && *end == 0 && value >= 0 && value < limit ? (int)value : -1;
}

void translation_file_free(TranslationFile *file) {
    int i;

    if (file == NULL) {
        return;
    }
    for (i = 0; i < file->message_count; i++) {
        free(file->messages[i].codes);
    }
    free(file->messages);
    for (i = 0; i < file->sign_count; i++) {
        free(file->signs[i].pixels);
    }
    free(file);
}

/* the "messages" object into `file`: 0 with the reason */
static int take_messages(TranslationFile *file, const cJSON *list, char *why, size_t why_size) {
    const cJSON *entry;
    uint16_t text[TRANSLATION_TEXT_CODES];

    file->messages = calloc((size_t)cJSON_GetArraySize(list) + 1, sizeof(TranslationMessage));
    if (file->messages == NULL) {
        snprintf(why, why_size, "out of memory");
        return 0;
    }
    for (entry = list != NULL ? list->child : NULL; entry != NULL; entry = entry->next) {
        TranslationMessage *m = &file->messages[file->message_count];
        unsigned unknown = 0;

        /* (a message's id is the table's entry less one: the last entry is the last id's) */
        m->id = number_below(entry->string, TRANSLATION_MESSAGE_IDS - 1);
        m->count = m->id >= 0 && cJSON_IsString(entry)
                       ? encode(entry->valuestring, text, TRANSLATION_TEXT_CODES, &unknown)
                       : 0;
        if (m->count == 0 || (m->codes = malloc((size_t)m->count * 2)) == NULL) {
            snprintf(why, why_size, "message %.16s: not a text the game can show (character U+%04X)", entry->string,
                     unknown);
            return 0;
        }
        memcpy(m->codes, text, (size_t)m->count * 2);
        file->message_count++;
    }
    return 1;
}

/* an object of names by record: 0 with the reason */
static int take_names(const cJSON *list, const char *kind, int count, uint16_t (*out)[TRANSLATION_NAME_CODES],
                      unsigned char *named, char *why, size_t why_size) {
    const cJSON *entry;
    uint16_t text[TRANSLATION_NAME_CODES];

    for (entry = list != NULL ? list->child : NULL; entry != NULL; entry = entry->next) {
        unsigned unknown = 0;
        int id = number_below(entry->string, count), n, i;

        n = id >= 0 && cJSON_IsString(entry) ? encode(entry->valuestring, text, TRANSLATION_NAME_CODES, &unknown) : 0;
        if (n == 0) {
            snprintf(why, why_size, "%s %.16s: not a name the game can show (character U+%04X, at most %d)", kind,
                     entry->string, unknown, TRANSLATION_NAME_CODES - 1);
            return 0;
        }
        for (i = 0; i < TRANSLATION_NAME_CODES; i++) {
            out[id][i] = i < n ? text[i] : TRANSLATION_TEXT_END;
        }
        named[id] = 1;
    }
    return 1;
}

/* "words" and "materials": 0 with the reason */
static int take_menu_texts(TranslationFile *file, const cJSON *document, char *why, size_t why_size) {
    const cJSON *list, *entry;
    uint16_t text[TRANSLATION_WORD_CODES];
    int i;

    for (i = 0; i < TRANSLATION_WORDS; i++) {
        file->words[i][0] = TRANSLATION_TEXT_END;
    }
    for (i = 0; i < TRANSLATION_MATERIALS; i++) {
        file->materials[i][0] = TRANSLATION_TEXT_END;
    }
    list = cJSON_GetObjectItemCaseSensitive(document, "words");
    for (entry = list != NULL ? list->child : NULL; entry != NULL; entry = entry->next) {
        unsigned unknown = 0;
        int id = number_below(entry->string, TRANSLATION_WORDS), n;

        n = id >= 0 && cJSON_IsString(entry)
                ? encode_word(entry->valuestring, text, TRANSLATION_WORD_CODES, &unknown)
                : 0;
        if (n == 0) {
            snprintf(why, why_size, "word %.16s: not one the menus can show (character U+%04X)", entry->string, unknown);
            return 0;
        }
        memcpy(file->words[id], text, (size_t)n * 2);
    }
    list = cJSON_GetObjectItemCaseSensitive(document, "materials");
    for (entry = list != NULL ? list->child : NULL; entry != NULL; entry = entry->next) {
        unsigned unknown = 0;
        int id = number_below(entry->string, TRANSLATION_MATERIALS), n;

        n = id >= 0 && cJSON_IsString(entry)
                ? encode(entry->valuestring, text, TRANSLATION_MATERIAL_CODES, &unknown)
                : 0;
        if (n < 2) {
            snprintf(why, why_size, "material %.16s: not a name the game can show (character U+%04X)", entry->string,
                     unknown);
            return 0;
        }
        memcpy(file->materials[id], text, (size_t)n * 2);
    }
    return 1;
}

/* "pictures" and "signs": 0 with the reason */
static int take_drawn(TranslationFile *file, const cJSON *document, char *why, size_t why_size) {
    const cJSON *list, *entry;

    list = cJSON_GetObjectItemCaseSensitive(document, "pictures");
    for (entry = list != NULL ? list->child : NULL; entry != NULL; entry = entry->next) {
        TranslationPicture *p;

        if (file->picture_count >= TRANSLATION_PICTURES) {
            snprintf(why, why_size, "too many pictures' words");
            return 0;
        }
        p = &file->pictures[file->picture_count];
        if (!cJSON_IsString(entry) || !latin1(entry->string, p->disc, sizeof(p->disc)) ||
            !latin1(entry->valuestring, p->word, sizeof(p->word))) {
            snprintf(why, why_size, "picture %.16s: not a word that can be drawn", entry->string);
            return 0;
        }
        file->picture_count++;
    }
    list = cJSON_GetObjectItemCaseSensitive(document, "signs");
    for (entry = list != NULL ? list->child : NULL; entry != NULL; entry = entry->next) {
        int number = number_below(entry->string, 10000);
        size_t length = cJSON_IsString(entry) ? strlen(entry->valuestring) : 0;
        TranslationSign *sign;
        uint32_t bytes;

        if (file->sign_count >= TRANSLATION_SIGNS) {
            snprintf(why, why_size, "too many signs");
            return 0;
        }
        sign = &file->signs[file->sign_count];
        bytes = length > (TRANSLATION_SIGN_BYTES * 3 / 2) ? 2 * TRANSLATION_SIGN_BYTES : TRANSLATION_SIGN_BYTES;
        sign->pixels = number >= 0 && length != 0 ? malloc(bytes) : NULL;
        if (sign->pixels == NULL || !from_base64(entry->valuestring, sign->pixels, bytes)) {
            free(sign->pixels);
            sign->pixels = NULL;
            snprintf(why, why_size, "sign %.16s: not a sign's pixels", entry->string);
            return 0;
        }
        sign->number = number;
        sign->bytes = bytes;
        file->sign_count++;
    }
    return 1;
}

TranslationFile *translation_file_read(const char *path, char *why, size_t why_size) {
    size_t size = 0;
    char *data = read_bytes(path, &size);
    cJSON *document = data != NULL ? cJSON_Parse(data) : NULL;
    const cJSON *code = cJSON_GetObjectItemCaseSensitive(document, "language");
    TranslationFile *file = NULL;
    int language = -1, i, ok = 0;

    free(data);
    for (i = 0; cJSON_IsString(code) && i < TRANSLATION_LANGUAGES; i++) {
        if (strcmp(code->valuestring, codes[i]) == 0) {
            language = i;
        }
    }
    if (language < 0) {
        snprintf(why, why_size, "it is not a translation's JSON with a \"language\"");
    } else if ((file = calloc(1, sizeof(*file))) == NULL) {
        snprintf(why, why_size, "out of memory");
    } else {
        file->language = language;
        ok = take_messages(file, cJSON_GetObjectItemCaseSensitive(document, "messages"), why, why_size) &&
             take_names(cJSON_GetObjectItemCaseSensitive(document, "items"), "item", TRANSLATION_ITEMS,
                        file->item_names, file->item_named, why, why_size) &&
             take_names(cJSON_GetObjectItemCaseSensitive(document, "spells"), "spell", TRANSLATION_SPELLS,
                        file->spell_names, file->spell_named, why, why_size) &&
             take_menu_texts(file, document, why, why_size) && take_drawn(file, document, why, why_size);
        if (ok && file->message_count == 0) {
            snprintf(why, why_size, "it has no messages");
            ok = 0;
        }
    }
    cJSON_Delete(document);
    if (!ok) {
        translation_file_free(file);
        return NULL;
    }
    return file;
}

int translation_path(const char *data_folder, int language, char *out, size_t size) {
    int n;

    if (language < 0 || language >= TRANSLATION_LANGUAGES) {
        return 0;
    }
    n = snprintf(out, size, "%s/%s/%s.json", data_folder, TRANSLATION_FOLDER, codes[language]);
    return n > 0 && (size_t)n < size;
}

static void make_folder(const char *path) {
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0777);
#endif
}

/* `from` put in `to`'s place */
static int replace_file(const char *from, const char *to) {
#ifdef _WIN32
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(from, to) == 0;
#endif
}

TranslationImport translation_import(const char *path, const char *data_folder, int *language) {
    char why[200], folder[1024], to[1024], part[1040];
    TranslationFile *file = translation_file_read(path, why, sizeof(why));
    size_t size = 0;
    char *data;
    FILE *out;
    int found, n, ok;

    if (file == NULL) {
        fprintf(stderr, "[translation] %s: %s\n", path, why);
        return TRANSLATION_NOT_ONE;
    }
    found = file->language;
    translation_file_free(file);
    n = snprintf(folder, sizeof(folder), "%s/%s", data_folder, TRANSLATION_FOLDER);
    if (n < 0 || (size_t)n >= sizeof(folder) || !translation_path(data_folder, found, to, sizeof(to))) {
        return TRANSLATION_CANNOT_WRITE;
    }
    /* read whole before anything is written: the file given may be the one already in place */
    data = read_bytes(path, &size);
    if (data == NULL) {
        return TRANSLATION_NOT_ONE;
    }
    make_folder(data_folder);
    make_folder(folder);
    snprintf(part, sizeof(part), "%s.part", to);
    out = fopen(part, "wb");
    ok = out != NULL && fwrite(data, 1, size, out) == size;
    if (out != NULL && fclose(out) != 0) {
        ok = 0;
    }
    free(data);
    if (!ok || !replace_file(part, to)) {
        remove(part);
        return TRANSLATION_CANNOT_WRITE;
    }
    if (language != NULL) {
        *language = found;
    }
    return TRANSLATION_IMPORTED;
}

unsigned translation_imported_languages(const char *data_folder) {
    unsigned found = 0;
    char path[1024];
    int i;

    for (i = 0; i < TRANSLATION_LANGUAGES; i++) {
        FILE *file = translation_path(data_folder, i, path, sizeof(path)) ? fopen(path, "rb") : NULL;

        if (file != NULL) {
            found |= 1u << i;
            fclose(file);
        }
    }
    return found;
}
