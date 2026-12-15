#ifndef FLORATHEEXPLORER_DATA_PLANTCATALOG_H
#define FLORATHEEXPLORER_DATA_PLANTCATALOG_H

#include <array>
#include <cstddef>

#include "core/GameStateManager.h"
#include "graphics/Types.h"

namespace flora {

struct PlantInfo {
    int id = 0;
    PlantCategory category = PlantCategory::Flowers;
    const char* key = "";
    const char* displayName = "";
    const char* pluralName = "";
    const char* spelling = "";
    const char* speechText = "";
    const char* friendlyHint = "";
    const char* texturePath = "";
    Color accentColor = Color::Gold();
};

class PlantCatalog {
public:
    static constexpr size_t kFlowersCount = 10;
    static constexpr size_t kFruitsCount = 10;
    static constexpr size_t kTotalCount = kFlowersCount + kFruitsCount;

    static const std::array<PlantInfo, kTotalCount>& all();
    static const PlantInfo& byId(int id);
    static const PlantInfo& byCategoryIndex(PlantCategory category, int index);
    static int categoryCount(PlantCategory category);
};

} // namespace flora

#endif // FLORATHEEXPLORER_DATA_PLANTCATALOG_H
