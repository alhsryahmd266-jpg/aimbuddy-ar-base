#include "arabic_text.h"

#include <algorithm>

namespace aimbuddy::arabic {

namespace {

/// Lam, which joins to an alef after it and makes one glyph of the two.
constexpr uint32_t kLam = 0x0644;

/// The alef a lam joins with, and the ligature each makes with it.
struct LamAlef {
    uint32_t alef;
    uint32_t ligature;
};
constexpr LamAlef kLamAlefs[] = {
    {0x0622, 0xFEF5},   // alef with madda above
    {0x0623, 0xFEF7},   // alef with hamza above
    {0x0625, 0xFEF9},   // alef with hamza below
    {0x0627, 0xFEFB},   // alef
};

/// True for a space or a mark that sits between words rather than in one: it takes the side of its neighbour.
bool isNeutral(uint32_t codePoint) {
    return codePoint == ' ' || codePoint == '.' || codePoint == ',' || codePoint == ':' || codePoint == '/' ||
           codePoint == '-' || codePoint == '%' || codePoint == '(' || codePoint == ')' || codePoint == 0x060C ||
           codePoint == 0x061F;
}

/// True for a Latin letter or a digit: text that keeps its own order inside Arabic.
bool isLeftToRight(uint32_t codePoint) {
    return (codePoint >= '0' && codePoint <= '9') || (codePoint >= 'A' && codePoint <= 'Z') ||
           (codePoint >= 'a' && codePoint <= 'z') || codePoint == 0x0660 || codePoint == 0x0661 ||
           codePoint == 0x0662 || codePoint == 0x0663 || codePoint == 0x0664 || codePoint == 0x0665 ||
           codePoint == 0x0666 || codePoint == 0x0667 || codePoint == 0x0668 || codePoint == 0x0669;
}

}  // namespace

const LetterForms kLetters[] = {
    {0x0621, 0xFE80, 0xFE80, 0xFE80, 0xFE80},  // HAMZA
    {0x0622, 0xFE81, 0xFE82, 0xFE81, 0xFE81},  // ALEF WITH MADDA ABOVE
    {0x0623, 0xFE83, 0xFE84, 0xFE83, 0xFE83},  // ALEF WITH HAMZA ABOVE
    {0x0624, 0xFE85, 0xFE86, 0xFE85, 0xFE85},  // WAW WITH HAMZA ABOVE
    {0x0625, 0xFE87, 0xFE88, 0xFE87, 0xFE87},  // ALEF WITH HAMZA BELOW
    {0x0626, 0xFE89, 0xFE8A, 0xFE8B, 0xFE8C},  // YEH WITH HAMZA ABOVE
    {0x0627, 0xFE8D, 0xFE8E, 0xFE8D, 0xFE8D},  // ALEF
    {0x0628, 0xFE8F, 0xFE90, 0xFE91, 0xFE92},  // BEH
    {0x0629, 0xFE93, 0xFE94, 0xFE93, 0xFE93},  // TEH MARBUTA
    {0x062A, 0xFE95, 0xFE96, 0xFE97, 0xFE98},  // TEH
    {0x062B, 0xFE99, 0xFE9A, 0xFE9B, 0xFE9C},  // THEH
    {0x062C, 0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0},  // JEEM
    {0x062D, 0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4},  // HAH
    {0x062E, 0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8},  // KHAH
    {0x062F, 0xFEA9, 0xFEAA, 0xFEA9, 0xFEA9},  // DAL
    {0x0630, 0xFEAB, 0xFEAC, 0xFEAB, 0xFEAB},  // THAL
    {0x0631, 0xFEAD, 0xFEAE, 0xFEAD, 0xFEAD},  // REH
    {0x0632, 0xFEAF, 0xFEB0, 0xFEAF, 0xFEAF},  // ZAIN
    {0x0633, 0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4},  // SEEN
    {0x0634, 0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8},  // SHEEN
    {0x0635, 0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC},  // SAD
    {0x0636, 0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0},  // DAD
    {0x0637, 0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4},  // TAH
    {0x0638, 0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8},  // ZAH
    {0x0639, 0xFEC9, 0xFECA, 0xFECB, 0xFECC},  // AIN
    {0x063A, 0xFECD, 0xFECE, 0xFECF, 0xFED0},  // GHAIN
    {0x0641, 0xFED1, 0xFED2, 0xFED3, 0xFED4},  // FEH
    {0x0642, 0xFED5, 0xFED6, 0xFED7, 0xFED8},  // QAF
    {0x0643, 0xFED9, 0xFEDA, 0xFEDB, 0xFEDC},  // KAF
    {0x0644, 0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0},  // LAM
    {0x0645, 0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4},  // MEEM
    {0x0646, 0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8},  // NOON
    {0x0647, 0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC},  // HEH
    {0x0648, 0xFEED, 0xFEEE, 0xFEED, 0xFEED},  // WAW
    {0x0649, 0xFEEF, 0xFEF0, 0xFEEF, 0xFEEF},  // ALEF MAKSURA
    {0x064A, 0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4},  // YEH
};

const int kLetterCount = static_cast<int>(sizeof(kLetters) / sizeof(kLetters[0]));

const LetterForms* formsOf(uint32_t codePoint) {
    for (int i = 0; i < kLetterCount; ++i) {
        if (kLetters[i].base == codePoint) {
            return &kLetters[i];
        }
    }
    return nullptr;
}

bool isLetter(uint32_t codePoint) { return formsOf(codePoint) != nullptr; }

bool joinsForward(uint32_t codePoint) {
    const LetterForms* forms = formsOf(codePoint);
    return forms != nullptr && forms->initial != forms->isolated;
}

std::vector<uint32_t> decodeUtf8(const std::string& text) {
    std::vector<uint32_t> codePoints;
    codePoints.reserve(text.size());
    size_t i = 0;
    while (i < text.size()) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);
        uint32_t codePoint = 0;
        int following = 0;
        if (lead < 0x80) {
            codePoint = lead;
        } else if ((lead & 0xE0) == 0xC0) {
            codePoint = lead & 0x1F;
            following = 1;
        } else if ((lead & 0xF0) == 0xE0) {
            codePoint = lead & 0x0F;
            following = 2;
        } else if ((lead & 0xF8) == 0xF0) {
            codePoint = lead & 0x07;
            following = 3;
        } else {
            codePoints.push_back(0xFFFD);
            ++i;
            continue;
        }
        if (i + static_cast<size_t>(following) >= text.size()) {
            codePoints.push_back(0xFFFD);
            break;
        }
        bool valid = true;
        for (int k = 1; k <= following; ++k) {
            const unsigned char next = static_cast<unsigned char>(text[i + static_cast<size_t>(k)]);
            if ((next & 0xC0) != 0x80) {
                valid = false;
                break;
            }
            codePoint = (codePoint << 6) | (next & 0x3F);
        }
        codePoints.push_back(valid ? codePoint : 0xFFFD);
        i += static_cast<size_t>(following) + 1;
    }
    return codePoints;
}

std::string encodeUtf8(const std::vector<uint32_t>& codePoints) {
    std::string text;
    text.reserve(codePoints.size() * 2);
    for (const uint32_t codePoint : codePoints) {
        if (codePoint < 0x80) {
            text.push_back(static_cast<char>(codePoint));
        } else if (codePoint < 0x800) {
            text.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
            text.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        } else if (codePoint < 0x10000) {
            text.push_back(static_cast<char>(0xE0 | (codePoint >> 12)));
            text.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            text.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        } else {
            text.push_back(static_cast<char>(0xF0 | (codePoint >> 18)));
            text.push_back(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
            text.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            text.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        }
    }
    return text;
}

std::vector<uint32_t> shapeCodePoints(const std::vector<uint32_t>& logical) {
    // 1. Join: every letter takes the form its neighbours call for, and a lam with an alef after it becomes one glyph.
    std::vector<uint32_t> joined;
    joined.reserve(logical.size());
    for (size_t i = 0; i < logical.size(); ++i) {
        const uint32_t codePoint = logical[i];
        uint32_t ligature = 0;
        if (codePoint == kLam && i + 1 < logical.size()) {
            for (const LamAlef& pair : kLamAlefs) {
                if (logical[i + 1] == pair.alef) {
                    ligature = pair.ligature;
                    break;
                }
            }
        }
        if (ligature != 0) {
            // The ligature only has an isolated and a final form: it joins to what comes before it, and never after.
            const bool before = i > 0 && joinsForward(logical[i - 1]);
            joined.push_back(before ? ligature + 1 : ligature);
            ++i;   // the alef is part of it
            continue;
        }
        const LetterForms* forms = formsOf(codePoint);
        if (forms == nullptr) {
            joined.push_back(codePoint);
            continue;
        }
        const bool before = i > 0 && joinsForward(logical[i - 1]);
        const bool after = i + 1 < logical.size() && isLetter(logical[i + 1]);
        if (before && after) {
            joined.push_back(forms->medial);
        } else if (before) {
            joined.push_back(forms->finalForm);
        } else if (after) {
            joined.push_back(forms->initial);
        } else {
            joined.push_back(forms->isolated);
        }
    }

    // Nothing to put in order when the text holds no Arabic: it is returned as it reads.
    bool anyArabic = false;
    for (const uint32_t codePoint : logical) {
        if (isLetter(codePoint)) {
            anyArabic = true;
            break;
        }
    }
    if (!anyArabic) {
        return joined;
    }

    // 2. Put it in drawing order: runs of Arabic in reverse, runs of Latin letters and digits kept as they read. A
    // space or a punctuation mark next to such a run belongs to it, so "320 px" stays together and in order.
    std::vector<bool> leftToRight(joined.size(), false);
    for (size_t i = 0; i < joined.size(); ++i) {
        leftToRight[i] = isLeftToRight(joined[i]);
    }
    for (size_t i = 0; i < joined.size(); ++i) {
        if (leftToRight[i]) {
            continue;
        }
        if (!isNeutral(joined[i])) {
            continue;   // a letter or a digit: it is what it is
        }
        // A space or a mark belongs to the side of the nearest thing that is not one, the one before it first.
        bool decided = false;
        for (size_t k = i; k > 0 && !decided; --k) {
            if (!isNeutral(joined[k - 1])) {
                leftToRight[i] = isLeftToRight(joined[k - 1]);
                decided = true;
            }
        }
        for (size_t k = i + 1; k < joined.size() && !decided; ++k) {
            if (!isNeutral(joined[k])) {
                leftToRight[i] = isLeftToRight(joined[k]);
                decided = true;
            }
        }
    }
    struct Run {
        size_t begin;
        size_t end;
        bool leftToRight;
    };
    std::vector<Run> runs;
    size_t at = 0;
    while (at < joined.size()) {
        const bool runLeftToRight = leftToRight[at];
        size_t end = at;
        while (end < joined.size() && leftToRight[end] == runLeftToRight) {
            ++end;
        }
        runs.push_back({at, end, runLeftToRight});
        at = end;
    }
    std::vector<uint32_t> display;
    display.reserve(joined.size());
    for (size_t r = runs.size(); r > 0; --r) {
        const Run& run = runs[r - 1];
        if (run.leftToRight) {
            display.insert(display.end(), joined.begin() + static_cast<long>(run.begin),
                           joined.begin() + static_cast<long>(run.end));
        } else {
            for (size_t i = run.end; i > run.begin; --i) {
                display.push_back(joined[i - 1]);
            }
        }
    }
    return display;
}

std::string shape(const std::string& logical) { return encodeUtf8(shapeCodePoints(decodeUtf8(logical))); }

}  // namespace aimbuddy::arabic
