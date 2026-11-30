# udev rule

`99-loading-station.rules` gives the loading station Arduino Mega a stable device name,
`/dev/loading_station`, so the ROS 2 node does not depend on whether Linux calls it
`ttyUSB0`, `ttyUSB1` or `ttyACM0`.

## What the rule matches

The Mega on this station is a CH340 clone (USB ID `1a86:7523`). CH340 boards have no
USB serial number, so the rule also matches the **physical USB port** (`ID_PATH`). Plug
the board into the same socket each time. The rule file contains a commented fallback
that matches only the vendor and model, which is safe only when no other CH340 board is
connected to the same computer.

The values in the file belong to the Pi this was developed on. On another Pi (or another
socket) read your own values and edit the rule.

## Get your values

Plug in only the Mega, find its device (`ls /dev/ttyUSB* /dev/ttyACM*`), then:

```bash
udevadm info -q property -n /dev/ttyUSB0 | grep -E 'ID_VENDOR_ID|ID_MODEL_ID|ID_SERIAL_SHORT|ID_PATH='
```

- If `ID_SERIAL_SHORT` exists (genuine Arduino boards), match on `ID_SERIAL_SHORT` instead of `ID_PATH`.
- If it does not (CH340 clones), match on `ID_PATH` as the file does.

## Install

```bash
cd loading_zone_ws/udev
sudo cp 99-loading-station.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger
```

Unplug and replug the Mega, then check:

```bash
ls -l /dev/loading_station          # -> ttyUSB0
```

## Permissions

The rule sets the group to `dialout`. Your user must be in it:

```bash
sudo usermod -aG dialout $USER      # then log out and back in
```

## Troubleshooting

| Problem | Fix |
|---|---|
| Symlink does not appear | Run `udevadm test $(udevadm info -q path -n /dev/ttyUSB0)` and look for `99-loading-station.rules`. If the file is read but no link is created, a match value (vendor, model or path) is wrong. |
| `/dev/ttyUSB0` disappears right after plugging in | Ubuntu's `brltty` can grab CH340 chips: `sudo apt remove brltty` |
| `Permission denied` lines in `udevadm test` | Normal when run without `sudo`; it is a dry run |
| Works in one USB socket only | The rule matches the port path. Use the fallback line, or edit `ID_PATH` |