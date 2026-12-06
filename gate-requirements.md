# Requirements: Gate controller

Each requirement is linked to the tests that check it.

| ID | Topic | Requirement | Tests |
| --- | --- | --- | --- |
| R01 | Idle | A closed gate with no vehicle does nothing: motors and lamp are off. | `test_closed_with_no_vehicle_is_quiet` |
| R02 | Open on vehicle | A detected vehicle starts the opening movement and switches the warning lamp on. | `test_vehicle_starts_opening` |
| R03 | Open limit | The opening movement ends at the open limit switch. | `test_limit_open_ends_opening` |
| R04 | Hold time | The gate stays open for 8 s and then starts to close. | `test_open_holds_then_closes` |
| R05 | Hold restart | A vehicle or an obstruction in the open gate restarts the hold time. | `test_vehicle_restarts_hold_timer`<br>`test_obstruction_restarts_hold_timer` |
| R06 | Pre-warning | The warning lamp is on during the last 3 s of the hold time. | `test_warning_lamp_before_closing` |
| R07 | Safety reversal | A vehicle or an obstruction while closing makes the gate open again. | `test_obstruction_while_closing_reopens`<br>`test_vehicle_while_closing_reopens` |
| R08 | Close limit | The closing movement ends at the closed limit switch. | `test_limit_closed_ends_closing` |
| R09 | Travel timeout | If a movement takes longer than 15 s, the motor is switched off and a fault is set. | `test_opening_timeout_is_fault`<br>`test_closing_timeout_is_fault` |
| R10 | Invalid limits | Both limit switches active at the same time is a fault, and the reset has no effect while it lasts. | `test_both_limits_active_is_fault`<br>`test_reset_ignored_when_limits_conflict` |
| R11 | Reset | A fault needs the reset button. After the reset the gate moves in the opening direction. | `test_fault_needs_reset` |
| R12 | Reset outside fault | The reset button has no effect when there is no fault. | `test_reset_outside_fault_has_no_effect` |
| R13 | Motor interlock | Both motor outputs are never active at the same time. | `test_motors_never_on_together` |
| R14 | Counter rollover | All timers keep working when the 32 bit millisecond counter wraps around. | `test_timers_survive_millis_rollover` |

## Other properties

- The state machine does not use any Arduino function, so it can be compiled and tested on a computer.
- The code compiles with `-std=c++11 -Wall -Wextra -Werror`.
