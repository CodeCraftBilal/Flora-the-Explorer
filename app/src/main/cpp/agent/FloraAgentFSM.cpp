#include "agent/FloraAgentFSM.h"

#include <array>
#include "AndroidOut.h"

namespace flora {

namespace {

struct TransitionRule {
    AgentState from;
    AgentEvent event;
    AgentState to;
};

// Explicit formal transition table delta: Q x Sigma -> Q
// Matches Figure 4 & Section 6 of the specification without scattered if/else logic.
constexpr TransitionRule kTransitionTable[] = {
    // ---- From State A: Standby / Waiting ----
    {AgentState::Standby, AgentEvent::CorrectAnswer,       AgentState::True},
    {AgentState::Standby, AgentEvent::WrongAnswer,         AgentState::Wrong},
    {AgentState::Standby, AgentEvent::RepeatedWrongAnswer, AgentState::Upset},
    {AgentState::Standby, AgentEvent::MissionFailed,       AgentState::Lost},
    {AgentState::Standby, AgentEvent::MissionComplete,     AgentState::Wins},

    // ---- From State B: True ----
    {AgentState::True,    AgentEvent::CorrectAnswer,       AgentState::Happy},
    {AgentState::True,    AgentEvent::FeedbackStep,        AgentState::Happy},
    {AgentState::True,    AgentEvent::FeedbackTimeout,     AgentState::Standby},
    {AgentState::True,    AgentEvent::WrongAnswer,         AgentState::Wrong},
    {AgentState::True,    AgentEvent::RepeatedWrongAnswer, AgentState::Upset},
    {AgentState::True,    AgentEvent::MissionFailed,       AgentState::Lost},
    {AgentState::True,    AgentEvent::MissionComplete,     AgentState::Wins},

    // ---- From State C: Happy ----
    {AgentState::Happy,   AgentEvent::CorrectAnswer,       AgentState::Happy},
    {AgentState::Happy,   AgentEvent::FeedbackTimeout,     AgentState::Standby},
    {AgentState::Happy,   AgentEvent::WrongAnswer,         AgentState::Wrong},
    {AgentState::Happy,   AgentEvent::RepeatedWrongAnswer, AgentState::Upset},
    {AgentState::Happy,   AgentEvent::MissionFailed,       AgentState::Lost},
    {AgentState::Happy,   AgentEvent::MissionComplete,     AgentState::Wins},

    // ---- From State D: Wrong ----
    {AgentState::Wrong,   AgentEvent::CorrectAnswer,       AgentState::True},
    {AgentState::Wrong,   AgentEvent::WrongAnswer,         AgentState::Upset},
    {AgentState::Wrong,   AgentEvent::RepeatedWrongAnswer, AgentState::Upset},
    {AgentState::Wrong,   AgentEvent::FeedbackTimeout,     AgentState::Standby},
    {AgentState::Wrong,   AgentEvent::MissionFailed,       AgentState::Lost},
    {AgentState::Wrong,   AgentEvent::MissionComplete,     AgentState::Wins},

    // ---- From State E: Upset ----
    {AgentState::Upset,   AgentEvent::CorrectAnswer,       AgentState::True},
    {AgentState::Upset,   AgentEvent::WrongAnswer,         AgentState::Upset},
    {AgentState::Upset,   AgentEvent::RepeatedWrongAnswer, AgentState::Upset},
    {AgentState::Upset,   AgentEvent::FeedbackTimeout,     AgentState::Standby},
    {AgentState::Upset,   AgentEvent::MissionFailed,       AgentState::Lost},
    {AgentState::Upset,   AgentEvent::MissionComplete,     AgentState::Wins},

    // ---- Terminal Stage States F (Lost) & G (Wins) ----
    {AgentState::Lost,    AgentEvent::Reset,               AgentState::Standby},
    {AgentState::Wins,    AgentEvent::Reset,               AgentState::Standby}
};

constexpr std::array<AgentStateMetadata, 7> kStateMetadata = {{
    {'A', "Standby", "images/characters/flora_standby.png", 0.00f, false},
    {'B', "True",    "images/characters/flora_true.png",    0.65f, true},
    {'C', "Happy",   "images/characters/flora_happy.png",   1.15f, false},
    {'D', "Wrong",   "images/characters/flora_wrong.png",   1.35f, false},
    {'E', "Upset",   "images/characters/flora_upset.png",   1.55f, false},
    {'F', "Lost",    "images/characters/flora_lost.png",    0.00f, false},
    {'G', "Wins",    "images/characters/flora_wins.png",    0.00f, false}
}};

constexpr AgentSpeechLines kStandbyMsgs[] = {
    {"Look closely!", "Tap the right one!"},
    {"You can do it!", "Find the target!"}
};
constexpr AgentSpeechLines kTrueMsgs[] = {
    {"That's right!", "Awesome find!"},
    {"Correct!", "Good eye!"}
};
constexpr AgentSpeechLines kHappyMsgs[] = {
    {"Yay! So happy!", "Keep going!"},
    {"Woohoo!", "You're amazing!"}
};
constexpr AgentSpeechLines kWrongMsgs[] = {
    {"Oops! Not that!", "Try another one!"},
    {"Almost!", "Check the picture!"}
};
constexpr AgentSpeechLines kUpsetMsgs[] = {
    {"Hmm, careful!", "Look at the top!"},
    {"Wrong again!", "Find the match!"}
};
constexpr AgentSpeechLines kLostMsgs[] = {
    {"Oh no! Time's up!", "Let's try again!"}
};
constexpr AgentSpeechLines kWinsMsgs[] = {
    {"Hooray! You won!", "Gold star for you!"}
};

} // namespace

FloraAgentFSM::FloraAgentFSM() = default;

const AgentStateMetadata& FloraAgentFSM::metadataFor(AgentState state) {
    auto idx = static_cast<size_t>(state);
    if (idx >= kStateMetadata.size()) {
        return kStateMetadata[0];
    }
    return kStateMetadata[idx];
}

const char* FloraAgentFSM::eventName(AgentEvent event) {
    switch (event) {
        case AgentEvent::Reset:               return "Reset";
        case AgentEvent::CorrectAnswer:       return "CorrectAnswer";
        case AgentEvent::FeedbackStep:        return "FeedbackStep";
        case AgentEvent::WrongAnswer:         return "WrongAnswer";
        case AgentEvent::RepeatedWrongAnswer: return "RepeatedWrongAnswer";
        case AgentEvent::FeedbackTimeout:     return "FeedbackTimeout";
        case AgentEvent::MissionFailed:       return "MissionFailed";
        case AgentEvent::MissionComplete:     return "MissionComplete";
    }
    return "Unknown";
}

bool FloraAgentFSM::lookupTransition(AgentState current, AgentEvent event, AgentState& outNext) {
    if (event == AgentEvent::Reset) {
        outNext = AgentState::Standby;
        return true;
    }
    for (const auto& rule : kTransitionTable) {
        if (rule.from == current && rule.event == event) {
            outNext = rule.to;
            return true;
        }
    }
    return false;
}

void FloraAgentFSM::enterState(AgentState nextState, AgentEvent triggerEvent) {
    AgentState prev = currentState_;
    currentState_ = nextState;
    stateElapsed_ = 0.0f;
    ++messageSeed_;

    const auto& prevMeta = metadataFor(prev);
    const auto& nextMeta = metadataFor(nextState);
    aout << "FloraAgentFSM: [" << prevMeta.code << ":" << prevMeta.name
         << "] --(" << eventName(triggerEvent) << ")--> ["
         << nextMeta.code << ":" << nextMeta.name << "]" << std::endl;

    if (onTransition_) {
        onTransition_(prev, nextState, triggerEvent);
    }
}

bool FloraAgentFSM::dispatch(AgentEvent event) {
    AgentState next = currentState_;
    if (!lookupTransition(currentState_, event, next)) {
        return false;
    }
    enterState(next, event);
    return true;
}

void FloraAgentFSM::onPlayerCorrectTap() {
    dispatch(AgentEvent::CorrectAnswer);
}

void FloraAgentFSM::onPlayerWrongTap(int consecutiveWrongCount) {
    if (consecutiveWrongCount >= 2) {
        dispatch(AgentEvent::RepeatedWrongAnswer);
    } else {
        dispatch(AgentEvent::WrongAnswer);
    }
}

void FloraAgentFSM::update(float dt) {
    stateElapsed_ += dt;

    const auto& meta = metadataFor(currentState_);
    if (meta.autoDurationSec > 0.0f && stateElapsed_ >= meta.autoDurationSec) {
        if (meta.chainsToHappy) {
            dispatch(AgentEvent::FeedbackStep);
        } else {
            dispatch(AgentEvent::FeedbackTimeout);
        }
    }
}

AgentSpeechLines FloraAgentFSM::currentSpeech() const {
    switch (currentState_) {
        case AgentState::Standby: return kStandbyMsgs[messageSeed_ % 2];
        case AgentState::True:    return kTrueMsgs[messageSeed_ % 2];
        case AgentState::Happy:   return kHappyMsgs[messageSeed_ % 2];
        case AgentState::Wrong:   return kWrongMsgs[messageSeed_ % 2];
        case AgentState::Upset:   return kUpsetMsgs[messageSeed_ % 2];
        case AgentState::Lost:    return kLostMsgs[0];
        case AgentState::Wins:    return kWinsMsgs[0];
    }
    return kStandbyMsgs[0];
}

} // namespace flora
