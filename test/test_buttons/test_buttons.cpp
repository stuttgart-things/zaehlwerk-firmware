// Tests of the button input path: what a press on "Punkt für Gegner" or "Undo"
// does to the game.

#include <unity.h>


#include "buttons.h"

using buttons::Action;
using buttons::Kind;
using buttons::Source;

void setUp() {}
void tearDown() {}

static buttons::Event press(char side, Kind k) {
  return {side, k, Source::Wired};
}

// A point was given at 1000 ms; the board looks at `now`.
static buttons::Board playing(uint32_t now, bool undoable = true) {
  return {false, false, undoable, 1000, now};
}

/* ---------- Punkt für Gegner ---------- */

static void a_point_goes_to_the_other_half() {
  const auto a = buttons::decide(press('A', Kind::PointForOpponent), playing(2000));
  TEST_ASSERT_EQUAL(Action::Point, a.action);
  TEST_ASSERT_EQUAL_CHAR('B', a.side);

  const auto b = buttons::decide(press('B', Kind::PointForOpponent), playing(2000));
  TEST_ASSERT_EQUAL(Action::Point, b.action);
  TEST_ASSERT_EQUAL_CHAR('A', b.side);
}

static void no_button_gives_its_own_half_a_point() {
  const char haelften[] = {'A', 'B'};
  for (char s : haelften) {
    const auto d = buttons::decide(press(s, Kind::PointForOpponent), playing(2000));
    TEST_ASSERT_TRUE(d.side != s);
  }
}

static void a_press_without_a_half_is_refused() {
  const auto p = buttons::decide(press(' ', Kind::PointForOpponent), playing(2000));
  TEST_ASSERT_EQUAL(Action::Refused, p.action);
  TEST_ASSERT_EQUAL_STRING("no_side", p.reason);

  const auto u = buttons::decide(press(' ', Kind::Undo), playing(2000));
  TEST_ASSERT_EQUAL(Action::Refused, u.action);
  TEST_ASSERT_EQUAL_STRING("no_side", u.reason);
}

static void a_point_after_the_game_starts_the_next() {
  const buttons::Board over{true, false, true, 1000, 2000};
  TEST_ASSERT_EQUAL(Action::StartGame,
                    buttons::decide(press('A', Kind::PointForOpponent), over).action);
}

static void linked_a_point_after_the_game_starts_nothing() {
  const buttons::Board over{true, true, true, 1000, 2000};
  const auto d = buttons::decide(press('A', Kind::PointForOpponent), over);
  TEST_ASSERT_EQUAL(Action::Refused, d.action);
  TEST_ASSERT_EQUAL_STRING("next_game_on_zaehlwerk", d.reason);
}

static void linked_a_point_during_the_game_is_a_point() {
  const buttons::Board linked{false, true, true, 1000, 2000};
  TEST_ASSERT_EQUAL(Action::Point,
                    buttons::decide(press('B', Kind::PointForOpponent), linked).action);
}

/* ---------- Undo ---------- */

static void undo_from_either_half_takes_back_the_last_point() {
  TEST_ASSERT_EQUAL(Action::Undo, buttons::decide(press('A', Kind::Undo), playing(2000)).action);
  TEST_ASSERT_EQUAL(Action::Undo, buttons::decide(press('B', Kind::Undo), playing(2000)).action);
}

static void undo_works_up_to_the_end_of_the_window() {
  const uint32_t ende = 1000 + buttons::UNDO_WINDOW_MS;
  TEST_ASSERT_EQUAL(Action::Undo, buttons::decide(press('B', Kind::Undo), playing(ende)).action);
}

static void undo_after_the_window_does_nothing() {
  const uint32_t danach = 1000 + buttons::UNDO_WINDOW_MS + 1;
  const auto d = buttons::decide(press('B', Kind::Undo), playing(danach));
  TEST_ASSERT_EQUAL(Action::Refused, d.action);
  TEST_ASSERT_EQUAL_STRING("undo_window_over", d.reason);
}

static void the_window_is_ten_seconds() {
  TEST_ASSERT_EQUAL_UINT32(10000, buttons::UNDO_WINDOW_MS);
}

static void a_second_undo_does_nothing() {
  // After an undo the board reports nothing undoable until the next point.
  const auto d = buttons::decide(press('A', Kind::Undo), playing(2000, false));
  TEST_ASSERT_EQUAL(Action::Refused, d.action);
  TEST_ASSERT_EQUAL_STRING("nothing_to_undo", d.reason);
}

static void undo_counts_across_the_millis_wrap() {
  // A point 2 s before millis() wrapped, undone 3 s after it: 5 s, inside.
  const buttons::Board b{false, false, true, 0xFFFFFFFFu - 1999u, 3000};
  TEST_ASSERT_EQUAL(Action::Undo, buttons::decide(press('A', Kind::Undo), b).action);
}

static void undo_still_works_after_the_match_point() {
  const buttons::Board over{true, false, true, 1000, 4000};
  TEST_ASSERT_EQUAL(Action::Undo, buttons::decide(press('B', Kind::Undo), over).action);
}

/* ---------- names in the log ---------- */

static void names_in_the_log() {
  TEST_ASSERT_EQUAL_STRING("point_for_opponent", buttons::kindName(Kind::PointForOpponent));
  TEST_ASSERT_EQUAL_STRING("undo", buttons::kindName(Kind::Undo));
  TEST_ASSERT_EQUAL_STRING("virtual", buttons::sourceName(Source::Virtual));
  TEST_ASSERT_EQUAL_STRING("espnow", buttons::sourceName(Source::EspNow));
  TEST_ASSERT_EQUAL_STRING("wired", buttons::sourceName(Source::Wired));
  TEST_ASSERT_EQUAL_STRING("point", buttons::actionName(Action::Point));
  TEST_ASSERT_EQUAL_STRING("start_game", buttons::actionName(Action::StartGame));
  TEST_ASSERT_EQUAL_STRING("undo", buttons::actionName(Action::Undo));
  TEST_ASSERT_EQUAL_STRING("new_game", buttons::actionName(Action::NewGame));
  TEST_ASSERT_EQUAL_STRING("refused", buttons::actionName(Action::Refused));
}

static void the_opponent_of_a_half() {
  TEST_ASSERT_EQUAL_CHAR('B', buttons::opponent('A'));
  TEST_ASSERT_EQUAL_CHAR('A', buttons::opponent('B'));
  TEST_ASSERT_EQUAL_CHAR(' ', buttons::opponent(' '));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(a_point_goes_to_the_other_half);
  RUN_TEST(no_button_gives_its_own_half_a_point);
  RUN_TEST(a_press_without_a_half_is_refused);
  RUN_TEST(a_point_after_the_game_starts_the_next);
  RUN_TEST(linked_a_point_after_the_game_starts_nothing);
  RUN_TEST(linked_a_point_during_the_game_is_a_point);
  RUN_TEST(undo_from_either_half_takes_back_the_last_point);
  RUN_TEST(undo_works_up_to_the_end_of_the_window);
  RUN_TEST(undo_after_the_window_does_nothing);
  RUN_TEST(the_window_is_ten_seconds);
  RUN_TEST(a_second_undo_does_nothing);
  RUN_TEST(undo_counts_across_the_millis_wrap);
  RUN_TEST(undo_still_works_after_the_match_point);
  RUN_TEST(names_in_the_log);
  RUN_TEST(the_opponent_of_a_half);
  return UNITY_END();
}
