#include "UnitTest.h"

#include "apps/sequencer/model/Scale.h"

#include <cstring>

UNIT_TEST("ScaleOrder") {

    CASE("storage_indices_are_stable") {
        static const char *legacy[] = {
            "Semitones", "Major", "H.Minor", "Major Blues", "Minor Blues",
            "Major Pent.", "Minor Pent.", "Folk", "Japanese", "Gamelan",
            "Gypsy", "Arabian", "Flamenco", "Whole Tone",
            "5-tet", "7-tet", "19-tet", "22-tet", "24-tet", "Voltage",
            "User1", "User2", "User3", "User4"
        };
        for (int i = 0; i < 24; ++i) {
            expectTrue(std::strcmp(Scale::name(i), legacy[i]) == 0);
        }
        expectEqual(Scale::Count, 38);
    }

    CASE("new_scales_have_expected_note_counts") {
        static const int counts[] = { 7, 7, 7, 7, 7, 7, 7, 5, 5, 5, 5, 7, 7, 7 };
        for (int i = 0; i < 14; ++i) {
            expectEqual(Scale::get(24 + i).notesPerOctave(), counts[i]);
        }
    }

    CASE("natural_minor_third_is_three_semitones") {
        // Aeolian is the 5th new scale (index 28); degree 2 is a minor third.
        expectTrue(std::fabs(Scale::get(28).noteToVolts(2) - 3.f / 12.f) < 1e-4f);
    }

    CASE("step_visits_every_scale_once_without_default") {
        bool seen[64] = {};
        int index = Scale::step(0, 0, false);
        seen[index] = true;
        for (int i = 1; i < Scale::Count; ++i) {
            int next = Scale::step(index, 1, false);
            expectTrue(next != index);
            expectTrue(!seen[next]);
            seen[next] = true;
            index = next;
        }
        for (int i = 0; i < Scale::Count; ++i) {
            expectTrue(seen[i]);
        }
        expectEqual(Scale::step(index, 1, false), index);
        for (int i = 1; i < Scale::Count; ++i) {
            index = Scale::step(index, -1, false);
        }
        expectEqual(index, 0);
        expectEqual(Scale::step(index, -1, false), 0);
    }

    CASE("step_default_is_a_stop_before_first") {
        expectEqual(Scale::step(-1, 1, true), 0);
        expectEqual(Scale::step(0, -1, true), -1);
        expectEqual(Scale::step(-1, -1, true), -1);
        expectEqual(Scale::step(-1, 0, true), -1);
        expectEqual(Scale::step(-1, 0, false), 0);
    }

    CASE("step_follows_grouped_order") {
        // Major -> Dorian -> Phrygian, not index order.
        expectEqual(Scale::step(1, 1, false), 24);
        expectEqual(Scale::step(24, 1, false), 25);
        // Last stop is User4.
        int last = 0;
        for (int i = 0; i < Scale::Count; ++i) last = Scale::step(last, 1, false);
        expectEqual(last, 23);
    }
}
