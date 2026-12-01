#include "random.h"

#include <doctest/doctest.h>

#include <array>
#include <map>
#include <vector>

using services::Random;

TEST_CASE("same seed gives the same sequence") {
    Random a(1234);
    Random b(1234);
    for (int i = 0; i < 100; ++i) {
        CHECK(a.roll(20) == b.roll(20));
    }
    CHECK(a.seed() == 1234);
}

TEST_CASE("reseed restarts the sequence") {
    Random random(42);
    std::vector<int> first;
    for (int i = 0; i < 10; ++i) first.push_back(random.roll(100));
    random.reseed(42);
    for (int i = 0; i < 10; ++i) CHECK(random.roll(100) == first[static_cast<size_t>(i)]);
}

TEST_CASE("roll stays within 1..sides and hits every face") {
    Random random(7);
    std::array<int, 7> seen{};
    for (int i = 0; i < 2000; ++i) {
        const int value = random.roll(6);
        REQUIRE(value >= 1);
        REQUIRE(value <= 6);
        seen[static_cast<size_t>(value)]++;
    }
    for (int face = 1; face <= 6; ++face) CHECK(seen[static_cast<size_t>(face)] > 0);
    CHECK(random.roll(1) == 1);
    CHECK_THROWS_AS(random.roll(0), std::invalid_argument);
}

TEST_CASE("range accepts reversed bounds") {
    Random random(3);
    for (int i = 0; i < 200; ++i) {
        const int value = random.range(5, -5);
        CHECK(value >= -5);
        CHECK(value <= 5);
    }
}

TEST_CASE("chance handles the edges") {
    Random random(9);
    for (int i = 0; i < 50; ++i) {
        CHECK_FALSE(random.chance(0.0));
        CHECK(random.chance(1.0));
    }
}

TEST_CASE("weighted_index honours weights") {
    Random random(11);
    std::map<size_t, int> counts;
    for (int i = 0; i < 4000; ++i) counts[random.weighted_index(std::vector<int>{1, 0, 3})]++;
    CHECK(counts[1] == 0);
    CHECK(counts[2] > counts[0] * 2);
    CHECK_THROWS_AS(random.weighted_index(std::vector<int>{}), std::invalid_argument);
    CHECK_THROWS_AS(random.weighted_index(std::vector<int>{0, 0}), std::invalid_argument);
    CHECK_THROWS_AS(random.weighted_index(std::vector<double>{1.0, -1.0}), std::invalid_argument);
}

TEST_CASE("pick and shuffle use the seeded engine") {
    const std::vector<std::string> names{"Ash", "Bram", "Cora", "Dain"};
    Random a(5);
    Random b(5);
    CHECK(a.pick(names) == b.pick(names));

    auto x = names;
    auto y = names;
    a.shuffle(x);
    b.shuffle(y);
    CHECK(x == y);

    const std::vector<int> empty;
    CHECK_THROWS(a.pick(empty));
}

TEST_CASE("fork gives a repeatable independent child") {
    Random a(77);
    Random b(77);
    Random child_a = a.fork();
    Random child_b = b.fork();
    CHECK(child_a.seed() == child_b.seed());
    CHECK(child_a.roll(1000) == child_b.roll(1000));
}
