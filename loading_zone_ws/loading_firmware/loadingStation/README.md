# loadingStation (Arduino Mega firmware)

Firmware for the loading station. It drives three servos and takes commands over USB
serial from the ROS 2 node (or from a terminal such as `picocom` for bench testing).

> **Note for maintainers:** the potentiometer tuning files (`pot1/2/3.*`, `tune.*`,
> `tuned_angles.h`) are not documented yet.

## Hardware

- Arduino Mega 2560, connected to the Raspberry Pi by USB (115200 baud).
- 3 MG996r servos, one per station. Default signal pins are in `config.h`
  (`SERVO1_PIN` = 9, `SERVO2_PIN` = 10, `SERVO3_PIN` = 11).
- **Servo power:** a separate 5 V supply (for example a buck converter) with its ground
  connected to a Mega GND pin. Powering servos from the Mega 5 V pin or USB can brown
  out the board and drop the USB connection. A 470–1000 µF capacitor across the servo
  supply helps with current spikes.

| Servo | Command letter | Signal pin (default) |
|---|---|---|
| 1 | `q` | D9 |
| 2 | `w` | D10 |
| 3 | `e` | D11 |

## Files

| File | Purpose |
|---|---|
| `loadingStation.ino` | `setup()` / `loop()` only |
| `config.h` | Pins, start angles, compartment angles, timing, command letters |
| `servo1.*`, `servo2.*`, `servo3.*` | One module per servo: step, home, manual move, auto-return |
| `serial_protocols.*` | Line parser and replies |
| `pot1.*`, `pot2.*`, `pot3.*`, `tune.*`, `tuned_angles.h` | Potentiometer tuning (see below) |

## Behaviour

Each servo has a **start angle** and a list of **compartment angles** (`SERVO_NUM_STEPS`
of them, currently 3). One press of the servo's letter moves it to the next compartment
angle. After the last compartment it waits `SERVO_RESET_DELAY_MS`, returns to its start
angle by itself, and reports `RESET`. A press during that wait gets `ERR BUSY`.

## Serial protocol

115200 baud, ASCII, one command per line ending in `\n` (`\r` is ignored). Letters are
case-insensitive.

| Send | Meaning | Reply |
|---|---|---|
| `q` / `w` / `e` | Servo 1 / 2 / 3 to its next compartment | `STEP q 2 120` (compartment number, angle) or `ERR BUSY q` |
| `qh` | Start angle and reset the step counter | `HOME q 0` |
| `q90` | Servo 1 straight to 90° (tuning); resets the step counter | `OK q 90` |
| (automatic) | Servo returned to its start angle after the last compartment | `RESET q 0` |

Other replies: `READY loadingStation` after boot, `ERR UNKNOWN_CMD`, `ERR BAD_ARGS`,
`ERR OVERFLOW`.

## Configuration (`config.h`)

```cpp
#define SERVO1_START_ANGLE   0                   // also SERVO2_..., SERVO3_...
#define SERVO_NUM_STEPS      3                   // compartments per servo
const int SERVO1_STEP_ANGLES[SERVO_NUM_STEPS] = {60, 120, 180};   // also SERVO2_, SERVO3_
#define SERVO_RESET_DELAY_MS 800                 // hold on the last compartment
```

`SERVO_NUM_STEPS` must match `capacity` in the ROS 2 node's `loading_station.yaml`.

### Tuning angles over serial

1. Open a terminal on the board:
   `picocom -b 115200 --omap crlf --imap lfcrlf --echo /dev/loading_station`
   (`--omap crlf` matters: without it Enter sends a bare CR and nothing happens).
2. Move a servo with `q<angle>` (`q90`, `q120`, ...) until the position is right.
3. Write the start angle and each compartment angle into `config.h`, re-upload, and check
   with plain `q` presses.

Close the terminal (Ctrl-A, Ctrl-X) before starting the ROS 2 node. Only one program can
use the port.

## Upload

1. Open `loadingStation.ino` in the Arduino IDE (the folder name must stay `loadingStation`).
2. Board: *Arduino Mega or Mega 2560*, then the correct port.
3. Upload. Opening the serial port resets the Mega, so a `READY loadingStation` line
   appears a moment after you connect.
