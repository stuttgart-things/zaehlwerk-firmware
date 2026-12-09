#pragma once

#include <stdint.h>

// One way in for every button, whatever it is made of (#56).
//
// A press arrives as an Event — which half, which kind of button, from where —
// and decide() says what it does to the game. The scoring code consumes only
// that and never learns whether the press came from the board's page, a radio
// button (#58) or a wire. A fourth kind of button is a new Source and nothing
// else.
//
// Every player has two buttons at their own half:
//
//   "Punkt für Gegner"  gives the OTHER half a point. Nobody can give themselves
//                       one: a point is conceded, the way it is at a table
//                       anyway, which also takes away any reason to cheat.
//   "Undo"              takes back the last point, whoever got it and whether a
//                       piezo or a button gave it — but only within
//                       UNDO_WINDOW_MS of it, and only that one point. A second
//                       press does nothing; going further back is a correction
//                       on the board's page.
//
// No Arduino underneath, so `pio test -e native` reaches all of it.
namespace buttons {

// How long after a point its undo still works.
#ifndef ZW_UNDO_WINDOW_MS
#define ZW_UNDO_WINDOW_MS 10000
#endif
constexpr uint32_t UNDO_WINDOW_MS = ZW_UNDO_WINDOW_MS;

enum class Kind : uint8_t { PointForOpponent, Undo };

enum class Source : uint8_t { Virtual, EspNow, Wired };

const char *kindName(Kind k);        // point_for_opponent | undo
const char *sourceName(Source s);    // virtual | espnow | wired

// The other half. Anything that is not 'A' or 'B' has none and gets ' '.
char opponent(char side);

struct Event {
  // 'A' or 'B', the table half the button sits at — the half of the player who
  // pressed it, not the half that gets the point.
  char side;
  Kind kind;
  Source source;
};

enum class Action : uint8_t {
  Point,      // a point for Decision::side
  StartGame,  // a press after the game is over starts the next one
  Undo,       // take back the last point
  NewGame,    // start over; only the page's correction does this, never a button
  Refused,    // nothing happens; `reason` says why
};

const char *actionName(Action a);  // point | start_game | undo | new_game | refused

// What the board is doing, as far as a button is concerned.
struct Board {
  bool gameOver;  // the game is won and no new one has started
  // Joined to a match at zaehlwerk-api (#71). The score is zaehlwerk's then,
  // and zaehlwerk has no door for a table to start a new game. So while linked
  // a button never starts a game; the next one starts on zaehlwerk.
  bool linked;
  // The last thing that changed the score was a point that has not been taken
  // back. False after an undo, a new game, and before the first point.
  bool undoable;
  uint32_t lastPointMs;  // millis() when that point was given
  uint32_t nowMs;        // millis() now; differences survive the wrap at 49 days
};

struct Decision {
  Action action;
  char side;           // for Point: the half that gets it; ' ' otherwise
  const char *reason;  // empty unless refused
};

Decision decide(const Event &e, const Board &b);

}  // namespace buttons
