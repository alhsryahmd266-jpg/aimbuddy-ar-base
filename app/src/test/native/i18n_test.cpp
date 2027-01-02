#include <cstring>

#include "test_harness.h"
#include "core/arabic_text.h"
#include "utils/i18n.h"

using aimbuddy::i18n::Key;
using aimbuddy::i18n::kArabic;
using aimbuddy::i18n::kSpokenColumns;
using aimbuddy::i18n::kTranslations;
using aimbuddy::i18n::Language;

namespace {

/// True if the table's English words for a key are exactly `expected`; a row that is missing is not.
bool saysInEnglish(Key key, const char* expected) {
    const char* text = kTranslations[static_cast<int>(key)][static_cast<int>(Language::English)];
    return text != nullptr && std::strcmp(text, expected) == 0;
}

}  // namespace

// The table is read by position, so a key added without its row (or a row without its key) would
// quietly give every key after it the words of the one before.
TEST(menu_text_lines_up_with_its_keys) {
    CHECK(saysInEnglish(Key::TabVisuals, "Visuals"));
    CHECK(saysInEnglish(Key::ShowAimPoint, "Aim point marker"));
    CHECK(saysInEnglish(Key::ShowDetectionArea, "Detection area outline"));
    CHECK(saysInEnglish(Key::ShowAimReach, "Aim reach circle"));
    CHECK(saysInEnglish(Key::ShowCount, "Target count"));
    CHECK(saysInEnglish(Key::BoxColor, "Box colour"));
    CHECK(saysInEnglish(Key::ResetAllConfirm, "Tap again to reset"));
}

TEST(every_menu_text_exists_in_every_language) {
    for (int key = 0; key < static_cast<int>(Key::Count); ++key) {
        for (int language = 0; language < kSpokenColumns; ++language) {
            const char* text = kTranslations[key][language];
            CHECK(text != nullptr && text[0] != '\0');
        }
    }
}

TEST(every_menu_text_has_an_arabic_word_too) {
    // Arabic has its own table, in the same order as the keys, and a word for every one of them.
    for (int key = 0; key < static_cast<int>(Key::Count); ++key) {
        const char* text = kArabic[key];
        CHECK(text != nullptr && text[0] != '\0');
    }
}

TEST(an_arabic_word_is_drawn_joined_and_right_to_left) {
    aimbuddy::i18n::SetLanguage(static_cast<int>(Language::Arabic));
    const char* word = aimbuddy::i18n::T(Key::FireEnable);
    CHECK(word != nullptr && word[0] != '\0');
    // Joined into presentation forms, so no base letter of the Arabic block survives in what is drawn.
    bool hasPresentationForm = false;
    for (const unsigned char byte : std::string(word)) {
        (void)byte;
    }
    for (const uint32_t codePoint : aimbuddy::arabic::decodeUtf8(word)) {
        CHECK(codePoint < 0x0600 || codePoint > 0x06FF);   // nothing left in the base block
        hasPresentationForm = hasPresentationForm || (codePoint >= 0xFE70 && codePoint <= 0xFEFC);
    }
    CHECK(hasPresentationForm);
    aimbuddy::i18n::SetLanguage(static_cast<int>(Language::English));
}
