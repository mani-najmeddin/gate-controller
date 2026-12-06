# Automatic gate controller

Control software for a sliding or swing gate that opens when a vehicle approaches and closes again after a waiting time. It is written as a finite state machine for an Arduino Uno. The state machine is in a header file without hardware access, so it is tested and simulated on a normal computer.

## Behavior

| State | Motor | Lamp | Leaves the state when |
| --- | --- | --- | --- |
| Closed | off | off | a vehicle is detected |
| Opening | open | on | the open limit switch is reached, or the travel time of 15 s is exceeded (fault) |
| Open | off | on for the last 3 s | the hold time of 8 s has passed without a vehicle or obstruction |
| Closing | close | on | the closed limit switch is reached, a vehicle or obstruction appears (gate reopens), or the travel time is exceeded (fault) |
| Fault | off | on | the reset button is pressed |

Additional rules:

- A vehicle or an obstruction in the open gate restarts the hold timer.
- If both limit switches report active at the same time, the controller goes to Fault with the code `InvalidLimits`. A reset has no effect as long as this condition remains.
- After a reset the gate moves in the opening direction, because the position is not known and the open position is the safe one.
- The two motor outputs are never active at the same time.
- All timers use unsigned subtraction, so they keep working when the 32 bit millisecond counter wraps around.

```mermaid
stateDiagram-v2
    [*] --> Closed
    Closed --> Opening: vehicle
    Opening --> Open: limit open
    Opening --> Fault: travel timeout
    Open --> Closing: hold time over
    Closing --> Closed: limit closed
    Closing --> Opening: vehicle or obstruction
    Closing --> Fault: travel timeout
    Fault --> Opening: reset
```

## Project layout

```
gate_firmware/
    gate_firmware.ino      Arduino sketch (ultrasonic sensor, servo, inputs)
    gate_logic.h           State machine, no hardware access
test/
    test_gate.cpp          Unit tests, run on the computer
sim/
    simulate_gate.cpp      Scenario simulation with a simple gate model
    plot_gate.py           Creates the plot from the simulation output
results/
    gate_simulation.csv
    gate_simulation.png
docs/
    gate-requirements.md   Requirements and the tests that check them
.github/workflows/
    ci.yml                 Runs the tests on every push
```

## Run the tests and the simulation

Requirements: g++ with C++11, Python 3 with matplotlib.

```
make test
make sim
```

The test suite has 18 test cases with 78 checks. They cover every transition in the diagram above, the timers, the lamp pre-warning, both fault codes, the reset behavior, and the millisecond counter rollover. One test runs a long input sequence and verifies that both motor outputs are never active together.

## Simulation result

The scenario runs for 150 seconds. The gate is modeled as moving at 9 degrees per second between 0 and 90 degrees.

![Simulation](results/gate_simulation.png)

| Time | Event | Reaction |
| --- | --- | --- |
| 5 s | Vehicle arrives | Gate opens, fully open at 15 s |
| 23 s | Hold time over | Gate starts to close |
| 27 s | Second vehicle while closing | Gate reopens from 54 degrees |
| 42 s | Obstruction while closing | Gate reopens from 63 degrees |
| 63 s | No more events | Gate is closed |
| 80 s | Vehicle arrives, gate gets stuck at 44 degrees | After 15 s of travel time the motor is switched off, state Fault |
| 112 s | Reset button | Gate continues to open, then closes normally at 135 s |

## Hardware

The sketch runs in the Wokwi or Tinkercad Circuits simulators. The gate position is simulated in the sketch: the servo angle is moved one degree every 25 ms while a motor output is active, and the limit switches are derived from the angle. With a real gate these two lines would be replaced by reading physical limit switches.

| Part | Arduino pin |
| --- | --- |
| HC-SR04 trigger | 9 |
| HC-SR04 echo | 10 |
| Servo signal | 6 |
| Warning lamp (LED with resistor) | 8 |
| Reset button to GND | 2 |
| Obstruction input, pushbutton to GND (stands in for a light barrier) | 3 |

A vehicle counts as detected when the measured distance is below 80 cm in three consecutive measurements. This removes single wrong readings. The state changes are printed on the serial monitor at 9600 baud.

The timing values are set at the top of `gate_firmware.ino` in the `Config` structure (hold time, warning lead time, maximum travel time).

## Limits

The firmware was not compiled against the Arduino core in this repository setup. The state machine is tested on the computer and the sketch around it only does the hardware access.

## Requirements and CI

`docs/gate-requirements.md` links every requirement to the tests that check it. The workflow in `.github/workflows/ci.yml` runs the tests on every push.
