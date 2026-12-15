#include "gameplay/RandomizationManager.h"

#include <chrono>

namespace flora {

RandomizationManager::RandomizationManager() {
    reseed();
}

void RandomizationManager::reseed() {
    std::random_device rd;
    auto nowTicks = static_cast<uint64_t>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count());
    std::seed_seq seq{
            rd(),
            static_cast<uint32_t>(nowTicks & 0xFFFFFFFFu),
            static_cast<uint32_t>((nowTicks >> 32) & 0xFFFFFFFFu)
    };
    rng_.seed(seq);
}

int RandomizationManager::nextInt(int minInclusive, int maxInclusive) {
    if (maxInclusive <= minInclusive) return minInclusive;
    std::uniform_int_distribution<int> dist(minInclusive, maxInclusive);
    return dist(rng_);
}

float RandomizationManager::nextFloat(float minInclusive, float maxInclusive) {
    if (maxInclusive <= minInclusive) return minInclusive;
    std::uniform_real_distribution<float> dist(minInclusive, maxInclusive);
    return dist(rng_);
}

std::vector<int> RandomizationManager::createShuffledIndices(int count) {
    std::vector<int> out;
    if (count <= 0) return out;
    out.resize(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        out[static_cast<size_t>(i)] = i;
    }
    shuffle(out);
    return out;
}

} // namespace flora
