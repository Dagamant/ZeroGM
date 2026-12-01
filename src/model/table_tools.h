/*
 * SPDX-License-Identifier: MIT
 *
 * M2 table tools: countdown timers and stopwatches, counters (hit points,
 * torches, ammo...) and a round / initiative tracker.
 *
 * Pure code: no LVGL. Times are wall-clock milliseconds passed in by the
 * caller, so timers keep counting while the screen is closed or the app is
 * off, and tests can drive the clock.
 */

#pragma once

#include "json.h"
#include "random.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace model::table {

using Millis = std::int64_t;

constexpr Millis kSecond = 1000;
constexpr Millis kMinute = 60 * kSecond;
constexpr Millis kHour = 60 * kMinute;
constexpr Millis kMaxDuration = 100 * kHour;

// Name of the save file in the data store.
constexpr const char* kStoreName = "timers";
// Wall clock in milliseconds since the epoch.
Millis wall_clock_now();

// ---------------------------------------------------------------------------
// Durations

// Accepts "90s", "10m", "1h30m", "1h 30m 15s", "1:30" (m:ss), "1:00:00"
// (h:mm:ss) and a bare number, which means minutes ("10" = 10 minutes).
// Returns std::nullopt for anything else, zero, or more than 100 hours.
std::optional<Millis> parse_duration(const std::string& text);

// "0:07", "12:30", "1:02:03". Rounds up to the next second, so a countdown
// shows 0:00 only when it has really ended.
std::string format_duration(Millis ms);
// Short form for list rows and prompts: "90s", "10m", "1h 30m".
std::string describe_duration(Millis ms);

// ---------------------------------------------------------------------------
// Timers

enum class TimerKind { Countdown, Stopwatch };

struct Timer {
    std::string name;
    TimerKind kind{TimerKind::Countdown};
    Millis duration{0};     // countdown length
    Millis banked{0};       // time counted before the current run
    Millis started_at{0};   // wall clock when started, 0 while stopped
    bool alerted{false};    // the end of the countdown was announced
    std::string sound;      // alarm sound id, empty: the default sound

    bool running() const { return started_at != 0; }
    bool is_countdown() const { return kind == TimerKind::Countdown; }
    Millis elapsed(Millis now) const;
    // Countdown: time left (never below 0). Stopwatch: time counted.
    Millis shown(Millis now) const;
    bool finished(Millis now) const;
    // 0..1 for a countdown, 0 for a stopwatch.
    double progress(Millis now) const;

    void start(Millis now);
    void pause(Millis now);
    // Start / pause. A finished countdown is reset instead.
    void toggle(Millis now);
    void reset();
    // Countdown: changes the time left (and the length). Stopwatch: changes
    // the time counted. Never goes below zero.
    void adjust(Millis delta, Millis now);
    void set_duration(Millis duration);
};

struct TimerTemplate {
    const char* label;
    const char* name;
    TimerKind kind;
    Millis duration;  // 0: ask for one
};
const std::vector<TimerTemplate>& timer_templates();

// ---------------------------------------------------------------------------
// Alarm sounds

struct AlarmSound {
    const char* id;     // saved in timers.json
    const char* label;  // shown in the picker
};
// "none" is silent. Files are assets/audio/alarm-<id>.wav.
const std::vector<AlarmSound>& alarm_sounds();
const AlarmSound* find_alarm_sound(const std::string& id);
constexpr const char* kDefaultAlarmSound = "beeps";
// Asset-relative file for a sound id, e.g. "audio/alarm-bell.wav". Empty for
// "none" and unknown ids.
std::string alarm_sound_file(const std::string& id);

// A countdown that has reached zero while running and was not announced yet.
// The background alarm service uses this to ring when ZeroGM is closed.
struct DueAlarm {
    std::string key;    // stable for one run of one timer
    std::string name;
    std::string sound;  // resolved sound id, never empty
};

// ---------------------------------------------------------------------------
// Counters

struct Counter {
    std::string name;
    int value{0};
    int start{0};                // value restored by reset()
    int step{1};
    std::optional<int> min;
    std::optional<int> max;

    int clamp(int v) const;
    void set(int v) { value = clamp(v); }
    void adjust(int delta) { set(value + delta); }
    void reset() { value = clamp(start); }
    // 0..1 when both min and max are set, otherwise std::nullopt.
    std::optional<double> fraction() const;
};

struct CounterTemplate {
    const char* label;
    Counter counter;
};
const std::vector<CounterTemplate>& counter_templates();

// What the user typed into "set value": "7" sets, "+3" / "-5" adjust, and
// dice work too: "-2d6", "+1d8+2", "4d6kh3".
struct CounterEntry {
    bool ok{false};
    bool relative{false};
    int amount{0};
    std::string detail;  // e.g. "2d6: [4, 3]" for dice, empty for numbers
    std::string error;
};
CounterEntry parse_counter_entry(const std::string& text, services::Random& random);
// Applies an entry to a counter. Returns the change in value.
int apply_counter_entry(Counter& counter, const CounterEntry& entry);

// A whole number or a dice formula ("15", "d20+2"). Rolls the dice.
std::optional<int> roll_number(const std::string& text, services::Random& random, std::string* error = nullptr);

// ---------------------------------------------------------------------------
// Rounds and initiative

struct Combatant {
    std::string name;
    int initiative{0};
};

class Tracker {
public:
    static constexpr std::size_t kMaxCombatants = 40;

    int round() const { return round_; }
    std::size_t turn() const { return turn_; }
    const std::vector<Combatant>& order() const { return order_; }
    const Combatant* current() const;
    const Combatant* next_up() const;
    // False until the first next(). Before that, adding or re-ordering
    // keeps the turn on whoever is first in the order.
    bool started() const { return started_; }

    // Keeps the order sorted by initiative, high first; ties keep the order
    // they were added in. The current turn stays with the same combatant.
    // Returns the new index, or std::nullopt when the list is full.
    std::optional<std::size_t> add(Combatant combatant);
    void remove(std::size_t index);
    // Returns the combatant's new index.
    std::size_t set_initiative(std::size_t index, int initiative);
    void rename(std::size_t index, std::string name);
    void clear();

    // Moves to the next turn. Returns true when a new round started.
    bool next();
    // Moves back one turn, into the previous round when needed. Does nothing
    // at the first turn of round 1.
    void previous();
    // Back to round 1, first in the order.
    void restart();

    services::Json to_json() const;
    static Tracker from_json(const services::Json& json);

private:
    std::size_t insert_sorted(Combatant combatant);

    std::vector<Combatant> order_;
    std::size_t turn_{0};
    int round_{1};
    bool started_{false};
};

// ---------------------------------------------------------------------------
// Everything together, saved as one file.

class TableTools {
public:
    static constexpr std::size_t kMaxTimers = 30;
    static constexpr std::size_t kMaxCounters = 40;

    std::vector<Timer>& timers() { return timers_; }
    const std::vector<Timer>& timers() const { return timers_; }
    std::vector<Counter>& counters() { return counters_; }
    const std::vector<Counter>& counters() const { return counters_; }
    Tracker& tracker() { return tracker_; }
    const Tracker& tracker() const { return tracker_; }

    bool add_timer(Timer timer);
    bool add_counter(Counter counter);
    void remove_timer(std::size_t index);
    void remove_counter(std::size_t index);

    // Countdowns that have reached zero and were not announced yet. Stops
    // them at 0:00 and marks them alerted, so each one is returned once.
    std::vector<DueAlarm> collect_finished(Millis now);
    std::size_t running_count() const;
    // Sound id for a timer: its own, or the default. Never empty.
    std::string sound_for(const Timer& timer) const;
    // Countdowns that reached zero while running and are not alerted yet.
    // Does not change anything.
    std::vector<DueAlarm> due_alarms(Millis now) const;
    // Wall-clock time of the next countdown end, if any is running.
    std::optional<Millis> next_alarm_at() const;

    // Tab and selections, so the screen opens where it was left.
    int tab{0};
    std::size_t timer_selected{0};
    std::size_t counter_selected{0};
    std::size_t combatant_selected{0};
    bool muted{false};
    std::string default_sound{kDefaultAlarmSound};

    services::Json to_json() const;
    // Bad or unknown fields are skipped.
    static TableTools from_json(const services::Json& json);
    static TableTools with_defaults();

private:
    std::vector<Timer> timers_;
    std::vector<Counter> counters_;
    Tracker tracker_;
};

// A name not used yet in the list: "Goblin" -> "Goblin 2", "Goblin 2" -> "Goblin 3".
std::string next_copy_name(const std::string& name, const std::vector<std::string>& taken);

} // namespace model::table
