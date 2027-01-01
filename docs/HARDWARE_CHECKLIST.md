# Hardware checklist - EH3D-NODE-BUNGARD-AUX

Run the automatic part first, then the steps by hand. Write the result next to each step (PASS / FAIL and what you saw) and keep the report file with the notes.

## Automatic part

```
python tools/selftest.py --host NODE --token HEADTOKEN --user admin --password PASS
```

The token and the password can also come from `EH3D_TOKEN` and `EH3D_PASSWORD`; they are never printed. The report `selftest_aux_<time>.txt` lands in the current folder. It reads the version, status, settings and their export (compared with itself, never applied), backup networks, temperature, rpm, light state, a camera picture, the stream, the RTSP answer and one laser reading. Nothing is changed on the node.

```
python tools/selftest.py --host NODE --token HEADTOKEN --active
```

After you type `SI` it switches the light ring on for 2 s and puts it back as it was. The laser calibration is never run by the tool.

## By hand

| Step | What to do | What must happen | Result |
|---|---|---|---|
| 1 | Open the stream address in a player (`/stream`, and the RTSP address of the panel) | A live picture, a few frames per second, no freezing for a minute | |
| 2 | Hold a flat target at a known distance and read the laser in the panel | The reading is within the error of the sensor; with nothing in front the status says out of range | |
| 3 | Run the laser calibration from the panel with the flat target | The offset changes and the reading matches the ruler afterwards | |
| 4 | Turn the spindle by hand or at low speed | The rpm shown matches a hand tachometer | |
| 5 | Warm the sensor with your hand or a hair dryer | The temperature rises; the warning appears at the configured level | |
| 6 | Light: switch on, change the level and the tone, switch off | The ring follows each change and never exceeds the ceiling | |
| 7 | Take a snapshot with the light on and with it off | Both are sharp enough to see a 0.8 mm hole | |
| 8 | Pull the network cable and plug it back | The node comes back and the stream resumes | |
| 9 | With the node on the bench and EH3D-SERVER next to it, name the node in a machine (`head_address`, `head_token`) and ask `GET /api/v1/machines/:id/head/status`, `POST .../head/measure?samples=5`, `GET .../head/light`, `POST .../head/light?on=1&level=60&tone=white&sectors=all` and `GET .../head/snapshot` | Each answers with the words and the status code of the node, and the keys are the ones of docs/CONTRACT.md | |
| 10 | Ask `POST /api/laser/calibrate?kind=offset&mm=100` and `GET /stream` straight from a program with the token, then without it | With the token they work (the calibration only while it is allowed in the settings); without it every request but the status is refused | |
| 11 | In the panel, signed in as administrator, change `protect_latch` and save; give a wrong password five times, then wait and give the right one. Then change the light level only | The node asks for the password, refuses the wrong ones and after five makes you wait (the sign-in waits too); with the right one it saves. The light level is saved with no question. No password appears in the log | |
| 12 | In the panel, create a user, set a password, make a viewer an administrator, change `temp_critical_c` and `rpm_max`, and switch `stream_allow_plain` on and off; then ask for a factory reset and cancel the box | Each asks for the password (switching off does not); a cancelled box changes nothing, and the node is not reset | |
| 13 | In the panel, signed in as administrator: export the settings, delete a test user, change the access token and change the Wi-Fi password; cancel the box once, then give the password. Then change only the node's name and the language | Each of the first four asks for the password and does nothing when the box is cancelled; the name and the language are saved with no question | |
| 14 | With `protect_output` on, measure the protect pin (or watch the relay) while the node powers up and while it restarts | The output stays low (stop) until the node has checked the spindle | |
| 15 | Set `rpm_max` below the speed of the spindle and turn it faster (a signal generator on the speed input is enough on the bench) | The output goes low and the panel says why; it closes again only below the limit minus `rpm_hysteresis` | |
| 16 | Warm the temperature sensor above `temp_critical_c` (or lower the limit) | The output goes low; it closes again only below the limit minus the hysteresis | |
| 17 | Pull off the wire of the temperature sensor, then the wire of the output | A silent sensor counts as hot; a loose output wire leaves the stop line open | |
| 18 | With `protect_latch` on, trip the output, remove the cause, cut the power and start again | The output stays low until somebody acknowledges it in the panel | |
