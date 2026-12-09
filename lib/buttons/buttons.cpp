#include "buttons.h"

namespace buttons {

const char *kindName(Kind k) {
  return k == Kind::Undo ? "undo" : "point_for_opponent";
}

const char *sourceName(Source s) {
  switch (s) {
    case Source::Virtual: return "virtual";
    case Source::EspNow:  return "espnow";
    default:              return "wired";
  }
}

const char *actionName(Action a) {
  switch (a) {
    case Action::Point:     return "point";
    case Action::StartGame: return "start_game";
    case Action::Undo:      return "undo";
    case Action::NewGame:   return "new_game";
    default:                return "refused";
  }
}

char opponent(char side) {
  if (side == 'A') return 'B';
  if (side == 'B') return 'A';
  return ' ';
}

Decision decide(const Event &e, const Board &b) {
  // Both buttons belong to a half. A press that cannot say whose it is would
  // give a point to nobody in particular, or let anyone take one back.
  if (e.side != 'A' && e.side != 'B') return {Action::Refused, ' ', "no_side"};

  if (e.kind == Kind::Undo) {
    if (!b.undoable) return {Action::Refused, ' ', "nothing_to_undo"};
    // Unsigned subtraction, so a millis() that wrapped in between still gives
    // the right age.
    if (b.nowMs - b.lastPointMs > UNDO_WINDOW_MS)
      return {Action::Refused, ' ', "undo_window_over"};
    // Also after the game is won: taking back the match point is exactly what
    // somebody who just conceded one point too many reaches for.
    return {Action::Undo, ' ', ""};
  }

  if (!b.gameOver) return {Action::Point, opponent(e.side), ""};
  // A point after the game is won has nowhere to go. Unlinked it is the
  // natural way to begin the next one; linked, the next game is zaehlwerk's.
  if (b.linked) return {Action::Refused, ' ', "next_game_on_zaehlwerk"};
  return {Action::StartGame, ' ', ""};
}

}  // namespace buttons
