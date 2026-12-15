#ifndef FLORATHEEXPLORER_AGENT_FLORAAGENTFSM_H
#define FLORATHEEXPLORER_AGENT_FLORAAGENTFSM_H

#include <cstdint>
#include <functional>

namespace flora {

/**
 * Seven formal companion states defined in Figure 4 & Figure 5 of:
 * "An intelligent agent of finite state machine in educational game 'Flora the Explorer'"
 * (Pukeng et al., 2019).
 */
enum class AgentState : uint8_t {
    Standby = 0, // State A: Homing / Standby / Waiting (Character silent)
    True    = 1, // State B: Correct answer acknowledgment
    Happy   = 2, // State C: Joyful celebration / positive reinforcement
    Wrong   = 3, // State D: First incorrect tap surprise / gentle guidance
    Upset   = 4, // State E: Annoyed / upset on repeated wrong attempts
    Lost    = 5, // State F: Mission failed / timer expired
    Wins    = 6  // State G: Stage or full game completed
};

/**
 * Input alphabet (Sigma) driving deterministic state transitions in FloraAgentFSM.
 */
enum class AgentEvent : uint8_t {
    Reset = 0,
    CorrectAnswer,
    FeedbackStep,        // Timed handoff from True (B) -> Happy (C)
    WrongAnswer,
    RepeatedWrongAnswer, // Repeated wrong attempt (consecutiveWrong >= 2)
    FeedbackTimeout,     // Timed return from temporary feedback states -> Standby (A)
    MissionFailed,
    MissionComplete
};

struct AgentStateMetadata {
    char code = 'A';
    const char* name = "Standby";
    const char* spritePath = "images/characters/flora_standby.png";
    float autoDurationSec = 0.0f; // 0 = persistent until external event
    bool chainsToHappy = false;   // True (B) automatically chains to Happy (C)
};

struct AgentSpeechLines {
    const char* line1 = "";
    const char* line2 = "";
};

/**
 * Pure, rendering-independent Deterministic Finite State Machine (DFSM)
 * implementing M = (Q, Sigma, delta, q0, lambda) for the Flora companion agent.
 */
class FloraAgentFSM {
public:
    using TransitionCallback = std::function<void(AgentState from, AgentState to, AgentEvent event)>;

    FloraAgentFSM();

    void setTransitionCallback(TransitionCallback cb) { onTransition_ = std::move(cb); }

    // Dispatches an event through the explicit transition table delta(q, sigma) -> q'
    bool dispatch(AgentEvent event);

    // Convenience helper for gameplay taps that routes single vs repeated wrong attempts cleanly
    void onPlayerCorrectTap();
    void onPlayerWrongTap(int consecutiveWrongCount);

    // Advances internal state timer and triggers FeedbackStep / FeedbackTimeout automatically
    void update(float dt);

    AgentState currentState() const { return currentState_; }
    float stateElapsed() const { return stateElapsed_; }
    const AgentStateMetadata& metadata() const { return metadataFor(currentState_); }
    AgentSpeechLines currentSpeech() const;

    static const AgentStateMetadata& metadataFor(AgentState state);
    static const char* eventName(AgentEvent event);

private:
    static bool lookupTransition(AgentState current, AgentEvent event, AgentState& outNext);
    void enterState(AgentState nextState, AgentEvent triggerEvent);

    AgentState currentState_ = AgentState::Standby;
    float stateElapsed_ = 0.0f;
    uint32_t messageSeed_ = 0;
    TransitionCallback onTransition_;
};

} // namespace flora

#endif // FLORATHEEXPLORER_AGENT_FLORAAGENTFSM_H
