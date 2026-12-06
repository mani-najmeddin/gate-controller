#ifndef GATE_LOGIC_H
#define GATE_LOGIC_H

#include <stdint.h>

namespace gate {

enum class State : uint8_t { Closed, Opening, Open, Closing, Fault };

enum class FaultCode : uint8_t { None, TravelTimeout, InvalidLimits };

struct Config {
    uint32_t holdOpenMs;
    uint32_t warningLeadMs;
    uint32_t maxTravelMs;
};

struct Inputs {
    bool vehicleDetected;
    bool obstruction;
    bool limitOpen;
    bool limitClosed;
    bool resetButton;
};

struct Outputs {
    bool motorOpen;
    bool motorClose;
    bool warningLamp;
};

class Controller {
public:
    explicit Controller(const Config& config)
        : config_(config),
          state_(State::Closed),
          fault_(FaultCode::None),
          enteredMs_(0),
          holdStartMs_(0) {}

    Outputs step(const Inputs& in, uint32_t nowMs) {
        if (in.limitOpen && in.limitClosed && state_ != State::Fault) {
            enter(State::Fault, nowMs);
            fault_ = FaultCode::InvalidLimits;
        }

        switch (state_) {
            case State::Closed:
                if (in.vehicleDetected) {
                    enter(State::Opening, nowMs);
                }
                break;

            case State::Opening:
                if (in.limitOpen) {
                    enter(State::Open, nowMs);
                    holdStartMs_ = nowMs;
                } else if (elapsed(nowMs, enteredMs_) >= config_.maxTravelMs) {
                    enter(State::Fault, nowMs);
                    fault_ = FaultCode::TravelTimeout;
                }
                break;

            case State::Open:
                if (in.vehicleDetected || in.obstruction) {
                    holdStartMs_ = nowMs;
                } else if (elapsed(nowMs, holdStartMs_) >= config_.holdOpenMs) {
                    enter(State::Closing, nowMs);
                }
                break;

            case State::Closing:
                if (in.obstruction || in.vehicleDetected) {
                    enter(State::Opening, nowMs);
                } else if (in.limitClosed) {
                    enter(State::Closed, nowMs);
                } else if (elapsed(nowMs, enteredMs_) >= config_.maxTravelMs) {
                    enter(State::Fault, nowMs);
                    fault_ = FaultCode::TravelTimeout;
                }
                break;

            case State::Fault:
                if (in.resetButton && !(in.limitOpen && in.limitClosed)) {
                    fault_ = FaultCode::None;
                    enter(State::Opening, nowMs);
                }
                break;
        }

        return outputs(nowMs);
    }

    State state() const { return state_; }
    FaultCode fault() const { return fault_; }

private:
    static uint32_t elapsed(uint32_t nowMs, uint32_t sinceMs) {
        return (uint32_t)(nowMs - sinceMs);
    }

    void enter(State next, uint32_t nowMs) {
        state_ = next;
        enteredMs_ = nowMs;
    }

    Outputs outputs(uint32_t nowMs) const {
        Outputs out;
        out.motorOpen = (state_ == State::Opening);
        out.motorClose = (state_ == State::Closing);

        bool moving = out.motorOpen || out.motorClose;
        bool closingSoon = false;
        if (state_ == State::Open && config_.warningLeadMs > 0) {
            uint32_t held = elapsed(nowMs, holdStartMs_);
            closingSoon = held + config_.warningLeadMs >= config_.holdOpenMs;
        }
        out.warningLamp = moving || closingSoon || state_ == State::Fault;
        return out;
    }

    Config config_;
    State state_;
    FaultCode fault_;
    uint32_t enteredMs_;
    uint32_t holdStartMs_;
};

}

#endif
