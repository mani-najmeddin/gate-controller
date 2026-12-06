#include <cstdint>
#include <cstdio>
#include "../gate_firmware/gate_logic.h"

using namespace gate;

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        checks++;                                                          \
        if (!(cond)) {                                                     \
            failures++;                                                    \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);    \
        }                                                                  \
    } while (0)

static Config config() { return Config{8000UL, 3000UL, 15000UL}; }

static Inputs idleInputs() {
    Inputs in;
    in.vehicleDetected = false;
    in.obstruction = false;
    in.limitOpen = false;
    in.limitClosed = true;
    in.resetButton = false;
    return in;
}

static Inputs midTravel() {
    Inputs in = idleInputs();
    in.limitClosed = false;
    return in;
}

static Inputs fullyOpen() {
    Inputs in = idleInputs();
    in.limitClosed = false;
    in.limitOpen = true;
    return in;
}

static void driveToOpen(Controller& c, uint32_t& now) {
    Inputs v = idleInputs();
    v.vehicleDetected = true;
    c.step(v, now);
    now += 1000;
    c.step(midTravel(), now);
    now += 1000;
    c.step(fullyOpen(), now);
}

static void test_closed_with_no_vehicle_is_quiet() {
    Controller c(config());
    Outputs o = c.step(idleInputs(), 0);
    CHECK(c.state() == State::Closed);
    CHECK(!o.motorOpen && !o.motorClose && !o.warningLamp);
}

static void test_vehicle_starts_opening() {
    Controller c(config());
    Inputs in = idleInputs();
    in.vehicleDetected = true;
    Outputs o = c.step(in, 100);
    CHECK(c.state() == State::Opening);
    CHECK(o.motorOpen && !o.motorClose && o.warningLamp);
}

static void test_limit_open_ends_opening() {
    Controller c(config());
    uint32_t now = 0;
    driveToOpen(c, now);
    CHECK(c.state() == State::Open);
}

static void test_opening_timeout_is_fault() {
    Controller c(config());
    Inputs v = idleInputs();
    v.vehicleDetected = true;
    c.step(v, 0);
    Outputs before = c.step(midTravel(), 14999);
    CHECK(c.state() == State::Opening);
    CHECK(before.motorOpen);
    Outputs after = c.step(midTravel(), 15000);
    CHECK(c.state() == State::Fault);
    CHECK(c.fault() == FaultCode::TravelTimeout);
    CHECK(!after.motorOpen && !after.motorClose && after.warningLamp);
}

static void test_open_holds_then_closes() {
    Controller c(config());
    uint32_t now = 0;
    driveToOpen(c, now);
    uint32_t openedAt = now;
    c.step(fullyOpen(), openedAt + 7999);
    CHECK(c.state() == State::Open);
    Outputs o = c.step(fullyOpen(), openedAt + 8000);
    CHECK(c.state() == State::Closing);
    CHECK(o.motorClose);
}

static void test_vehicle_restarts_hold_timer() {
    Controller c(config());
    uint32_t now = 0;
    driveToOpen(c, now);
    uint32_t openedAt = now;
    Inputs v = fullyOpen();
    v.vehicleDetected = true;
    c.step(v, openedAt + 6000);
    c.step(fullyOpen(), openedAt + 13999);
    CHECK(c.state() == State::Open);
    c.step(fullyOpen(), openedAt + 14000);
    CHECK(c.state() == State::Closing);
}

static void test_obstruction_restarts_hold_timer() {
    Controller c(config());
    uint32_t now = 0;
    driveToOpen(c, now);
    uint32_t openedAt = now;
    Inputs b = fullyOpen();
    b.obstruction = true;
    c.step(b, openedAt + 7000);
    c.step(fullyOpen(), openedAt + 14999);
    CHECK(c.state() == State::Open);
}

static void test_warning_lamp_before_closing() {
    Controller c(config());
    uint32_t now = 0;
    driveToOpen(c, now);
    uint32_t openedAt = now;
    CHECK(!c.step(fullyOpen(), openedAt + 4999).warningLamp);
    CHECK(c.step(fullyOpen(), openedAt + 5000).warningLamp);
}

static void test_obstruction_while_closing_reopens() {
    Controller c(config());
    uint32_t now = 0;
    driveToOpen(c, now);
    c.step(fullyOpen(), now + 8000);
    CHECK(c.state() == State::Closing);
    Inputs b = midTravel();
    b.obstruction = true;
    Outputs o = c.step(b, now + 9000);
    CHECK(c.state() == State::Opening);
    CHECK(o.motorOpen && !o.motorClose);
}

static void test_vehicle_while_closing_reopens() {
    Controller c(config());
    uint32_t now = 0;
    driveToOpen(c, now);
    c.step(fullyOpen(), now + 8000);
    Inputs v = midTravel();
    v.vehicleDetected = true;
    c.step(v, now + 9000);
    CHECK(c.state() == State::Opening);
}

static void test_limit_closed_ends_closing() {
    Controller c(config());
    uint32_t now = 0;
    driveToOpen(c, now);
    c.step(fullyOpen(), now + 8000);
    Outputs o = c.step(idleInputs(), now + 18000);
    CHECK(c.state() == State::Closed);
    CHECK(!o.motorClose && !o.warningLamp);
}

static void test_closing_timeout_is_fault() {
    Controller c(config());
    uint32_t now = 0;
    driveToOpen(c, now);
    c.step(fullyOpen(), now + 8000);
    c.step(midTravel(), now + 8000 + 15000);
    CHECK(c.state() == State::Fault);
    CHECK(c.fault() == FaultCode::TravelTimeout);
}

static void test_both_limits_active_is_fault() {
    Controller c(config());
    Inputs in = idleInputs();
    in.limitOpen = true;
    Outputs o = c.step(in, 0);
    CHECK(c.state() == State::Fault);
    CHECK(c.fault() == FaultCode::InvalidLimits);
    CHECK(!o.motorOpen && !o.motorClose);
}

static void test_fault_needs_reset() {
    Controller c(config());
    Inputs v = idleInputs();
    v.vehicleDetected = true;
    c.step(v, 0);
    c.step(midTravel(), 15000);
    CHECK(c.state() == State::Fault);
    c.step(idleInputs(), 16000);
    CHECK(c.state() == State::Fault);
    Inputs r = midTravel();
    r.resetButton = true;
    Outputs o = c.step(r, 17000);
    CHECK(c.state() == State::Opening);
    CHECK(c.fault() == FaultCode::None);
    CHECK(o.motorOpen);
}

static void test_reset_ignored_when_limits_conflict() {
    Controller c(config());
    Inputs in = idleInputs();
    in.limitOpen = true;
    in.resetButton = true;
    c.step(in, 0);
    c.step(in, 1000);
    CHECK(c.state() == State::Fault);
}

static void test_reset_outside_fault_has_no_effect() {
    Controller c(config());
    Inputs r = idleInputs();
    r.resetButton = true;
    c.step(r, 0);
    CHECK(c.state() == State::Closed);
}

static void test_motors_never_on_together() {
    Controller c(config());
    uint32_t now = 0;
    Inputs script[] = {idleInputs(), midTravel(), fullyOpen(), midTravel(), idleInputs()};
    for (int round = 0; round < 40; round++) {
        Inputs in = script[round % 5];
        in.vehicleDetected = (round % 7 == 0);
        in.obstruction = (round % 11 == 0);
        Outputs o = c.step(in, now);
        CHECK(!(o.motorOpen && o.motorClose));
        now += 2500;
    }
}

static void test_timers_survive_millis_rollover() {
    Controller c(config());
    uint32_t now = 0xFFFFFFFFUL - 3000UL;
    Inputs v = idleInputs();
    v.vehicleDetected = true;
    c.step(v, now);
    c.step(fullyOpen(), now + 1000);
    c.step(fullyOpen(), now + 1000 + 7999);
    CHECK(c.state() == State::Open);
    c.step(fullyOpen(), now + 1000 + 8000);
    CHECK(c.state() == State::Closing);
}

int main() {
    test_closed_with_no_vehicle_is_quiet();
    test_vehicle_starts_opening();
    test_limit_open_ends_opening();
    test_opening_timeout_is_fault();
    test_open_holds_then_closes();
    test_vehicle_restarts_hold_timer();
    test_obstruction_restarts_hold_timer();
    test_warning_lamp_before_closing();
    test_obstruction_while_closing_reopens();
    test_vehicle_while_closing_reopens();
    test_limit_closed_ends_closing();
    test_closing_timeout_is_fault();
    test_both_limits_active_is_fault();
    test_fault_needs_reset();
    test_reset_ignored_when_limits_conflict();
    test_reset_outside_fault_has_no_effect();
    test_motors_never_on_together();
    test_timers_survive_millis_rollover();

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
