// The parent's remote: what it knows about the wands, what its keys do on
// each screen, and what it broadcasts. No screen or radio in here.
//
// Keys everywhere: up and down move the marker, press chooses, left goes back
// one level, a long press goes home. After 30 s without a key it goes home.
//
//   Home                       Menu                   A wand
//   A snow   together  92%     > Effect: snow         > Effect: snow
//   B snow   together  88%       Everyone together      Together: yes
//   C fire   solo      75%       Light: normal          Colour: yellow
//                                Show!                  Star: as effect
//   press: menu                  Auto change: off       Find it
//                                Wand A ...             Name: A
#pragma once
#include <cstddef>
#include <cstdint>

#include "protocol.h"

constexpr uint8_t REMOTE_MAX_WANDS = 6;
constexpr uint32_t REMOTE_LOST_MS = 10000;     // a wand not heard this long is "lost"
constexpr uint32_t REMOTE_STATE_MS = 1000;     // how often the State goes out
constexpr uint32_t REMOTE_IDLE_MS = 30000;     // no key this long: back to the home screen
constexpr uint32_t REMOTE_FEEDBACK_MS = 2000;  // how long the bottom line says what was sent
constexpr uint8_t REMOTE_LOW_PERCENT = 20;     // below this the percentage blinks
constexpr uint32_t REMOTE_OWN_CHOICE_MS = 3000;  // a choice made here stands this long against another remote
constexpr uint32_t REMOTE_NEXT_MS = 2000;      // a second "next effect" this soon steps on from the first
constexpr uint32_t REMOTE_LAMP_PERIOD_MS = 2000;  // the status light repeats this often
constexpr uint32_t REMOTE_LAMP_FLASH_MS = 60;     // how long one flash lasts
constexpr uint32_t REMOTE_LAMP_SECOND_MS = 250;   // when the second flash starts
constexpr uint32_t REMOTE_LAMP_SENT_MS = 300;     // how long it stays on when something is sent
constexpr size_t REMOTE_LINE = 32;             // room for one line of the screen
constexpr uint8_t REMOTE_LINES = 5;

// ButtonA, B and C are the three buttons under the M5Stack's screen, left to
// right. On the home screen they are shortcuts: everyone together, the show,
// the next effect for all wands. On every other screen: back, home, choose.
enum class RemoteKey { Up, Down, Left, Press, LongPress, ButtonA, ButtonB, ButtonC };

// The facts of what is on the screen, for a remote that draws its own way.
enum class RemoteScreen : uint8_t { Home, Menu, Effects, Wand, Name };
constexpr uint8_t REMOTE_VIEW_ROWS = 12;  // the longest list: five fixed menu rows and six wands
constexpr size_t REMOTE_TEXT = 20;

struct RemoteWandView {
  char who[4];           // its letter, or the end of its address
  uint8_t effect;        // while lost: what it was doing
  bool solo;
  uint8_t pct;           // 0 .. 100
  uint8_t colour;        // palette index
  bool lost;             // not heard for REMOTE_LOST_MS
  uint16_t lostSeconds;  // at most 999
  bool low;              // the cell is below REMOTE_LOW_PERCENT
};

struct RemoteRowView {
  char name[REMOTE_TEXT];
  char value[REMOTE_TEXT];  // empty for a row that only does something
  int8_t colour;            // a palette index to show with the row, or -1
  bool lost;                // a wand's row in the menu, of a wand that is lost
};

struct RemoteView {
  RemoteScreen screen;
  char title[REMOTE_LINE];  // empty on the home screen
  int8_t titleColour;       // the chosen wand's colour on its own screens, or -1
  int16_t titlePct;         // the chosen wand's cell on its own screen, or -1
  RemoteRowView rows[REMOTE_VIEW_ROWS];  // Menu, Effects and Wand
  uint8_t rowCount;
  uint8_t cursor;
  RemoteWandView wands[REMOTE_MAX_WANDS];  // always, in home-screen order
  uint8_t wandCount;
  char letter;              // on the Name screen
  bool wandGone;            // the Wand screen of a wand that is no longer known
  char sent[REMOTE_LINE];   // what was just sent; empty after REMOTE_FEEDBACK_MS
  bool justSent;            // within REMOTE_LAMP_SENT_MS of sending
  uint8_t light;
  uint8_t autoMinutes;
};

class RemoteModel {
 public:
  void onHeartbeat(const uint8_t from[6], const Heartbeat& hb, uint32_t nowMs);
  // The State of another remote (the main one and the backup can both be
  // on). The remote on which the parent last chose wins: this one takes the
  // other's light setting and automatic change over and repeats them, and
  // what the wands say no longer changes them. For REMOTE_OWN_CHOICE_MS after
  // a choice made here, the other remote is not listened to: its old message
  // may still be on its way.
  void onState(const StateMsg& s, uint32_t nowMs);
  void key(RemoteKey k, uint32_t nowMs);
  // Call every pass of the loop: goes home after REMOTE_IDLE_MS without a key.
  void tick(uint32_t nowMs);
  // The next message to broadcast now, if there is one: a command (three
  // times), or the State (once a second, once the remote knows what to say).
  bool nextOutgoing(uint32_t nowMs, Message& out);
  void view(uint32_t nowMs, RemoteView& out) const;
  // The five lines to show. On the home screen a wand's line has its columns
  // separated by tabs (who, effect, mode, percentage), for the board to place.
  void screen(uint32_t nowMs, char lines[REMOTE_LINES][REMOTE_LINE]) const;

  // The status light. One short flash every two seconds: the remote is on and
  // every wand is heard. Two flashes: look at the screen (a wand is lost, a
  // cell is low, or no wand is heard). On for a moment: something was sent.
  bool lamp(uint32_t nowMs) const;

  bool onHome() const { return screen_ == Screen::Home; }
  uint8_t wandCount() const { return count_; }
  uint8_t light() const { return light_; }
  uint8_t autoMinutes() const { return autoMinutes_; }

 private:
  enum class Screen { Home, Menu, Effects, Wand, Name };
  struct Row {
    uint8_t mac[6];
    Heartbeat hb;
    uint32_t lastHeardMs;
  };
  void send(Cmd cmd, uint8_t arg, const uint8_t target[6], uint32_t nowMs);
  void say(uint32_t nowMs, const char* format, ...);
  void move(uint8_t& cursor, uint8_t items, bool up);
  void press(uint32_t nowMs);
  void button(RemoteKey k, uint32_t nowMs);  // ButtonA, B or C
  void back();
  const Row* chosen() const;       // the wand whose screen is open
  uint8_t groupEffect() const;     // what the wands that are together show
  void who(const Row& r, char* out, size_t n) const;  // its letter, or the end of its address

  // In the order of the screen: named wands by letter, then the rest by address.
  Row rows_[REMOTE_MAX_WANDS];
  uint8_t count_ = 0;

  Screen screen_ = Screen::Home;
  uint8_t menuCursor_ = 0;
  uint8_t effectCursor_ = 0;
  uint8_t wandCursor_ = 0;
  bool effectsForWand_ = false;  // the effect list was opened from a wand's screen
  uint8_t chosenMac_[6] = {};
  char letter_ = 'A';
  bool keySeen_ = false;
  uint32_t lastKeyMs_ = 0;

  char feedback_[REMOTE_LINE] = "";
  bool feedbackOn_ = false;
  uint32_t feedbackMs_ = 0;

  // What the State says. After a restart the remote takes these from the
  // first wand it hears, so that it does not undo what was set.
  uint8_t light_ = LIGHT_NORMAL;
  uint8_t autoMinutes_ = 0;
  bool parentChose_ = false;  // light or automatic change were chosen: on this remote, or on another one it heard
  bool choseHere_ = false;    // ... on this remote, at choseHereMs_
  uint32_t choseHereMs_ = 0;
  bool stateSentOnce_ = false;
  uint32_t stateSentMs_ = 0;

  // The last "next effect": the wands need a moment to say that they changed.
  bool steppedOnce_ = false;
  uint8_t steppedTo_ = 0;
  uint32_t steppedMs_ = 0;

  uint16_t nextId_ = 1;
  Command pending_ = {};
  uint8_t pendingLeft_ = 0;
  uint32_t pendingNextMs_ = 0;
};
