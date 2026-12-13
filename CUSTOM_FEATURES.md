# Custom Firmware Features

Chad's additions to Meshtastic, on branch `custom/heltec-v3-stable` of the fork `chadbone360/firmware`.
The branch sits on upstream 2.7.26 (`54e0d8d0a`). This file lists what each custom build adds, which radio runs
which build, and what goes into the next flash. Node inventory and Home Assistant notes live in
[`../meshtastic/README.md`](../meshtastic/README.md).

## Features in the Firmware

| Feature | Added | Commit | Code | Turned on by |
| --- | --- | --- | --- | --- |
| **Echo reply.** A text that starts with `echo` or `Echo` (then a space or the end) gets `received = <text>` back. A FamBam message is answered on FamBam, and a DM is answered by DM. "Chad: echo test" is ignored. Reply sent without ack. | 2026-09-15 | `e9e82fa37` | `src/modules/EchoReply.h`, `ReplyBotModule.cpp`; test `test/test_echo_reply` | `-D MESHTASTIC_EXCLUDE_REPLYBOT=0` (the `*-echo` envs) |
| **Position DM to Gate.** With a GPS lock, sends a `Position` protobuf on `PRIVATE_APP` (256) as a PKI DM to `POSITION_DM_DEST`: once at boot, then after moving 200 m (at most every 2 min), or every 30 min while parked. No ack, background priority. It waits until it has the destination's public key. An MQTT gateway without the FamBam key still uploads a PKI DM, so the position can reach Home Assistant through MeshSTL gateways. | 2026-12-12 | `a8dc773a8` | `src/modules/PositionDmModule.*`, `PositionDmPolicy.h`; test `test/test_position_dm` | `-D POSITION_DM_DEST=0x0810487c` (tuning: `POSITION_DM_MIN_SECS`, `POSITION_DM_MAX_SECS`, `POSITION_DM_MIN_METERS`) |

Build environments (all `board_level = extra`):

| Env | Variant file | Adds |
| --- | --- | --- |
| `heltec-v3-echo` (the default env) | `variants/esp32s3/heltec_v3/platformio.ini` | Echo |
| `heltec-v4-echo` | `variants/esp32s3/heltec_v4/platformio.ini` | Echo |
| `heltec-v4-mel` | same | Echo + position DM to Gate |
| `rak11200-echo` | `variants/esp32/rak11200/platformio.ini` | Echo (built for Gate, not flashed) |

## What Each Radio Runs

| Radio | Node ID | Build | Flashed | Backup before flash |
| --- | --- | --- | --- | --- |
| Com2 (Heltec V3) | `!0408ede4` | `heltec-v3-echo` @ `e9e82fa37` | before 2026-12-04 (echo confirmed then) | `meshtastic-device-backups/heltec-v3-0408ede4-pre-echo-2026-08-07-fullflash.bin` |
| Mel (Heltec V4, car) | `!49b57bd8` | `heltec-v4-mel` @ `a8dc773a8` | 2026-12-12, USB on the 54 | `~/backups/meshtastic/heltec_v4_mel_7bd8_20261212_204717/` on the 54 |

All other radios run stock firmware. Com1 is stock 2.7.26, and the T-Deck is stock 2.7.26 MUI.

## Next Upload

Add these before the next flash. Tick each one off and move it to the table above once it runs on a radio.

### 1. Location echo (new, planned 2026-12-13)

A radio answers a location request with where it is and how good its fix is. This lets anyone on FamBam ask
Mel's car or the Truck where it is, even with no internet or Home Assistant.

- **Trigger:** `loc` or `Loc`, alone, as a FamBam message or a DM. It goes through the same matching as
  echo: the word must start the message, so "Chad: loc" is ignored. It needs its own word, because
  `echo loc` already returns `received = loc`. Optionally, `loc <short name>` answers only on the named radio,
  so a FamBam `loc` does not get a reply from every radio at once.
- **Reply** (one text, under about 200 bytes), for example:
  `Mel 7BD8 @ 38.81234,-91.23914 alt 182 m | 3D fix, 9 sats, HDOP 1.2 | 2 min ago | 34 mph NE | batt 87%`
  - position: `latitude_i`/`longitude_i` to 5 decimal places (about 1 m) and altitude;
  - fix: `fix_type` (none / 2D / 3D), `sats_in_view`, `HDOP` (or `PDOP`), `location_source` (GPS, fixed,
    phone);
  - age: now minus `localPosition.timestamp`, so a stale fix is obvious;
  - motion: `ground_speed` (km/h in firmware; send mph) and `ground_track` as a compass point;
  - battery percent, or "USB" when powered.
- **Without a fix:** `Mel 7BD8: no GPS fix (3 sats in view). Last fix 2 h ago at 38.81234,-91.23914`, or
  `never had a fix`.
- **Data is already there:** `GPS.cpp` fills `fix_type`, `fix_quality`, `HDOP`, `PDOP`, `sats_in_view`,
  `ground_speed`, `ground_track` and `timestamp` into `localPosition` (`NodeDB.h`), and `gpsStatus` has
  `getHasLock()` and `getNumSatellites()`. Some of these fields reach `localPosition` only when the matching
  position flags are set, so check this on the radio.
- **Privacy:** answer only on a private channel (FamBam) or by DM. **Never answer on LongFast** or any channel
  using the default key, because that would broadcast the car's location to anyone nearby. Echo currently
  answers on any channel, so this check is new.
- **Where:** keep the text building in a plain header like `EchoReply.h`, with a native unit test like
  `test/test_echo_reply`, and call it from `ReplyBotModule` before the echo check. Guard it with its own flag,
  for example `-D LOCATION_ECHO=1`, so it can be added to an env without echo.
- **Radios that need it:** Mel (`heltec-v4-mel`), Com2 (`heltec-v3-echo`; it has no GPS, so it reports its
  fixed position once one is set). The Truck's T-Beam Supreme would need a new `tbeam-s3-core` echo env, and it
  is still on stock firmware.

### 2. Housekeeping before the next flash

- **Push the branch.** `a8dc773a8` (V4 builds and position DM) is only local on the 54 and has not been pushed to
  the fork.
- **Test the position DM on air.** Mel had no GPS fix indoors on 2026-12-12, so it has never sent one. Home
  Assistant's MeshSTL listener (`device_tracker.meshstl_49b57bd8`) has not received one yet either.
- Take a full flash backup of each radio before flashing it, and record it in the table above.
