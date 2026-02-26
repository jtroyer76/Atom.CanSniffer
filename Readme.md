# CAN Bus Sniffer

Passive CAN bus listener for reverse-engineering CAN protocols.

## Hardware

- M5Stack Atom Lite
- ATOMIC CANBus Base (CA-IS3050G) — SKU A103
- Wires to tap into CAN bus (CAN-H, CAN-L, GND)

## Wiring

Connect the ATOMIC CANBus Base terminal block to the
CAN bus. You can tap in parallel at any point on the daisy chain
between batteries, or at the end (add 120Ω terminator if last device).

- CAN-H → DEVICE CAN-H
- CAN-L → DEVICE CAN-L
- GND → DEVICE GND (the base is isolated, but GND reference helps)

Power the Atom Lite via USB-C.

## Building & Flashing

### PlatformIO to build and flash

Use platform.io to build and flash onto your device.

## Usage

Open serial monitor at 115200 baud. Frames appear as:

```
(12.345) can0 351#E803E803DC000000
(12.346) can0 355#64000000
(12.347) can0 356#240D0000DC00
```

This format is compatible with candump logs. You can save the
output to a file and analyze later.

### LED Status

- 🟢 Green = receiving CAN frames
- 🔵 Blue = idle, no traffic
- 🔴 Red = error (wrong bus speed? wiring issue?)

### Button

Press the Atom's button to print a frame/error count summary.

## Known Victron CAN-BMS Arbitration IDs

These are documented and you'll see them if the battery is talking Victron:

| ID    | Description                        |
| ----- | ---------------------------------- |
| 0x351 | Charge voltage/current limits      |
| 0x355 | SOC, SOH                           |
| 0x356 | Pack voltage, current, temperature |
| 0x35A | Alarm/warning flags                |
| 0x35E | Battery manufacturer name (ASCII)  |
| 0x35F | Battery model/chemistry            |
| 0x372 | Bank info (installed/available Ah) |

Any IDs NOT in this list are likely the battery's own inter-battery protocol —
that's where cell voltages probably live.

## Decoding Tips

- Cell voltages are likely 16-bit unsigned, big-endian
- 3350 = 3.350V, 3280 = 3.280V (millivolts)
- Look for groups of 4 values in the 2800-3650 range
- Compare with SOK Battery app readings to confirm
- With 3 batteries, look for 3 different source IDs
  each carrying 4 cell values

## CAN Bus Speed

Default is 500 kbit/s (standard for Victron BMS-CAN).
If you see only errors, try changing CAN_SPEED in the sketch
to TWAI_TIMING_CONFIG_250KBITS().
