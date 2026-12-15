#ifndef FLORATHEEXPLORER_GAMEPLAY_RANDOMIZATIONMANAGER_H
#define FLORATHEEXPLORER_GAMEPLAY_RANDOMIZATIONMANAGER_H

#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

namespace flora {

/**
 * Implements Fisher-Yates ("shuffle random") randomization as specified in the
 * Flora the Explorer research paper so mission sequences, spawn slots, and
 * distractor selections never become static or memorizable.
 */
class RandomizationManager {
public:
    RandomizationManager();

    void reseed();

    int nextInt(int minInclusive, int maxInclusive);
    float nextFloat(float minInclusive, float maxInclusive);

    // Explicit Fisher-Yates shuffle over any contiguous container/array
    template <typename T>
    void shuffle(T* data, size_t count) {
        if (!data || count <= 1) return;
        for (size_t i = count - 1; i > 0; --i) {
            std::uniform_int_distribution<size_t> dist(0, i);
            size_t j = dist(rng_);
            if (i != j) {
                T tmp = std::move(data[i]);
                data[i] = std::move(data[j]);
                data[j] = std::move(tmp);
            }
        }
    }

    template <typename T>
    void shuffle(std::vector<T>& vec) {
        if (vec.size() > 1) {
            shuffle(vec.data(), vec.size());
        }
    }

    // Produces a freshly shuffled list of indices [0, count - 1]
    std::vector<int> createShuffledIndices(int count);

private:
    std::mt19937 rng_;
};

} // namespace flora

#endif // FLORATHEEXPLORER_GAMEPLAY_RANDOMIZATIONMANAGER_H
