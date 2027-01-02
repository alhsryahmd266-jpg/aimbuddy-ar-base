#include "core/arabic_text.h"
#include "test_harness.h"

using namespace aimbuddy::arabic;

namespace {

bool allInPresentationForms(const std::vector<uint32_t>& codePoints) {
    for (const uint32_t codePoint : codePoints) {
        if (codePoint < 0xFE70 || codePoint > 0xFEFC) {
            return false;
        }
    }
    return true;
}

}  // namespace

TEST(arabic_letters_are_joined_into_their_presentation_forms) {
    // "سلم": seen joins forward, lam joins both ways, meem ends the word.
    const std::vector<uint32_t> shaped = shapeCodePoints(decodeUtf8("سلم"));
    CHECK(shaped.size() == 3);
    CHECK(allInPresentationForms(shaped));
    // Drawn right to left, so the first letter of the word is the last glyph.
    CHECK(shaped[2] == 0xFEB3);   // seen, initial form
    CHECK(shaped[1] == 0xFEE0);   // lam, medial form
    CHECK(shaped[0] == 0xFEE2);   // meem, final form
}

TEST(arabic_a_letter_that_joins_nothing_stays_isolated) {
    // "در": dal joins nothing after it, so both stand alone.
    const std::vector<uint32_t> shaped = shapeCodePoints(decodeUtf8("در"));
    CHECK(shaped.size() == 2);
    CHECK(shaped[1] == 0xFEA9);   // dal, isolated
    CHECK(shaped[0] == 0xFEAD);   // reh, isolated
}

TEST(arabic_lam_and_alef_become_one_glyph) {
    const std::vector<uint32_t> alone = shapeCodePoints(decodeUtf8("لا"));
    CHECK(alone.size() == 1);
    CHECK(alone[0] == 0xFEFB);   // lam-alef, isolated

    // "بلا": the beh joins to the ligature, which then takes its final form.
    const std::vector<uint32_t> joined = shapeCodePoints(decodeUtf8("بلا"));
    CHECK(joined.size() == 2);
    CHECK(joined[1] == 0xFE91);   // beh, initial
    CHECK(joined[0] == 0xFEFC);   // lam-alef, final
}

TEST(arabic_latin_and_digits_keep_their_own_order) {
    CHECK(shape("320 px") == "320 px");
    CHECK(shape("") == "");
    CHECK(shape("AimBuddy 1.1") == "AimBuddy 1.1");
}

TEST(arabic_digits_inside_arabic_read_the_right_way_round) {
    // "نسخة 320" drawn: the words run right to left, and the number stays 320 and not 023.
    const std::string drawn = shape("نسخة 320");
    CHECK(drawn.find("320") != std::string::npos);
    CHECK(drawn.find("023") == std::string::npos);
    // The last word of the sentence is drawn first.
    CHECK(drawn.compare(0, 1, "3") == 0);
}

TEST(arabic_text_that_is_not_arabic_is_left_alone) {
    CHECK(shape("K-2.2") == "K-2.2");
    CHECK(shape(" ") == " ");
}

TEST(arabic_utf8_survives_a_round_trip) {
    const std::string text = "صباع الضرب 320";
    CHECK(encodeUtf8(decodeUtf8(text)) == text);
}
