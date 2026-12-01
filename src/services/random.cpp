/*
 * SPDX-License-Identifier: MIT
 */

#include "random.h"

#include <algorithm>
#include <chrono>

namespace services {

Random::Seed Random::random_seed() {
    std::random_device device;
    Seed seed = (static_cast<Seed>(device()) << 32) ^ static_cast<Seed>(device());
    // Mix in the clock in case random_device is deterministic on this platform.
    seed ^= static_cast<Seed>(std::chrono::high_resolution_clock::now().time_since_epoch().count());
    return seed;
}

Random::Random() : Random(random_seed()) {}

Random::Random(Seed seed) : seed_(seed), engine_(seed) {}

void Random::reseed(Seed seed) {
    seed_ = seed;
    engine_.seed(seed);
}

Random::Seed Random::reseed_random() {
    reseed(random_seed());
    return seed_;
}

int Random::roll(int sides) {
    if (sides < 1) {
        throw std::invalid_argument("Random::roll needs at least one side");
    }
    return range(1, sides);
}

int Random::range(int lo, int hi) {
    if (lo > hi) {
        std::swap(lo, hi);
    }
    std::uniform_int_distribution<int> distribution(lo, hi);
    return distribution(engine_);
}

bool Random::chance(double p) {
    if (p <= 0.0) {
        return false;
    }
    if (p >= 1.0) {
        return true;
    }
    return unit() < p;
}

double Random::unit() {
    std::uniform_real_distribution<double> distribution(0.0, 1.0);
    return distribution(engine_);
}

std::size_t Random::weighted_index(const std::vector<double>& weights) {
    double total = 0.0;
    for (const double weight : weights) {
        if (weight < 0.0) {
            throw std::invalid_argument("Random::weighted_index weights must not be negative");
        }
        total += weight;
    }
    if (weights.empty() || total <= 0.0) {
        throw std::invalid_argument("Random::weighted_index needs at least one positive weight");
    }

    double target = unit() * total;
    for (std::size_t i = 0; i < weights.size(); ++i) {
        if (target < weights[i]) {
            return i;
        }
        target -= weights[i];
    }
    // Floating point rounding: fall back to the last positive weight.
    for (std::size_t i = weights.size(); i-- > 0;) {
        if (weights[i] > 0.0) {
            return i;
        }
    }
    return 0;
}

std::size_t Random::weighted_index(const std::vector<int>& weights) {
    std::vector<double> as_double;
    as_double.reserve(weights.size());
    for (const int weight : weights) {
        as_double.push_back(static_cast<double>(weight));
    }
    return weighted_index(as_double);
}

std::size_t Random::index(std::size_t size) {
    if (size == 0) {
        throw std::invalid_argument("Random::index needs a non-empty range");
    }
    std::uniform_int_distribution<std::size_t> distribution(0, size - 1);
    return distribution(engine_);
}

Random Random::fork() {
    return Random(engine_());
}

} // namespace services
