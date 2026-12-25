#include <unity.h>
#include "../../src/mode/ScoreEvents.h"

static ScoreState S(int pl, int pr, int sl, int sr, bool leftServes = true) {
    ScoreState s = {pl, pr, sl, sr, leftServes};
    return s;
}

void test_unchanged_is_none() {
    TEST_ASSERT_EQUAL(ScoreEvent::None, classifyScoreChange(S(3, 4, 1, 0), S(3, 4, 1, 0)));
}

void test_serve_only_is_none() {
    TEST_ASSERT_EQUAL(ScoreEvent::None, classifyScoreChange(S(3, 4, 1, 0, true), S(3, 4, 1, 0, false)));
}

void test_point_left() {
    TEST_ASSERT_EQUAL(ScoreEvent::PointLeft, classifyScoreChange(S(3, 4, 0, 0), S(4, 4, 0, 0)));
}

void test_point_right() {
    TEST_ASSERT_EQUAL(ScoreEvent::PointRight, classifyScoreChange(S(3, 4, 0, 0), S(3, 5, 0, 0, false)));
}

void test_set_left_with_points_reset() {
    TEST_ASSERT_EQUAL(ScoreEvent::SetLeft, classifyScoreChange(S(24, 20, 0, 1), S(0, 0, 1, 1)));
}

void test_set_right_points_unchanged() {
    // Some clients send setsRight= before resetting the points.
    TEST_ASSERT_EQUAL(ScoreEvent::SetRight, classifyScoreChange(S(20, 25, 1, 1), S(20, 25, 1, 2)));
}

void test_match_left() {
    TEST_ASSERT_EQUAL(ScoreEvent::MatchLeft, classifyScoreChange(S(14, 12, 2, 2), S(0, 0, 3, 2)));
}

void test_match_right() {
    TEST_ASSERT_EQUAL(ScoreEvent::MatchRight, classifyScoreChange(S(20, 24, 0, 2), S(0, 0, 0, 3)));
}

void test_correction_decrement() {
    TEST_ASSERT_EQUAL(ScoreEvent::Correction, classifyScoreChange(S(5, 4, 0, 0), S(4, 4, 0, 0)));
}

void test_correction_jump() {
    TEST_ASSERT_EQUAL(ScoreEvent::Correction, classifyScoreChange(S(5, 4, 0, 0), S(7, 4, 0, 0)));
}

void test_correction_after_restart() {
    TEST_ASSERT_EQUAL(ScoreEvent::Correction, classifyScoreChange(S(0, 0, 0, 0), S(14, 12, 1, 1)));
}

void test_correction_both_points() {
    TEST_ASSERT_EQUAL(ScoreEvent::Correction, classifyScoreChange(S(5, 4, 0, 0), S(6, 5, 0, 0)));
}

void test_correction_set_decrement() {
    TEST_ASSERT_EQUAL(ScoreEvent::Correction, classifyScoreChange(S(0, 0, 2, 1), S(0, 0, 1, 1)));
}

void test_correction_both_sets() {
    TEST_ASSERT_EQUAL(ScoreEvent::Correction, classifyScoreChange(S(0, 0, 1, 1), S(0, 0, 2, 2)));
}

void test_no_pressure_mid_set() {
    TEST_ASSERT_EQUAL(Pressure::None, scorePressure(S(20, 18, 0, 0)));
}

void test_set_point_24_23() {
    TEST_ASSERT_EQUAL(Pressure::SetPointLeft, scorePressure(S(24, 23, 0, 0)));
}

void test_set_point_right_24_10() {
    TEST_ASSERT_EQUAL(Pressure::SetPointRight, scorePressure(S(10, 24, 1, 0)));
}

void test_no_set_point_at_deuce() {
    TEST_ASSERT_EQUAL(Pressure::None, scorePressure(S(24, 24, 0, 0)));
}

void test_set_point_extended() {
    TEST_ASSERT_EQUAL(Pressure::SetPointRight, scorePressure(S(27, 28, 1, 1)));
}

void test_no_set_point_tiebreak_score_in_normal_set() {
    TEST_ASSERT_EQUAL(Pressure::None, scorePressure(S(14, 13, 1, 2)));
}

void test_tie_break_match_point() {
    TEST_ASSERT_EQUAL(Pressure::MatchPointLeft, scorePressure(S(14, 13, 2, 2)));
}

void test_tie_break_match_point_right() {
    TEST_ASSERT_EQUAL(Pressure::MatchPointRight, scorePressure(S(3, 14, 2, 2)));
}

void test_match_point_in_set_four() {
    TEST_ASSERT_EQUAL(Pressure::MatchPointLeft, scorePressure(S(24, 20, 2, 1)));
}

void test_set_point_for_trailing_team() {
    // Right has 2 sets but left is the team at set point.
    TEST_ASSERT_EQUAL(Pressure::SetPointLeft, scorePressure(S(24, 22, 1, 2)));
}

void test_no_pressure_after_match() {
    TEST_ASSERT_EQUAL(Pressure::None, scorePressure(S(24, 0, 3, 1)));
}

int main(int argc, char** argv) {
    UNITY_BEGIN();
    RUN_TEST(test_unchanged_is_none);
    RUN_TEST(test_serve_only_is_none);
    RUN_TEST(test_point_left);
    RUN_TEST(test_point_right);
    RUN_TEST(test_set_left_with_points_reset);
    RUN_TEST(test_set_right_points_unchanged);
    RUN_TEST(test_match_left);
    RUN_TEST(test_match_right);
    RUN_TEST(test_correction_decrement);
    RUN_TEST(test_correction_jump);
    RUN_TEST(test_correction_after_restart);
    RUN_TEST(test_correction_both_points);
    RUN_TEST(test_correction_set_decrement);
    RUN_TEST(test_correction_both_sets);
    RUN_TEST(test_no_pressure_mid_set);
    RUN_TEST(test_set_point_24_23);
    RUN_TEST(test_set_point_right_24_10);
    RUN_TEST(test_no_set_point_at_deuce);
    RUN_TEST(test_set_point_extended);
    RUN_TEST(test_no_set_point_tiebreak_score_in_normal_set);
    RUN_TEST(test_tie_break_match_point);
    RUN_TEST(test_tie_break_match_point_right);
    RUN_TEST(test_match_point_in_set_four);
    RUN_TEST(test_set_point_for_trailing_team);
    RUN_TEST(test_no_pressure_after_match);
    return UNITY_END();
}
