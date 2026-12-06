#include <cstdint>
#include <cstdio>
#include "../gate_firmware/gate_logic.h"

using namespace gate;

struct Window {
    double from;
    double to;
};

static bool inside(const Window* windows, int count, double t) {
    for (int i = 0; i < count; i++) {
        if (t >= windows[i].from && t < windows[i].to) return true;
    }
    return false;
}

int main() {
    Controller controller(Config{8000UL, 3000UL, 15000UL});

    const Window vehicle[] = {{5.0, 8.0}, {27.0, 29.0}, {80.0, 83.0}};
    const Window obstruction[] = {{42.0, 44.0}};
    const Window reset[] = {{112.0, 113.0}};
    const Window jam[] = {{85.0, 110.0}};

    const double dt = 0.1;
    const double speed = 9.0;
    const double endTime = 150.0;

    double position = 0.0;
    Outputs out = {false, false, false};

    std::printf("time_s,position_deg,state,vehicle,obstruction,reset,motor_open,motor_close,lamp\n");

    for (int i = 0; i * dt <= endTime + 1e-9; i++) {
        double t = i * dt;
        uint32_t nowMs = (uint32_t)(t * 1000.0 + 0.5);

        bool jammed = inside(jam, 1, t);
        if (!jammed) {
            if (out.motorOpen) position += speed * dt;
            if (out.motorClose) position -= speed * dt;
        }
        if (position > 90.0) position = 90.0;
        if (position < 0.0) position = 0.0;

        Inputs in;
        in.vehicleDetected = inside(vehicle, 3, t);
        in.obstruction = inside(obstruction, 1, t);
        in.resetButton = inside(reset, 1, t);
        in.limitOpen = position >= 90.0;
        in.limitClosed = position <= 0.0;

        out = controller.step(in, nowMs);

        std::printf("%.1f,%.2f,%d,%d,%d,%d,%d,%d,%d\n", t, position,
                    (int)controller.state(), in.vehicleDetected ? 1 : 0,
                    in.obstruction ? 1 : 0, in.resetButton ? 1 : 0,
                    out.motorOpen ? 1 : 0, out.motorClose ? 1 : 0,
                    out.warningLamp ? 1 : 0);
    }
    return 0;
}
