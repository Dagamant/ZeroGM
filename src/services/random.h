/*
 * SPDX-License-Identifier: MIT
 *
 * One place for all randomness in ZeroGM. Every tool takes its random numbers
 * from a services::Random so results can be seeded, stored and replayed.
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace services {

class Random {
public:
    using Seed = std::uint64_t;

    // Seeded from std::random_device (non-repeatable).
    Random();
    // Repeatable: the same seed always gives the same sequence.
    explicit Random(Seed seed);

    Seed seed() const { return seed_; }
    void reseed(Seed seed);
    // Picks a fresh non-repeatable seed and returns it.
    Seed reseed_random();

    // A single die with the given number of sides: 1..sides. sides must be >= 1.
    int roll(int sides);
    // Inclusive integer range lo..hi. Arguments may be given in either order.
    int range(int lo, int hi);
    // True with probability p (clamped to 0..1).
    bool chance(double p);
    // Uniform real in [0, 1).
    double unit();

    // Index into a list of non-negative weights. Throws std::invalid_argument
    // when the list is empty or every weight is zero.
    std::size_t weighted_index(const std::vector<double>& weights);
    std::size_t weighted_index(const std::vector<int>& weights);

    // Uniform index 0..size-1. size must be > 0.
    std::size_t index(std::size_t size);

    template <typename Container>
    const typename Container::value_type& pick(const Container& items) {
        if (items.empty()) {
            throw std::invalid_argument("Random::pick on an empty container");
        }
        auto it = items.begin();
        std::advance(it, static_cast<std::ptrdiff_t>(index(items.size())));
        return *it;
    }

    template <typename Container>
    void shuffle(Container& items) {
        std::shuffle(items.begin(), items.end(), engine_);
    }

    // Derive an independent child generator, e.g. one per dungeon room, so
    // adding a roll in one place does not change results elsewhere.
    Random fork();

    // Fresh non-repeatable seed value.
    static Seed random_seed();

private:
    Seed seed_{0};
    std::mt19937_64 engine_;
};

} // namespace services
