#ifndef SCORE_EVENTS_H
#define SCORE_EVENTS_H

// Pure volleyball score logic, kept free of Arduino and display dependencies
// so it can be unit tested natively.

struct ScoreState {
    int pl;          // points left
    int pr;          // points right
    int sl;          // sets left
    int sr;          // sets right
    bool leftServes;
};

enum class ScoreEvent {
    None,        // score unchanged (the serve may still have changed)
    PointLeft,
    PointRight,
    SetLeft,
    SetRight,
    MatchLeft,
    MatchRight,
    Correction   // any other change: decrement, jump, reset, restart mid-match
};

enum class Pressure {
    None,
    SetPointLeft,
    SetPointRight,
    MatchPointLeft,
    MatchPointRight
};

namespace ScoreRules {
constexpr int SETS_TO_WIN = 3;       // best of 5
constexpr int POINTS_PER_SET = 25;
constexpr int POINTS_TIE_BREAK = 15; // 5th set
}

ScoreEvent classifyScoreChange(const ScoreState& prev, const ScoreState& next);
Pressure scorePressure(const ScoreState& state);
bool sameScore(const ScoreState& a, const ScoreState& b);

#endif // SCORE_EVENTS_H
