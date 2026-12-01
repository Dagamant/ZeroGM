#include "shake_detector.h"

#include <doctest/doctest.h>

using model::ShakeDetector;

TEST_CASE("resting device never shakes") {
    ShakeDetector detector;
    for (int t = 0; t < 5000; t += 20) {
        CHECK_FALSE(detector.add(0.1, -0.2, 9.8, t));
    }
}

TEST_CASE("a firm shake fires once, then cools down") {
    ShakeDetector detector;
    for (int t = 0; t < 500; t += 20) detector.add(0, 0, 9.8, t);
    int fired = 0;
    int t = 500;
    for (int i = 0; i < 12; ++i, t += 80) {
        const double z = (i % 2 == 0) ? 25.0 : -5.0;
        fired += detector.add(3.0, 0, z, t) ? 1 : 0;
    }
    CHECK(fired == 1);
    // After the cooldown a new shake fires again.
    for (t += 2000; t < 4000; t += 20) detector.add(0, 0, 9.8, t);
    bool again = false;
    for (int i = 0; i < 6; ++i, t += 80) again = detector.add(0, 0, (i % 2) ? 0.0 : 30.0, t) || again;
    CHECK(again);
}

TEST_CASE("a single bump is not a shake") {
    ShakeDetector detector;
    for (int t = 0; t < 500; t += 20) detector.add(0, 0, 9.8, t);
    CHECK_FALSE(detector.add(0, 0, 30.0, 520));
    for (int t = 540; t < 3000; t += 20) CHECK_FALSE(detector.add(0, 0, 9.8, t));
}

TEST_CASE("works in raw sensor units") {
    ShakeDetector detector;
    for (int t = 0; t < 500; t += 20) detector.add(0, 0, 16384, t);
    bool fired = false;
    for (int i = 0, t = 500; i < 8; ++i, t += 70) fired = detector.add(0, 0, (i % 2) ? 2000.0 : 40000.0, t) || fired;
    CHECK(fired);
}
