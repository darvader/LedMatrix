#ifndef NEW_YEAR_COUNTDOWN_H
#define NEW_YEAR_COUNTDOWN_H

#include <stdint.h>

// Where the New Year's Eve clock is in its program at a given local time.
struct NewYearCountdown {
    static constexpr uint32_t NONE = 0xFFFFFFFFul;
    static constexpr uint32_t PARTY_S = 600;      // the fireworks after midnight
    static constexpr uint32_t REHEARSAL_S = 300;  // on other days: every five minutes
    static constexpr uint32_t REHEARSAL_COUNT_S = 10;
    static constexpr uint32_t REHEARSAL_PARTY_S = 40;

    uint16_t year = 0;       // the year to celebrate, 0 = the date is not known yet
    uint32_t before = NONE;  // seconds to go
    uint32_t after = NONE;   // seconds since it began, while the party lasts
    bool real = false;       // 31 December, not a rehearsal

    static NewYearCountdown at(int year, int month, int day, uint32_t secondOfDay) {
        NewYearCountdown result;
        // Before the first answer from the time server the clock starts in 1970,
        // on New Year's Day of all days.
        if (year < 2024) return result;
        result.year = month == 1 ? year : year + 1;

        const uint32_t step = secondOfDay % REHEARSAL_S;
        if (month == 12 && day == 31) {
            result.real = true;
            result.before = SECONDS_PER_DAY - secondOfDay;
        } else if (month == 1 && day == 1) {
            // The new year is here: only the greeting comes back, no countdown.
            if (secondOfDay < PARTY_S) {
                result.after = secondOfDay;
            } else if (step < REHEARSAL_PARTY_S) {
                result.after = step;
            }
        } else if (secondOfDay >= REHEARSAL_S && step < REHEARSAL_PARTY_S) {
            result.after = step;
        } else if (secondOfDay < SECONDS_PER_DAY - REHEARSAL_S &&
                   REHEARSAL_S - step <= REHEARSAL_COUNT_S) {
            // Not at midnight, because the next day may be the real one.
            result.before = REHEARSAL_S - step;
        }
        return result;
    }

private:
    static constexpr uint32_t SECONDS_PER_DAY = 86400;
};

#endif // NEW_YEAR_COUNTDOWN_H
