#include "Scale.h"
#include "UserScale.h"

#define ARRAY_SIZE(_array_) (sizeof(_array_) / sizeof(_array_[0]))
#define NOTE_SCALE(_name_, _title_, _chromatic_, ...) \
static const uint16_t _name_##_notes[] = { __VA_ARGS__ }; \
static const NoteScale _name_(_title_, _chromatic_, ARRAY_SIZE(_name_##_notes), _name_##_notes);

NOTE_SCALE(semitoneScale, "Semitones", true, 0, 128, 256, 384, 512, 640, 768, 896, 1024, 1152, 1280, 1408)

NOTE_SCALE(majorScale, "Major", true, 0, 256, 512, 640, 896, 1152, 1408)
NOTE_SCALE(minorScale, "H.Minor", true, 0, 256, 384, 640, 896, 1024, 1408)

NOTE_SCALE(majorBluesScale, "Major Blues", true, 0, 384, 512, 896, 1152, 1280)
NOTE_SCALE(minorBluesScale, "Minor Blues", true, 0, 384, 640, 768, 896, 1280)

NOTE_SCALE(majorPentatonicScale, "Major Pent.", true, 0, 256, 512, 896, 1152)
NOTE_SCALE(minorPentatonicScale, "Minor Pent.", true, 0, 384, 640, 896, 1280)

NOTE_SCALE(folkScale, "Folk", true, 0, 128, 384, 512, 640, 896, 1024, 1280)
NOTE_SCALE(japaneseScale, "Japanese", true, 0, 128, 640, 896, 1024)
NOTE_SCALE(gamelanScale, "Gamelan", true, 0, 128, 384, 896, 1024)
NOTE_SCALE(gypsyScale, "Gypsy", true, 0, 256, 384, 768, 896, 1024, 1408)
NOTE_SCALE(arabianScale, "Arabian", true, 0, 128, 512, 640, 896, 1024, 1408)
NOTE_SCALE(flamencoScale, "Flamenco", true, 0, 128, 512, 640, 896, 1024, 1280)
NOTE_SCALE(wholeToneScale, "Whole Tone", true, 0, 256, 512, 768, 1024, 1280)

// python: [int(round(x * (12 * 128) / float(N))) for x in range(N)]
NOTE_SCALE(tet5Scale, "5-tet", false, 0, 307, 614, 922, 1229);
NOTE_SCALE(tet7Scale, "7-tet", false, 0, 219, 439, 658, 878, 1097, 1317);
NOTE_SCALE(tet19Scale, "19-tet", false, 0, 81, 162, 243, 323, 404, 485, 566, 647, 728, 808, 889, 970, 1051, 1132, 1213, 1293, 1374, 1455);
NOTE_SCALE(tet22Scale, "22-tet", false, 0, 70, 140, 209, 279, 349, 419, 489, 559, 628, 698, 768, 838, 908, 977, 1047, 1117, 1187, 1257, 1327, 1396, 1466);
NOTE_SCALE(tet24Scale, "24-tet", false, 0, 64, 128, 192, 256, 320, 384, 448, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280, 1344, 1408, 1472);

// Appended scales (storage indices 24..37, after the user slots). Display order is separate.
NOTE_SCALE(dorianScale, "Dorian", true, 0, 256, 384, 640, 896, 1152, 1280)
NOTE_SCALE(phrygianScale, "Phrygian", true, 0, 128, 384, 640, 896, 1024, 1280)
NOTE_SCALE(lydianScale, "Lydian", true, 0, 256, 512, 768, 896, 1152, 1408)
NOTE_SCALE(mixolydianScale, "Mixolydian", true, 0, 256, 512, 640, 896, 1152, 1280)
NOTE_SCALE(aeolianScale, "Aeolian", true, 0, 256, 384, 640, 896, 1024, 1280)
NOTE_SCALE(locrianScale, "Locrian", true, 0, 128, 384, 640, 768, 1024, 1280)
NOTE_SCALE(melodicMinorScale, "Mel.Minor", true, 0, 256, 384, 640, 896, 1152, 1408)
NOTE_SCALE(suspendedScale, "Suspended", true, 0, 256, 640, 896, 1280)
NOTE_SCALE(hirajoshiScale, "Hirajoshi", true, 0, 256, 384, 896, 1024)
NOTE_SCALE(insenScale, "In-Sen", true, 0, 128, 640, 896, 1280)
NOTE_SCALE(iwatoScale, "Iwato", true, 0, 128, 640, 768, 1280)
NOTE_SCALE(persianScale, "Persian", true, 0, 128, 512, 640, 768, 1024, 1408)
NOTE_SCALE(neapolitanMinorScale, "Neap.Minor", true, 0, 128, 384, 640, 896, 1024, 1408)
NOTE_SCALE(enigmaticScale, "Enigmatic", true, 0, 128, 512, 768, 1024, 1280, 1408)

#undef ARRAY_SIZE
#undef NOTE_SCALE

static const VoltScale voltageScale("Voltage", 0.1f);

static const Scale *scales[] = {
    &semitoneScale,

    &majorScale,
    &minorScale,

    &majorBluesScale,
    &minorBluesScale,

    &majorPentatonicScale,
    &minorPentatonicScale,

    &folkScale,
    &japaneseScale,
    &gamelanScale,
    &gypsyScale,
    &arabianScale,
    &flamencoScale,
    &wholeToneScale,

    &tet5Scale,
    &tet7Scale,
    &tet19Scale,
    &tet22Scale,
    &tet24Scale,

    &voltageScale,

    &dorianScale,
    &phrygianScale,
    &lydianScale,
    &mixolydianScale,
    &aeolianScale,
    &locrianScale,
    &melodicMinorScale,
    &suspendedScale,
    &hirajoshiScale,
    &insenScale,
    &iwatoScale,
    &persianScale,
    &neapolitanMinorScale,
    &enigmaticScale
};

static const int BuiltinCount = sizeof(scales) / sizeof(Scale *);
static_assert(int(sizeof(scales) / sizeof(scales[0])) == Scale::MaxCount - CONFIG_USER_SCALE_COUNT, "Scale::MaxCount drifted from scales[]");
static_assert(CONFIG_USER_SCALE_COUNT == 4, "displayOrder[] assumes 4 user scale slots");
static const int UserCount = UserScale::userScales.size();

int Scale::Count = BuiltinCount + UserCount;

// Storage index layout (saved in projects, never reorder):
//   0..19  original built-ins, 20..23 user scales, 24..37 scales added later.
// Pickers step through displayOrder[] so scales appear grouped.
static const uint8_t displayOrder[] = {
    0,
    1, 24, 25, 26, 27, 28, 29, 2, 30,
    5, 6, 3, 4, 31, 32, 33, 34,
    7, 8, 9, 10, 11, 12, 13, 35, 36, 37,
    14, 15, 16, 17, 18,
    19,
    20, 21, 22, 23
};
static_assert(sizeof(displayOrder) == Scale::MaxCount, "displayOrder[] must list every scale once");

static int displayPosition(int index) {
    for (int i = 0; i < int(sizeof(displayOrder)); ++i) {
        if (displayOrder[i] == index) return i;
    }
    return 0;
}

int Scale::step(int index, int delta, bool allowDefault) {
    int minPos = allowDefault ? -1 : 0;
    int pos = index < 0 ? minPos : displayPosition(index);
    pos = std::max(minPos, std::min(Count - 1, pos + delta));
    return pos < 0 ? -1 : displayOrder[pos];
}

const Scale &Scale::get(int index) {
    // Never index out of bounds: clamp stray values (e.g. an unresolved -1).
    if (index < 0) index = 0;
    if (index >= Count) index = Count - 1;
    if (index < LegacyBuiltinCount) {
        return *scales[index];
    } else if (index < LegacyBuiltinCount + UserCount) {
        return UserScale::userScales[index - LegacyBuiltinCount];
    } else {
        return *scales[index - UserCount];
    }
}

const char *Scale::name(int index) {
    if (index >= LegacyBuiltinCount && index < LegacyBuiltinCount + UserCount) {
        switch (index - LegacyBuiltinCount) {
        case 0: return "User1";
        case 1: return "User2";
        case 2: return "User3";
        case 3: return "User4";
        }
        return nullptr;
    }
    return get(index).displayName();
}
