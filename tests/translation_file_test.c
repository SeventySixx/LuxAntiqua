/* port/include/port/translation_file.h on made-up files, written in the working folder: what is taken, what is refused,
   and an import that leaves the one before when the new file is not taken. */
#include <stdio.h>
#include <string.h>

#include "port/translation_file.h"

static int failures;

static void expect(int ok, const char *what) {
    if (!ok) {
        printf("FAIL %s\n", what);
        failures++;
    }
}

static void write_text(const char *path, const char *text) {
    FILE *file = fopen(path, "wb");

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static int refused(const char *text) {
    char why[200] = "";
    TranslationFile *file;

    write_text("translation_test.json", text);
    file = translation_file_read("translation_test.json", why, sizeof(why));
    translation_file_free(file);
    return file == NULL && why[0] != 0;
}

int main(void) {
    static const char good[] = "{\"language\": \"it\", \"messages\": {\"20\": \"{2300} A\\nb\\u00e8\"},"
                               " \"items\": {\"6\": \"Ab\"}, \"spells\": {\"1\": \"Cd\"}}";
    char why[200] = "", path[1024];
    TranslationFile *file;
    int language = -1;

    write_text("translation_test.json", good);
    file = translation_file_read("translation_test.json", why, sizeof(why));
    expect(file != NULL, "a good file is read");
    if (file != NULL) {
        expect(file->language == 3 && file->message_count == 1, "its language and messages");
        /* the code kept, ' ', 'A', the line's end, 'b', e grave (the font's cell 0xAD), the end */
        expect(file->messages[0].id == 20 && file->messages[0].count == 7, "the message's codes counted");
        expect(file->messages[0].codes[0] == 0x2300 && file->messages[0].codes[2] == 0x0821 &&
                   file->messages[0].codes[3] == 0x8000 && file->messages[0].codes[5] == 0x08AD &&
                   file->messages[0].codes[6] == TRANSLATION_TEXT_END,
               "a code of the game's, a letter, a line's end and an accented letter");
        expect(file->item_named[6] && !file->item_named[7] && file->item_names[6][0] == 0x0821 &&
                   file->item_names[6][2] == TRANSLATION_TEXT_END,
               "an item's name");
        expect(file->spell_named[1] != 0, "a spell's name");
        translation_file_free(file);
    }

    expect(refused("not json"), "text that is not JSON is refused");
    expect(refused("{\"language\": \"xx\", \"messages\": {\"1\": \"a\"}}"), "an unknown language is refused");
    expect(refused("{\"language\": \"it\", \"messages\": {}}"), "a file without messages is refused");
    expect(refused("{\"language\": \"it\", \"messages\": {\"1\": \"\\u0153\"}}"),
           "a character the font lacks is refused");
    expect(refused("{\"language\": \"it\", \"messages\": {\"8191\": \"a\"}}"), "a message past the table is refused");
    expect(refused("{\"language\": \"it\", \"messages\": {\"1\": \"a\"}, \"items\": {\"380\": \"a\"}}"),
           "an item past the records is refused");
    expect(refused("{\"language\": \"it\", \"messages\": {\"1\": \"a\"},"
                   " \"items\": {\"1\": \"abcdefghijklmnopqrstuvwxyz\"}}"),
           "a name too long is refused");

    write_text("translation_test.json", good);
    expect(translation_import("translation_test.json", "translation_test_data", &language) == TRANSLATION_IMPORTED &&
               language == 3,
           "a good file is imported");
    expect(translation_imported_languages("translation_test_data") == 1u << 3, "for its language alone");
    write_text("translation_test.json", "not json");
    expect(translation_import("translation_test.json", "translation_test_data", &language) == TRANSLATION_NOT_ONE,
           "a bad file is not imported");
    file = NULL;
    expect(translation_path("translation_test_data", 3, path, sizeof(path)) &&
               (file = translation_file_read(path, why, sizeof(why))) != NULL,
           "and the one before stays");
    translation_file_free(file);
    expect(!translation_path("translation_test_data", 5, path, sizeof(path)), "there is no sixth language");

    printf("translation_file: %d failure(s)\n", failures);
    return failures != 0;
}
