#include "table_tools.h"

#include <doctest/doctest.h>

using namespace model::table;

TEST_CASE("parse_duration understands the usual forms") {
    CHECK(parse_duration("10") == 10 * kMinute);
    CHECK(parse_duration("90s") == 90 * kSecond);
    CHECK(parse_duration("10m") == 10 * kMinute);
    CHECK(parse_duration("1h30m") == 90 * kMinute);
    CHECK(parse_duration("1h 30m 15s") == 90 * kMinute + 15 * kSecond);
    CHECK(parse_duration(" 2 min ") == 2 * kMinute);
    CHECK(parse_duration("1:30") == 90 * kSecond);
    CHECK(parse_duration("1:00:00") == kHour);
    CHECK(parse_duration("0:05") == 5 * kSecond);
    CHECK(parse_duration("1H") == kHour);
}

TEST_CASE("parse_duration rejects nonsense") {
    CHECK_FALSE(parse_duration(""));
    CHECK_FALSE(parse_duration("0"));
    CHECK_FALSE(parse_duration("abc"));
    CHECK_FALSE(parse_duration("1:75"));
    CHECK_FALSE(parse_duration("1:5"));
    CHECK_FALSE(parse_duration("1:2:3:4"));
    CHECK_FALSE(parse_duration("10x"));
    CHECK_FALSE(parse_duration("30m 1h"));
    CHECK_FALSE(parse_duration("-5"));
    CHECK_FALSE(parse_duration("101h"));
}

TEST_CASE("format and describe durations") {
    CHECK(format_duration(0) == "0:00");
    CHECK(format_duration(1) == "0:01");  // rounds up: 0:00 only at the end
    CHECK(format_duration(59 * kSecond) == "0:59");
    CHECK(format_duration(12 * kMinute + 30 * kSecond) == "12:30");
    CHECK(format_duration(kHour + 2 * kMinute + 3 * kSecond) == "1:02:03");
    CHECK(describe_duration(90 * kSecond) == "1m 30s");
    CHECK(describe_duration(kHour) == "1h");
    CHECK(describe_duration(0) == "0s");
}

TEST_CASE("countdown runs on the wall clock and pauses") {
    Timer t;
    t.name = "Torch";
    t.duration = 10 * kSecond;
    const Millis t0 = 1'000'000;
    CHECK(t.shown(t0) == 10 * kSecond);
    t.start(t0);
    CHECK(t.running());
    CHECK(t.shown(t0 + 3 * kSecond) == 7 * kSecond);
    t.pause(t0 + 3 * kSecond);
    CHECK_FALSE(t.running());
    CHECK(t.shown(t0 + 100 * kSecond) == 7 * kSecond);
    t.start(t0 + 100 * kSecond);
    CHECK_FALSE(t.finished(t0 + 106 * kSecond));
    CHECK(t.finished(t0 + 107 * kSecond));
    CHECK(t.shown(t0 + 200 * kSecond) == 0);
    CHECK(t.progress(t0 + 200 * kSecond) == doctest::Approx(1.0));
}

TEST_CASE("clock set back never shows negative time") {
    Timer t;
    t.kind = TimerKind::Stopwatch;
    t.start(5000);
    CHECK(t.elapsed(1000) == 0);
}

TEST_CASE("toggle on a finished countdown resets it") {
    Timer t;
    t.duration = kSecond;
    t.start(1000);
    CHECK(t.finished(5000));
    t.toggle(5000);
    CHECK_FALSE(t.running());
    CHECK(t.shown(5000) == kSecond);
}

TEST_CASE("adjusting a countdown changes the time left") {
    Timer t;
    t.duration = 5 * kMinute;
    t.start(1000);
    const Millis now = 1000 + 2 * kMinute;
    t.adjust(kMinute, now);
    CHECK(t.shown(now) == 4 * kMinute);
    t.adjust(-10 * kMinute, now);
    CHECK(t.shown(now) == kSecond);  // keeps one second
    CHECK_FALSE(t.finished(now));
}

TEST_CASE("adjusting a stopwatch changes the time counted") {
    Timer t;
    t.kind = TimerKind::Stopwatch;
    t.start(1000);
    t.adjust(kMinute, 1000 + kSecond);
    CHECK(t.running());
    CHECK(t.shown(1000 + kSecond) == kMinute + kSecond);
    t.adjust(-10 * kMinute, 1000 + kSecond);
    CHECK(t.shown(1000 + kSecond) == 0);
}

TEST_CASE("collect_finished reports each countdown once and stops it") {
    TableTools tools;
    Timer a;
    a.name = "A";
    a.duration = kSecond;
    a.start(1000);
    Timer b;
    b.name = "B";
    b.duration = kMinute;
    b.start(1000);
    tools.add_timer(a);
    tools.add_timer(b);
    CHECK(tools.collect_finished(1500).empty());
    const auto done = tools.collect_finished(3000);
    REQUIRE(done.size() == 1);
    CHECK(done[0].name == "A");
    CHECK_FALSE(tools.timers()[0].running());
    CHECK(tools.timers()[0].shown(99999) == 0);
    CHECK(tools.collect_finished(5000).empty());
    CHECK(tools.running_count() == 1);
}

TEST_CASE("counters clamp, step and reset") {
    Counter hp{"HP", 10, 10, 1, 0, 10};
    hp.adjust(-4);
    CHECK(hp.value == 6);
    hp.adjust(-20);
    CHECK(hp.value == 0);
    hp.adjust(50);
    CHECK(hp.value == 10);
    hp.set(3);
    hp.reset();
    CHECK(hp.value == 10);
    REQUIRE(hp.fraction());
    CHECK(*hp.fraction() == doctest::Approx(1.0));

    Counter free{"Free", 0, 0, 5, std::nullopt, std::nullopt};
    free.adjust(-15);
    CHECK(free.value == -15);
    CHECK_FALSE(free.fraction());
}

TEST_CASE("counter entries: set, adjust and dice") {
    services::Random random(42);
    Counter hp{"HP", 20, 20, 1, 0, 30};

    auto e = parse_counter_entry("7", random);
    REQUIRE(e.ok);
    CHECK_FALSE(e.relative);
    CHECK(apply_counter_entry(hp, e) == -13);
    CHECK(hp.value == 7);

    e = parse_counter_entry("+5", random);
    REQUIRE(e.ok);
    CHECK(e.relative);
    apply_counter_entry(hp, e);
    CHECK(hp.value == 12);

    e = parse_counter_entry("- 2", random);
    REQUIRE(e.ok);
    apply_counter_entry(hp, e);
    CHECK(hp.value == 10);

    e = parse_counter_entry("-2d6", random);
    REQUIRE(e.ok);
    CHECK(e.relative);
    CHECK(e.amount <= -2);
    CHECK(e.amount >= -12);
    CHECK_FALSE(e.detail.empty());

    e = parse_counter_entry("3d1", random);
    REQUIRE(e.ok);
    CHECK_FALSE(e.relative);
    CHECK(e.amount == 3);

    CHECK_FALSE(parse_counter_entry("", random).ok);
    CHECK_FALSE(parse_counter_entry("lots", random).ok);
    CHECK_FALSE(parse_counter_entry("--3", random).ok);
}

TEST_CASE("roll_number takes numbers and dice") {
    services::Random random(7);
    CHECK(roll_number("15", random) == 15);
    CHECK(roll_number("-2", random) == -2);
    const auto r = roll_number("d20+2", random);
    REQUIRE(r);
    CHECK(*r >= 3);
    CHECK(*r <= 22);
    std::string error;
    CHECK_FALSE(roll_number("goblin", random, &error));
    CHECK_FALSE(error.empty());
}

TEST_CASE("tracker keeps initiative order, high first, ties in order added") {
    Tracker t;
    t.add({"Aria", 12});
    t.add({"Goblin", 15});
    t.add({"Bram", 12});
    t.add({"Wolf", 3});
    REQUIRE(t.order().size() == 4);
    CHECK(t.order()[0].name == "Goblin");
    CHECK(t.order()[1].name == "Aria");
    CHECK(t.order()[2].name == "Bram");
    CHECK(t.order()[3].name == "Wolf");
}

TEST_CASE("tracker turns and rounds") {
    Tracker t;
    t.add({"A", 20});
    t.add({"B", 10});
    t.add({"C", 5});
    CHECK(t.round() == 1);
    CHECK(t.current()->name == "A");
    CHECK(t.next_up()->name == "B");
    CHECK_FALSE(t.next());
    CHECK_FALSE(t.next());
    CHECK(t.current()->name == "C");
    CHECK(t.next());
    CHECK(t.round() == 2);
    CHECK(t.current()->name == "A");
    t.previous();
    CHECK(t.round() == 1);
    CHECK(t.current()->name == "C");
    t.restart();
    CHECK(t.round() == 1);
    CHECK(t.current()->name == "A");
    t.previous();  // nothing before round 1, first turn
    CHECK(t.round() == 1);
    CHECK(t.turn() == 0);
}

TEST_CASE("the turn stays with the same combatant when the list changes") {
    Tracker t;
    t.add({"A", 20});
    t.add({"B", 10});
    t.add({"C", 5});
    t.next();  // B
    t.add({"Fast", 30});
    CHECK(t.current()->name == "B");
    t.add({"Slow", 1});
    CHECK(t.current()->name == "B");
    t.remove(0);  // Fast
    CHECK(t.current()->name == "B");
    // Move A below B: B still has the turn.
    t.set_initiative(0, 8);
    CHECK(t.current()->name == "B");
    CHECK(t.order()[1].name == "A");
    // Move the current one: the turn follows it.
    const auto index = t.set_initiative(0, 2);
    CHECK(t.order()[index].name == "B");
    CHECK(t.current()->name == "B");
}

TEST_CASE("removing the last combatant on its turn starts the next round") {
    Tracker t;
    t.add({"A", 20});
    t.add({"B", 10});
    t.next();
    CHECK(t.current()->name == "B");
    t.remove(1);
    CHECK(t.round() == 2);
    CHECK(t.current()->name == "A");
    t.remove(0);
    CHECK(t.current() == nullptr);
}

TEST_CASE("table tools save and load") {
    TableTools tools = TableTools::with_defaults();
    tools.timers()[0].start(1234);
    Timer sw;
    sw.name = "Scene";
    sw.kind = TimerKind::Stopwatch;
    sw.banked = 5000;
    tools.add_timer(sw);
    tools.counters()[0].value = 4;
    tools.tracker().add({"Orc", 9});
    tools.tracker().add({"Elf", 14});
    tools.tracker().next();
    tools.tab = 2;
    tools.counter_selected = 1;
    tools.muted = true;

    const auto loaded = TableTools::from_json(tools.to_json());
    REQUIRE(loaded.timers().size() == 2);
    CHECK(loaded.timers()[0].started_at == 1234);
    CHECK(loaded.timers()[0].duration == kHour);
    CHECK(loaded.timers()[1].kind == TimerKind::Stopwatch);
    CHECK(loaded.timers()[1].banked == 5000);
    REQUIRE(loaded.counters().size() == 2);
    CHECK(loaded.counters()[0].value == 4);
    CHECK(loaded.counters()[0].max == 10);
    CHECK_FALSE(loaded.counters()[1].max);
    CHECK(loaded.tracker().order().size() == 2);
    CHECK(loaded.tracker().current()->name == "Orc");
    CHECK(loaded.tab == 2);
    CHECK(loaded.counter_selected == 1);
    CHECK(loaded.muted);
}

TEST_CASE("table tools load skips bad data") {
    const auto json = services::Json::parse(R"({
        "tab": 9,
        "timers": [{"name": ""}, {"name": "X", "duration": -5}, 3, {"name": "Ok", "duration": 1000}],
        "counters": [{"name": "C", "value": 50, "min": 0, "max": 10, "step": 0}],
        "tracker": {"round": -2, "turn": 99, "order": [{"name": "A", "initiative": 3}]},
        "counter_selected": 40
    })");
    const auto tools = TableTools::from_json(json);
    CHECK(tools.tab == 2);
    REQUIRE(tools.timers().size() == 1);
    CHECK(tools.timers()[0].name == "Ok");
    REQUIRE(tools.counters().size() == 1);
    CHECK(tools.counters()[0].value == 10);
    CHECK(tools.counters()[0].step == 1);
    CHECK(tools.tracker().round() == 1);
    CHECK(tools.tracker().turn() == 0);
    CHECK(tools.counter_selected == 0);

    const auto fresh = TableTools::from_json(services::Json());
    CHECK_FALSE(fresh.timers().empty());
}

TEST_CASE("copy names count up") {
    CHECK(next_copy_name("Goblin", {"Goblin"}) == "Goblin 2");
    CHECK(next_copy_name("Goblin", {"Goblin", "Goblin 2"}) == "Goblin 3");
    CHECK(next_copy_name("Goblin 2", {"Goblin", "Goblin 2"}) == "Goblin 3");
}

TEST_CASE("alarm sounds resolve per timer with a default") {
    TableTools tools;
    Timer t;
    t.name = "A";
    t.duration = kSecond;
    CHECK(tools.sound_for(t) == "beeps");
    tools.default_sound = "gong";
    CHECK(tools.sound_for(t) == "gong");
    t.sound = "bell";
    CHECK(tools.sound_for(t) == "bell");
    t.sound = "nope";
    CHECK(tools.sound_for(t) == "gong");
    CHECK(alarm_sound_file("bell") == "audio/alarm-bell.wav");
    CHECK(alarm_sound_file("none").empty());
    CHECK(alarm_sound_file("nope").empty());
    for (const auto& sound : alarm_sounds()) {
        CHECK(find_alarm_sound(sound.id) == &sound);
    }
}

TEST_CASE("sounds survive save and load") {
    TableTools tools;
    tools.default_sound = "chime";
    Timer t;
    t.name = "A";
    t.duration = kMinute;
    t.sound = "horn";
    tools.add_timer(t);
    const auto loaded = TableTools::from_json(tools.to_json());
    CHECK(loaded.default_sound == "chime");
    CHECK(loaded.timers()[0].sound == "horn");
}

TEST_CASE("due alarms and the next alarm time") {
    TableTools tools;
    Timer a;
    a.name = "A";
    a.duration = 10 * kSecond;
    a.start(1000);
    Timer b;
    b.name = "B";
    b.duration = 5 * kSecond;
    b.banked = 2 * kSecond;  // ran for 2 s before
    b.start(1000);
    Timer paused;
    paused.name = "P";
    paused.duration = kSecond;
    tools.add_timer(a);
    tools.add_timer(b);
    tools.add_timer(paused);
    REQUIRE(tools.next_alarm_at());
    CHECK(*tools.next_alarm_at() == 1000 + 3 * kSecond);
    CHECK(tools.due_alarms(2000).empty());
    auto due = tools.due_alarms(1000 + 4 * kSecond);
    REQUIRE(due.size() == 1);
    CHECK(due[0].name == "B");
    CHECK(due[0].sound == "beeps");
    const auto key = due[0].key;
    CHECK(tools.due_alarms(1000 + 5 * kSecond)[0].key == key);  // stable
    due = tools.due_alarms(1000 + 11 * kSecond);
    CHECK(due.size() == 2);
    tools.collect_finished(1000 + 11 * kSecond);
    CHECK(tools.due_alarms(1000 + 12 * kSecond).empty());
    CHECK_FALSE(tools.next_alarm_at());
}
