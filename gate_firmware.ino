#include <Servo.h>
#include "gate_logic.h"

const uint8_t TRIG_PIN = 9;
const uint8_t ECHO_PIN = 10;
const uint8_t SERVO_PIN = 6;
const uint8_t LAMP_PIN = 8;
const uint8_t RESET_PIN = 2;
const uint8_t OBSTRUCTION_PIN = 3;

const int ANGLE_CLOSED = 0;
const int ANGLE_OPEN = 90;
const uint32_t MOVE_STEP_MS = 25;

const uint16_t DETECT_DISTANCE_CM = 80;
const uint8_t DETECT_CONFIRM_COUNT = 3;
const uint32_t SENSOR_INTERVAL_MS = 60;

Servo servo;
gate::Controller controller(gate::Config{8000UL, 3000UL, 15000UL});

int angle = ANGLE_CLOSED;
uint32_t lastMoveMs = 0;
uint32_t lastSensorMs = 0;
uint8_t detectCount = 0;
bool vehicleDetected = false;
gate::State lastState = gate::State::Closed;

uint16_t readDistanceCm() {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    unsigned long duration = pulseIn(ECHO_PIN, HIGH, 25000UL);
    if (duration == 0) {
        return 999;
    }
    return (uint16_t)(duration / 58UL);
}

void updateVehicleDetection(uint32_t now) {
    if ((uint32_t)(now - lastSensorMs) < SENSOR_INTERVAL_MS) {
        return;
    }
    lastSensorMs = now;
    if (readDistanceCm() < DETECT_DISTANCE_CM) {
        if (detectCount < DETECT_CONFIRM_COUNT) detectCount++;
    } else {
        detectCount = 0;
    }
    vehicleDetected = detectCount >= DETECT_CONFIRM_COUNT;
}

void moveGate(const gate::Outputs& out, uint32_t now) {
    if ((uint32_t)(now - lastMoveMs) < MOVE_STEP_MS) {
        return;
    }
    lastMoveMs = now;
    if (out.motorOpen && angle < ANGLE_OPEN) {
        angle++;
        servo.write(angle);
    } else if (out.motorClose && angle > ANGLE_CLOSED) {
        angle--;
        servo.write(angle);
    }
}

const char* stateName(gate::State s) {
    switch (s) {
        case gate::State::Closed: return "CLOSED";
        case gate::State::Opening: return "OPENING";
        case gate::State::Open: return "OPEN";
        case gate::State::Closing: return "CLOSING";
        default: return "FAULT";
    }
}

void setup() {
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    pinMode(LAMP_PIN, OUTPUT);
    pinMode(RESET_PIN, INPUT_PULLUP);
    pinMode(OBSTRUCTION_PIN, INPUT_PULLUP);
    servo.attach(SERVO_PIN);
    servo.write(angle);
    Serial.begin(9600);
}

void loop() {
    uint32_t now = millis();
    updateVehicleDetection(now);

    gate::Inputs in;
    in.vehicleDetected = vehicleDetected;
    in.obstruction = digitalRead(OBSTRUCTION_PIN) == LOW;
    in.resetButton = digitalRead(RESET_PIN) == LOW;
    in.limitOpen = angle >= ANGLE_OPEN;
    in.limitClosed = angle <= ANGLE_CLOSED;

    gate::Outputs out = controller.step(in, now);
    moveGate(out, now);
    digitalWrite(LAMP_PIN, out.warningLamp ? HIGH : LOW);

    gate::State s = controller.state();
    if (s != lastState) {
        lastState = s;
        Serial.println(stateName(s));
    }
}
