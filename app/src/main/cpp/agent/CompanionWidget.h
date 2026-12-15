#ifndef FLORATHEEXPLORER_AGENT_COMPANIONWIDGET_H
#define FLORATHEEXPLORER_AGENT_COMPANIONWIDGET_H

#include "agent/FloraAgentFSM.h"

namespace flora {

class AssetManager;
class Renderer;

/**
 * Pure visual presenter for the Flora companion character.
 * Reads state & elapsed animation timing from FloraAgentFSM without owning FSM rules.
 */
class CompanionWidget {
public:
    CompanionWidget() = default;

    void render(
            Renderer& renderer,
            AssetManager& assets,
            const FloraAgentFSM& fsm,
            float cx,
            float cy,
            float size,
            bool showSpeechBubble = true) const;
};

} // namespace flora

#endif // FLORATHEEXPLORER_AGENT_COMPANIONWIDGET_H
