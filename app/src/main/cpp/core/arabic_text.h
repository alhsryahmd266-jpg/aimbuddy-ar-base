#ifndef AIMBUDDY_CORE_ARABIC_TEXT_H
#define AIMBUDDY_CORE_ARABIC_TEXT_H

#include <cstdint>
#include <string>
#include <vector>

namespace aimbuddy::arabic {

/**
 * Arabic as the overlay menu needs it.
 *
 * The menu draws its own text glyph by glyph, left to right, with no shaping and no right-to-left ordering: the font
 * engine it uses has neither. Arabic written into it as it reads comes out as isolated, unjoined letters in the wrong
 * order, which is not Arabic at all. So the text is put in order here first:
 *
 *  1. Every letter is replaced by the presentation form its neighbours call for - isolated, final, initial or medial -
 *     and a lam followed by an alef becomes the lam-alef ligature.
 *  2. The result is put into display order: the words run right to left, while runs of Latin letters and digits keep
 *     their own left-to-right order inside them (so "320 px" still reads as "320 px").
 *
 * What comes out is a plain string of already-joined glyphs in drawing order, which the menu draws as it draws any
 * other text. Pure: no clock, no platform calls, so it is tested on any machine.
 */

/// One letter's four presentation forms, in code point order: isolated, final, initial, medial. A letter that cannot
/// join to the one after it has its isolated form in the two places it cannot use.
struct LetterForms {
    uint32_t base;
    uint32_t isolated;
    uint32_t finalForm;
    uint32_t initial;
    uint32_t medial;
};

/// The letters of the Arabic block (U+0620 to U+064F) and their presentation forms.
extern const LetterForms kLetters[];
extern const int kLetterCount;

/// True when `codePoint` is an Arabic letter this file can join.
bool isLetter(uint32_t codePoint);

/// True when the letter joins to the letter after it (it has an initial form of its own).
bool joinsForward(uint32_t codePoint);

/// The presentation forms of `codePoint`, or nullptr when it is not a letter this file knows.
const LetterForms* formsOf(uint32_t codePoint);

/**
 * `logical` (UTF-8, as it reads) put into drawing order with its letters joined. Text that is already Latin or
 * digits is returned unchanged, so a caller can pass any string.
 */
std::string shape(const std::string& logical);

/// The same, from code points: the joined, reordered code points.
std::vector<uint32_t> shapeCodePoints(const std::vector<uint32_t>& logical);

// --- UTF-8 ---

/// Decodes UTF-8 into code points. A byte that starts no valid sequence becomes U+FFFD.
std::vector<uint32_t> decodeUtf8(const std::string& text);

/// Encodes code points as UTF-8.
std::string encodeUtf8(const std::vector<uint32_t>& codePoints);

}  // namespace aimbuddy::arabic

#endif  // AIMBUDDY_CORE_ARABIC_TEXT_H
