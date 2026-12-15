#include "data/PlantCatalog.h"

#include <algorithm>

namespace flora {

namespace {

constexpr std::array<PlantInfo, PlantCatalog::kTotalCount> kPlants = {{
    // ==================== 10 FLOWER PLANTS ====================
    {
        0, PlantCategory::Flowers, "sunflower",
        "Sunflower", "Sunflowers", "SUNFLOWER",
        "Sunflower. S, U, N, F, L, O, W, E, R. Sunflower!",
        "Big and sunny yellow!",
        "images/flowers/sunflower.png",
        Color::fromRGBA8(245, 166, 18)
    },
    {
        1, PlantCategory::Flowers, "camellia",
        "Camellia", "Camellias", "CAMELLIA",
        "Camellia. C, A, M, E, L, L, I, A. Camellia!",
        "Soft rosy layered petals!",
        "images/flowers/camellia.png",
        Color::fromRGBA8(232, 74, 118)
    },
    {
        2, PlantCategory::Flowers, "crocus",
        "Crocus", "Crocuses", "CROCUS",
        "Crocus. C, R, O, C, U, S. Crocus!",
        "Pretty purple spring cup!",
        "images/flowers/crocus.png",
        Color::fromRGBA8(152, 82, 224)
    },
    {
        3, PlantCategory::Flowers, "tangan_tangan",
        "Tangan-tangan", "Tangan-tangan", "TANGAN-TANGAN",
        "Tangan-tangan. T, A, N, G, A, N, T, A, N, G, A, N.",
        "Tropical creamy star bloom!",
        "images/flowers/tangan_tangan.png",
        Color::fromRGBA8(64, 168, 72)
    },
    {
        4, PlantCategory::Flowers, "cherry_blossom",
        "Cherry Blossom", "Cherry Blossoms", "CHERRY BLOSSOM",
        "Cherry Blossom. C, H, E, R, R, Y, B, L, O, S, S, O, M.",
        "Gentle pink spring petals!",
        "images/flowers/cherry_blossom.png",
        Color::fromRGBA8(238, 108, 152)
    },
    {
        5, PlantCategory::Flowers, "tulips",
        "Tulips", "Tulips", "TULIPS",
        "Tulips. T, U, L, I, P, S. Tulips!",
        "Bright colorful garden cups!",
        "images/flowers/tulips.png",
        Color::fromRGBA8(232, 52, 66)
    },
    {
        6, PlantCategory::Flowers, "lily",
        "Lily", "Lilies", "LILY",
        "Lily. L, I, L, Y. Lily!",
        "Lovely white star flower!",
        "images/flowers/lily.png",
        Color::fromRGBA8(226, 108, 156)
    },
    {
        7, PlantCategory::Flowers, "jasmine",
        "Jasmine", "Jasmines", "JASMINE",
        "Jasmine. J, A, S, M, I, N, E. Jasmine!",
        "Sweet smelling white petals!",
        "images/flowers/jasmine.png",
        Color::fromRGBA8(56, 168, 86)
    },
    {
        8, PlantCategory::Flowers, "orchid",
        "Orchid", "Orchids", "ORCHID",
        "Orchid. O, R, C, H, I, D. Orchid!",
        "Fancy purple butterfly bloom!",
        "images/flowers/orchid.png",
        Color::fromRGBA8(196, 68, 206)
    },
    {
        9, PlantCategory::Flowers, "rose",
        "Rose", "Roses", "ROSE",
        "Rose. R, O, S, E. Rose!",
        "Classic ruby red flower!",
        "images/flowers/rose.png",
        Color::fromRGBA8(216, 36, 58)
    },

    // ==================== 10 FRUIT PLANTS ====================
    {
        10, PlantCategory::Fruits, "banana",
        "Banana", "Bananas", "BANANA",
        "Banana. B, A, N, A, N, A. Banana!",
        "Curvy sweet yellow fruit!",
        "images/fruits/banana.png",
        Color::fromRGBA8(236, 182, 16)
    },
    {
        11, PlantCategory::Fruits, "orange",
        "Orange", "Oranges", "ORANGE",
        "Orange. O, R, A, N, G, E. Orange!",
        "Juicy bright round fruit!",
        "images/fruits/orange.png",
        Color::fromRGBA8(245, 132, 18)
    },
    {
        12, PlantCategory::Fruits, "apple",
        "Apple", "Apples", "APPLE",
        "Apple. A, P, P, L, E. Apple!",
        "Crunchy shiny red fruit!",
        "images/fruits/apple.png",
        Color::fromRGBA8(228, 42, 52)
    },
    {
        13, PlantCategory::Fruits, "grapes",
        "Grapes", "Grapes", "GRAPES",
        "Grapes. G, R, A, P, E, S. Grapes!",
        "Yummy bunch of purple berries!",
        "images/fruits/grapes.png",
        Color::fromRGBA8(142, 58, 192)
    },
    {
        14, PlantCategory::Fruits, "cherry",
        "Cherry", "Cherries", "CHERRY",
        "Cherry. C, H, E, R, R, Y. Cherry!",
        "Cute twin red berries!",
        "images/fruits/cherry.png",
        Color::fromRGBA8(218, 28, 56)
    },
    {
        15, PlantCategory::Fruits, "avocado",
        "Avocado", "Avocados", "AVOCADO",
        "Avocado. A, V, O, C, A, D, O. Avocado!",
        "Creamy green with a big seed!",
        "images/fruits/avocado.png",
        Color::fromRGBA8(64, 152, 58)
    },
    {
        16, PlantCategory::Fruits, "pineapple",
        "Pineapple", "Pineapples", "PINEAPPLE",
        "Pineapple. P, I, N, E, A, P, P, L, E. Pineapple!",
        "Golden fruit with spiky crown!",
        "images/fruits/pineapple.png",
        Color::fromRGBA8(242, 174, 18)
    },
    {
        17, PlantCategory::Fruits, "strawberry",
        "Strawberry", "Strawberries", "STRAWBERRY",
        "Strawberry. S, T, R, A, W, B, E, R, R, Y. Strawberry!",
        "Sweet red berry with tiny seeds!",
        "images/fruits/strawberry.png",
        Color::fromRGBA8(236, 42, 66)
    },
    {
        18, PlantCategory::Fruits, "lemon",
        "Lemon", "Lemons", "LEMON",
        "Lemon. L, E, M, O, N. Lemon!",
        "Tangy bright yellow fruit!",
        "images/fruits/lemon.png",
        Color::fromRGBA8(232, 196, 20)
    },
    {
        19, PlantCategory::Fruits, "watermelon",
        "Watermelon", "Watermelons", "WATERMELON",
        "Watermelon. W, A, T, E, R, M, E, L, O, N. Watermelon!",
        "Big green melon, red inside!",
        "images/fruits/watermelon.png",
        Color::fromRGBA8(54, 168, 66)
    }
}};

} // namespace

const std::array<PlantInfo, PlantCatalog::kTotalCount>& PlantCatalog::all() {
    return kPlants;
}

const PlantInfo& PlantCatalog::byId(int id) {
    int clamped = std::clamp(id, 0, static_cast<int>(kTotalCount) - 1);
    return kPlants[static_cast<size_t>(clamped)];
}

const PlantInfo& PlantCatalog::byCategoryIndex(PlantCategory category, int index) {
    int count = categoryCount(category);
    int wrapped = ((index % count) + count) % count;
    int base = (category == PlantCategory::Flowers) ? 0 : static_cast<int>(kFlowersCount);
    return kPlants[static_cast<size_t>(base + wrapped)];
}

int PlantCatalog::categoryCount(PlantCategory category) {
    return (category == PlantCategory::Flowers)
            ? static_cast<int>(kFlowersCount)
            : static_cast<int>(kFruitsCount);
}

} // namespace flora
