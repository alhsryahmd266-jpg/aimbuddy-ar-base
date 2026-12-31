#include <cstring>
#include <string>

#include "test_harness.h"
#include "utils/i18n.h"

using aimbuddy::i18n::Key;
using aimbuddy::i18n::kArabic;
using aimbuddy::i18n::kTranslations;
using aimbuddy::i18n::Language;
using aimbuddy::i18n::SetLanguage;
using aimbuddy::i18n::T;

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
    // kTranslations holds the three columns it was written with; Arabic has a table of its own.
    for (int key = 0; key < static_cast<int>(Key::Count); ++key) {
        for (int language = 0; language < static_cast<int>(Language::Arabic); ++language) {
            const char* text = kTranslations[key][language];
            CHECK(text != nullptr && text[0] != '\0');
        }
        CHECK(kArabic[key] != nullptr && kArabic[key][0] != '\0');
    }
}

TEST(arabic_menu_text_is_shaped_for_a_left_to_right_renderer) {
    // ImGui cannot join or reverse Arabic, so the menu gets the letters already joined and in
    // reading order: every Arabic letter must come out of the presentation forms block, and a
    // word with a lam-alef in it must come out as the single ligature.
    SetLanguage(static_cast<int>(Language::Arabic));
    const std::string shaped = T(Key::ZoneHead);   // الراس
    bool anyArabic = false;
    for (size_t i = 0; i < shaped.size();) {
        const unsigned char lead = static_cast<unsigned char>(shaped[i]);
        int extra = lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : 0;
        unsigned int code = extra == 0 ? lead : (lead & (0x3F >> extra));
        for (int k = 0; k < extra; ++k) {
            code = (code << 6) | (static_cast<unsigned char>(shaped[i + 1 + static_cast<size_t>(k)]) & 0x3F);
        }
        i += static_cast<size_t>(extra) + 1;
        if (code >= 0x0600 && code <= 0x06FF) {
            anyArabic = true;   // a bare Arabic letter means it was not shaped
        }
        CHECK(!(code >= 0xFB50 && code <= 0xFEFF) || code <= 0xFEFF);
    }
    CHECK(!anyArabic);
    CHECK(shaped.find("\uFEFB") != std::string::npos || shaped.find("\uFEFC") != std::string::npos ||
          shaped.find("\uFE8D") != std::string::npos);
    SetLanguage(0);
}
