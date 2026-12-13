# Custom Firmware Features

Chad's additions to Meshtastic, on branch `custom/heltec-v3-stable` of the fork `chadbone360/firmware`.
The branch sits on upstream 2.7.26 (`54e0d8d0a`). This file lists what each custom build adds, which radio runs
which build, and what goes into the next flash. Node inventory and Home Assistant notes live in
[`../meshtastic/README.md`](../meshtastic/README.md).

## Features in the Firmware

| Feature | Added | Commit | Code | Turned on by |
| --- | --- | --- | --- | --- |
| **Echo reply.** A text that starts with `echo` or `Echo` (then a space or the end) gets `received = <text>` back. A FamBam message is answered on FamBam, and a DM is answered by DM. "Chad: echo test" is ignored. Reply sent without ack. | 2026-09-15 | `e9e82fa37` | `src/modules/EchoReply.h`, `ReplyBotModule.cpp`; test `test/test_echo_reply` | `-D MESHTASTIC_EXCLUDE_REPLYBOT=0` (the `*-echo` envs) |
| **Location echo.** `loc`, `Loc`, `gps`, `Gps` or `GPS` (not `LOC`, as echo ignores `ECHO`), alone or followed by the radio's short name or last four hex digits of its node number (`loc mel`, `gps d068`: only that radio answers), gets one text back, for example `Mel 7BD8 @ 38.81234,-91.23915 alt 182 m | 3D fix, 9 sats, HDOP 1.2 | 2 min ago | 34 mph NE | batt 87%`. Without a GPS lock: sats in view and the last fix with its age (kept by the module, because the firmware clears its own position when lock is lost). A fixed or phone-supplied position is labelled as such. **Family only:** a favorite, anyone asking on a private channel (FamBam), or a DM from a node last heard on a private channel. **Private only:** never answered on a channel with a well-known key (LongFast); a PKI DM is answered by PKI DM or not at all. | 2026-12-13 | `6e715011b` (P16), then the family rule, `gps` and last-fix memory (the 54) | `src/modules/LocationReply.h`, `ReplyBotModule.*`; test `test/test_location_reply` | `-D LOCATION_ECHO=1`: `heltec-v3-echo`, `heltec-v4-mel` |
| **Position DM to Gate.** With a GPS lock, sends a `Position` protobuf on `PRIVATE_APP` (256) as a PKI DM to `POSITION_DM_DEST`: once at boot, then after moving 200 m (at most every 2 min), or every 30 min while parked. No ack, background priority. It waits until it has the destination's public key. An MQTT gateway without the FamBam key still uploads a PKI DM, so the position can reach Home Assistant through MeshSTL gateways. | 2026-12-12 | `a8dc773a8` | `src/modules/PositionDmModule.*`, `PositionDmPolicy.h`; test `test/test_position_dm` | `-D POSITION_DM_DEST=0x0810487c` (tuning: `POSITION_DM_MIN_SECS`, `POSITION_DM_MAX_SECS`, `POSITION_DM_MIN_METERS`) |

Build environments (all `board_level = extra`):

| Env | Variant file | Adds |
| --- | --- | --- |
| `heltec-v3-echo` (the default env) | `variants/esp32s3/heltec_v3/platformio.ini` | Echo + location echo |
| `heltec-v4-echo` | `variants/esp32s3/heltec_v4/platformio.ini` | Echo |
| `heltec-v4-mel` | same | Echo + location echo + position DM to Gate |
| `rak11200-echo` | `variants/esp32/rak11200/platformio.ini` | Echo (built for Gate, not flashed) |

## What Each Radio Runs

| Radio | Node ID | Build | Flashed | Backup before flash |
| --- | --- | --- | --- | --- |
| Com1 (Heltec V3) | `!0408d068` | `heltec-v3-echo` @ `6e715011b` (location echo without the family rule, `gps` or last-fix memory) | 2026-12-13, USB on the P16 (app0 only) | see [Com1 in the Meshtastic notes](../meshtastic/README.md) |
| Com2 (Heltec V3) | `!0408ede4` | `heltec-v3-echo` @ `e9e82fa37` | before 2026-12-04 (echo confirmed then) | `meshtastic-device-backups/heltec-v3-0408ede4-pre-echo-2026-08-07-fullflash.bin` |
| Mel (Heltec V4, car) | `!49b57bd8` | `heltec-v4-mel` with the merged location echo (this commit) | 2026-12-13, USB on the 54 (app0 only; settings, keys, channels unchanged) | `~/backups/meshtastic/heltec_v4_mel_7bd8_20261213_154914/` on the 54 (image, flash log, `--info` before and after). Before that: `heltec_v4_mel_7bd8_20261212_204717/` |

All other radios run stock firmware. Com1 is stock 2.7.26, and the T-Deck is stock 2.7.26 MUI.

## Next Upload

Add these before the next flash. Tick each one off and move it to the table above once it runs on a radio.

### 1. Location echo: on Com1 and Mel

Built twice on 2026-12-13: on the P16 for Com1 (`6e715011b`) and on the 54 for Mel. The two were merged on the P16
version, adding the 54's family rule, the `gps` trigger and the last-fix memory. Com1 still runs `6e715011b`, so it
answers anyone on a private channel or by PKI DM until it is reflashed. Com2 (`heltec-v3-echo`) gets it at its next flash. The
Truck is on stock firmware; a `tbeam-s3-core` echo env would be needed. Mel was tested on air from Gate by PKI DM (`loc`,
`gps`, `loc mel`), indoors with 0 sats, so only the no-fix text has been seen from it. Gate and the Truck were made
favorites on Mel the same day.

### 2. Housekeeping before the next flash

- **Push the branch.** `a8dc773a8` (V4 builds and position DM) is only local on the 54 and has not been pushed to
  the fork.
- **Test the position DM on air.** Mel had no GPS fix indoors on 2026-12-12, so it has never sent one. Home
  Assistant's MeshSTL listener (`device_tracker.meshstl_49b57bd8`) has not received one yet either.
- Take a full flash backup of each radio before flashing it, and record it in the table above.
