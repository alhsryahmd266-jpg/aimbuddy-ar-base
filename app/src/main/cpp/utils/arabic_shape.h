/**
 * arabic_shape.h - Turns logical Arabic text into the letters ImGui can draw.
 *
 * ImGui draws a string one glyph at a time, left to right, exactly as the bytes say. Arabic is
 * written right to left and its letters change shape with their neighbours, so the bytes of an
 * Arabic string drawn that way come out as disconnected letters in the wrong order. This header
 * does the two things that are missing, for the short strings of the overlay menu:
 *
 *   1. joining - each letter is replaced by its isolated, initial, medial or final form, and a
 *      lam followed by an alef becomes the lam-alef ligature;
 *   2. ordering - the shaped letters are put in the order they are read, right to left, while
 *      runs of Latin letters, digits and punctuation keep their own left to right order.
 *
 * It is deliberately small: no harakat reordering beyond keeping them on their letter, no
 * justification, no Arabic-Indic digit substitution. That is enough for menu labels and the
 * short hints the menu shows, and it keeps the menu readable instead of showing boxes.
 */
#ifndef AIMBUDDY_ARABIC_SHAPE_H
#define AIMBUDDY_ARABIC_SHAPE_H

#include <cstdint>
#include <string>
#include <vector>

namespace aimbuddy::arabic {

/// How a letter connects to its neighbours.
enum class Join : unsigned char {
    kNon,     ///< Joins nothing (hamza, standalone marks).
    kRight,   ///< Joins the letter before it, never the one after (alef, dal, ra, waw...).
    kDual,    ///< Joins both sides (beh, teh, seen, meem...).
    kTransparent,  ///< A mark that takes the shape of its base letter's place (harakat).
};

/// One letter: its base code point and its four presentation forms (0 when the letter has none).
struct Letter {
    uint32_t base;
    Join join;
    uint32_t isolated;
    uint32_t final_;
    uint32_t initial;
    uint32_t medial;
};

/// The letters the menu needs, with their Arabic Presentation Forms-B code points.
inline const Letter* letterFor(uint32_t code) {
    static const Letter kLetters[] = {
        // alef variants and hamza: right joining
        {0x0621, Join::kNon, 0xFE80, 0, 0, 0},                 // hamza
        {0x0622, Join::kRight, 0xFE81, 0xFE82, 0, 0},          // alef with madda
        {0x0623, Join::kRight, 0xFE83, 0xFE84, 0, 0},          // alef with hamza above
        {0x0624, Join::kRight, 0xFE85, 0xFE86, 0, 0},          // waw with hamza
        {0x0625, Join::kRight, 0xFE87, 0xFE88, 0, 0},          // alef with hamza below
        {0x0626, Join::kDual, 0xFE89, 0xFE8A, 0xFE8B, 0xFE8C}, // yeh with hamza
        {0x0627, Join::kRight, 0xFE8D, 0xFE8E, 0, 0},          // alef
        {0x0628, Join::kDual, 0xFE8F, 0xFE90, 0xFE91, 0xFE92}, // beh
        {0x0629, Join::kRight, 0xFE93, 0xFE94, 0, 0},          // teh marbuta
        {0x062A, Join::kDual, 0xFE95, 0xFE96, 0xFE97, 0xFE98}, // teh
        {0x062B, Join::kDual, 0xFE99, 0xFE9A, 0xFE9B, 0xFE9C}, // theh
        {0x062C, Join::kDual, 0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0}, // jeem
        {0x062D, Join::kDual, 0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4}, // hah
        {0x062E, Join::kDual, 0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8}, // khah
        {0x062F, Join::kRight, 0xFEA9, 0xFEAA, 0, 0},          // dal
        {0x0630, Join::kRight, 0xFEAB, 0xFEAC, 0, 0},          // dhal
        {0x0631, Join::kRight, 0xFEAD, 0xFEAE, 0, 0},          // reh
        {0x0632, Join::kRight, 0xFEAF, 0xFEB0, 0, 0},          // zain
        {0x0633, Join::kDual, 0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4}, // seen
        {0x0634, Join::kDual, 0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8}, // sheen
        {0x0635, Join::kDual, 0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC}, // sad
        {0x0636, Join::kDual, 0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0}, // dad
        {0x0637, Join::kDual, 0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4}, // tah
        {0x0638, Join::kDual, 0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8}, // zah
        {0x0639, Join::kDual, 0xFEC9, 0xFECA, 0xFECB, 0xFECC}, // ain
        {0x063A, Join::kDual, 0xFECD, 0xFECE, 0xFECF, 0xFED0}, // ghain
        {0x0640, Join::kDual, 0x0640, 0x0640, 0x0640, 0x0640}, // tatweel
        {0x0641, Join::kDual, 0xFED1, 0xFED2, 0xFED3, 0xFED4}, // feh
        {0x0642, Join::kDual, 0xFED5, 0xFED6, 0xFED7, 0xFED8}, // qaf
        {0x0643, Join::kDual, 0xFED9, 0xFEDA, 0xFEDB, 0xFEDC}, // kaf
        {0x0644, Join::kDual, 0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0}, // lam
        {0x0645, Join::kDual, 0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4}, // meem
        {0x0646, Join::kDual, 0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8}, // noon
        {0x0647, Join::kDual, 0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC}, // heh
        {0x0648, Join::kRight, 0xFEED, 0xFEEE, 0, 0},          // waw
        {0x0649, Join::kRight, 0xFEEF, 0xFEF0, 0, 0},          // alef maksura
        {0x064A, Join::kDual, 0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4}, // yeh
        {0x0671, Join::kRight, 0xFB50, 0xFB51, 0, 0},          // alef wasla
        {0x067E, Join::kDual, 0xFB56, 0xFB57, 0xFB58, 0xFB59}, // peh
        {0x0686, Join::kDual, 0xFB7A, 0xFB7B, 0xFB7C, 0xFB7D}, // tcheh
        {0x06A9, Join::kDual, 0xFB8E, 0xFB8F, 0xFB90, 0xFB91}, // keheh
        {0x06AF, Join::kDual, 0xFB92, 0xFB93, 0xFB94, 0xFB95}, // gaf
        {0x06CC, Join::kDual, 0xFBFC, 0xFBFD, 0xFBFE, 0xFBFF}, // farsi yeh
    };
    for (const Letter& letter : kLetters) {
        if (letter.base == code) {
            return &letter;
        }
    }
    return nullptr;
}

/// True for the marks that sit on a letter and take no joining of their own.
inline bool isTransparent(uint32_t code) {
    return (code >= 0x064B && code <= 0x065F) || code == 0x0670 || (code >= 0x06D6 && code <= 0x06ED);
}

/// True for the Arabic block, so the shaper knows which runs to treat as Arabic.
inline bool isArabic(uint32_t code) {
    return (code >= 0x0600 && code <= 0x06FF) || (code >= 0x0750 && code <= 0x077F) ||
           (code >= 0xFB50 && code <= 0xFDFF) || (code >= 0xFE70 && code <= 0xFEFF);
}

inline std::vector<uint32_t> decodeUtf8(const std::string& text) {
    std::vector<uint32_t> out;
    size_t i = 0;
    while (i < text.size()) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);
        uint32_t code = lead;
        int extra = 0;
        if (lead >= 0xF0) {
            code = lead & 0x07u;
            extra = 3;
        } else if (lead >= 0xE0) {
            code = lead & 0x0Fu;
            extra = 2;
        } else if (lead >= 0xC0) {
            code = lead & 0x1Fu;
            extra = 1;
        }
        ++i;
        for (int k = 0; k < extra && i < text.size(); ++k, ++i) {
            code = (code << 6) | (static_cast<unsigned char>(text[i]) & 0x3Fu);
        }
        out.push_back(code);
    }
    return out;
}

inline void appendUtf8(std::string& out, uint32_t code) {
    if (code < 0x80) {
        out.push_back(static_cast<char>(code));
    } else if (code < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (code >> 6)));
        out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
    } else if (code < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (code >> 12)));
        out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (code >> 18)));
        out.push_back(static_cast<char>(0x80 | ((code >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
    }
}

/// Lam-alef ligatures, indexed by the alef that follows the lam.
inline uint32_t lamAlef(uint32_t alef, bool finalForm) {
    switch (alef) {
        case 0x0622: return finalForm ? 0xFEF6 : 0xFEF5;
        case 0x0623: return finalForm ? 0xFEF8 : 0xFEF7;
        case 0x0625: return finalForm ? 0xFEFA : 0xFEF9;
        case 0x0627: return finalForm ? 0xFEFC : 0xFEFB;
        default: return 0;
    }
}

/**
 * Shapes one Arabic run into the letters to draw, in reading order for a left-to-right renderer.
 * `codes` is the run in logical order; the result is in visual order, right to left.
 */
inline std::vector<uint32_t> shapeRun(const std::vector<uint32_t>& codes) {
    // One cluster per base letter: the base letter, its shaped form, and any marks that follow it.
    struct Cluster {
        uint32_t base;
        uint32_t shaped;
        std::vector<uint32_t> marks;
        Join join;
    };
    std::vector<Cluster> clusters;
    clusters.reserve(codes.size());

    for (size_t i = 0; i < codes.size(); ++i) {
        const uint32_t code = codes[i];
        if (isTransparent(code)) {
            if (!clusters.empty()) {
                clusters.back().marks.push_back(code);
            }
            continue;
        }
        const Letter* letter = letterFor(code);
        if (letter == nullptr) {
            clusters.push_back({code, code, {}, Join::kNon});
            continue;
        }
        clusters.push_back({code, letter->isolated, {}, letter->join});
    }

    // What joins to what: a letter connects forward only if it is dual joining, and connects back
    // only if the letter before it connects forward. The base letters decide this, never the
    // shaped ones, so the neighbours are always read from the logical order.
    for (size_t i = 0; i < clusters.size(); ++i) {
        Cluster& cluster = clusters[i];
        const Letter* letter = letterFor(cluster.base);
        if (letter == nullptr) {
            continue;
        }
        bool joinsPrevious = false;
        if (i > 0) {
            const Letter* previous = letterFor(clusters[i - 1].base);
            joinsPrevious = previous != nullptr && previous->join == Join::kDual;
        }
        bool joinsNext = false;
        if (i + 1 < clusters.size()) {
            const Letter* next = letterFor(clusters[i + 1].base);
            joinsNext = next != nullptr && next->join != Join::kNon;
        }
        uint32_t shaped = letter->isolated;
        if (joinsPrevious && joinsNext && letter->medial != 0) {
            shaped = letter->medial;
        } else if (joinsPrevious && letter->final_ != 0) {
            shaped = letter->final_;
        } else if (joinsNext && letter->initial != 0) {
            shaped = letter->initial;
        }
        cluster.shaped = shaped;
    }

    // Lam followed by an alef becomes one letter.
    for (size_t i = 0; i + 1 < clusters.size(); ++i) {
        const bool isLam = clusters[i].base == 0x0644;
        if (!isLam) {
            continue;
        }
        const uint32_t alef = clusters[i + 1].base;
        if (lamAlef(alef, false) == 0) {
            continue;
        }
        const bool finalForm = clusters[i].shaped == 0xFEDE || clusters[i].shaped == 0xFEE0;
        clusters[i].shaped = lamAlef(alef, finalForm);
        clusters.erase(clusters.begin() + static_cast<long>(i) + 1);
    }

    // Visual order: right to left, so the last cluster is drawn first.
    std::vector<uint32_t> out;
    out.reserve(clusters.size() * 2);
    for (auto it = clusters.rbegin(); it != clusters.rend(); ++it) {
        out.push_back(it->shaped);
        for (uint32_t mark : it->marks) {
            out.push_back(mark);
        }
    }
    return out;
}

inline bool isNeutral(uint32_t code) {
    return code == 0x20 || (code >= 0x21 && code <= 0x2F) || (code >= 0x3A && code <= 0x40) ||
           (code >= 0x5B && code <= 0x60) || (code >= 0x7B && code <= 0x7E) || code == 0x060C ||
           code == 0x061B || code == 0x061F || (code >= 0x066A && code <= 0x066D) || code == 0x00AB ||
           code == 0x00BB;
}

/**
 * Shapes a whole string: Arabic runs are shaped and reversed, everything else (Latin words,
 * numbers, punctuation) keeps its own order and only moves as a block to its place in the line.
 */
inline std::string Shape(const std::string& text) {
    const std::vector<uint32_t> codes = decodeUtf8(text);
    if (codes.empty()) {
        return text;
    }
    bool anyArabic = false;
    for (uint32_t code : codes) {
        if (isArabic(code)) {
            anyArabic = true;
            break;
        }
    }
    if (!anyArabic) {
        return text;
    }

    // Split into runs of Arabic and runs of everything else.
    struct Run {
        bool arabic;
        std::vector<uint32_t> codes;
    };
    std::vector<Run> runs;
    for (uint32_t code : codes) {
        const bool arabic = isArabic(code);
        if (runs.empty() || runs.back().arabic != arabic) {
            runs.push_back({arabic, {}});
        }
        runs.back().codes.push_back(code);
    }

    std::string out;
    for (size_t i = runs.size(); i-- > 0;) {
        Run& run = runs[i];
        if (run.arabic) {
            for (uint32_t code : shapeRun(run.codes)) {
                appendUtf8(out, code);
            }
            continue;
        }
        // A run of Latin letters or digits that starts with punctuation after an Arabic word, as in
        // "الإصدار: 1.0", reads with that punctuation next to the Arabic word, not at the far left:
        // the punctuation moves to the end of the run before the run is drawn.
        std::vector<uint32_t> codesOut = run.codes;
        if (i > 0 && runs[i - 1].arabic) {
            size_t neutral = 0;
            while (neutral < codesOut.size() && isNeutral(codesOut[neutral])) {
                ++neutral;
            }
            if (neutral > 0 && neutral < codesOut.size()) {
                std::vector<uint32_t> moved(codesOut.begin(), codesOut.begin() + static_cast<long>(neutral));
                codesOut.erase(codesOut.begin(), codesOut.begin() + static_cast<long>(neutral));
                codesOut.insert(codesOut.end(), moved.begin(), moved.end());
            }
        }
        for (uint32_t code : codesOut) {
            appendUtf8(out, code);
        }
    }
    return out;
}

}  // namespace aimbuddy::arabic

#endif  // AIMBUDDY_ARABIC_SHAPE_H
