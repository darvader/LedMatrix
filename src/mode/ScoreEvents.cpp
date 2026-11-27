#include "ScoreEvents.h"

bool sameScore(const ScoreState& a, const ScoreState& b) {
    return a.pl == b.pl && a.pr == b.pr && a.sl == b.sl && a.sr == b.sr;
}

ScoreEvent classifyScoreChange(const ScoreState& prev, const ScoreState& next) {
    if (sameScore(prev, next)) return ScoreEvent::None;

    const int dsl = next.sl - prev.sl;
    const int dsr = next.sr - prev.sr;

    // A set won takes priority over the points being reset in the same packet.
    if (dsl == 1 && dsr == 0) {
        return next.sl >= ScoreRules::SETS_TO_WIN ? ScoreEvent::MatchLeft : ScoreEvent::SetLeft;
    }
    if (dsr == 1 && dsl == 0) {
        return next.sr >= ScoreRules::SETS_TO_WIN ? ScoreEvent::MatchRight : ScoreEvent::SetRight;
    }
    if (dsl != 0 || dsr != 0) return ScoreEvent::Correction;

    const int dpl = next.pl - prev.pl;
    const int dpr = next.pr - prev.pr;
    if (dpl == 1 && dpr == 0) return ScoreEvent::PointLeft;
    if (dpr == 1 && dpl == 0) return ScoreEvent::PointRight;
    return ScoreEvent::Correction;
}

Pressure scorePressure(const ScoreState& s) {
    // A finished match has no pressure left.
    if (s.sl >= ScoreRules::SETS_TO_WIN || s.sr >= ScoreRules::SETS_TO_WIN) return Pressure::None;

    const bool tieBreak = s.sl + s.sr == 2 * (ScoreRules::SETS_TO_WIN - 1);
    const int target = tieBreak ? ScoreRules::POINTS_TIE_BREAK : ScoreRules::POINTS_PER_SET;

    if (s.pl >= target - 1 && s.pl > s.pr) {
        return s.sl == ScoreRules::SETS_TO_WIN - 1 ? Pressure::MatchPointLeft : Pressure::SetPointLeft;
    }
    if (s.pr >= target - 1 && s.pr > s.pl) {
        return s.sr == ScoreRules::SETS_TO_WIN - 1 ? Pressure::MatchPointRight : Pressure::SetPointRight;
    }
    return Pressure::None;
}
