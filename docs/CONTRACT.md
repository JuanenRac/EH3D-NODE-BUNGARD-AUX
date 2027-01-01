# What the node says on the network

The programs of the machine (the server, the desktop programs, the phones) read the head through three requests. The words below are built in `core/protocol.hpp`, the judgement of the node on itself in `core/self_check.hpp`, and `core/head_sim.hpp` builds the very same answers for a head that is not there. A host test (`tests/test_head_sim.cpp`) reads this page and fails when a key or a code is in the page and not in the answer, or the other way round, so the page cannot go stale.

Nothing in this page has been checked against a head on a machine: it is checked against the simulator.

## HTTPS only

With `web.mode = https` plain HTTP only redirects (`308`) to the same address over HTTPS: none of the requests of this page is answered in clear, with or without the token. A program has to speak HTTPS to the node and trust its own certificate by its SHA-256 fingerprint (`cert_sha256` in the settings of the panel). If the HTTPS server cannot start, port 80 serves the panel alone: these requests answer `404` and the two routes of the server update `403 https_required`.

## `GET /api/status`

Always answered, with or without the token. One line of JSON; a program must ignore a key it does not know.

| Key | Type | Meaning |
|---|---|---|
| `node` | text | the name of the node |
| `version` | text | the version of the firmware |
| `camera` | bool | the camera is on and started |
| `camera_model` | text | `ov2640`, `ov5640` or empty |
| `laser` | bool | the laser is switched on in the settings |
| `rpm_sensor` | bool | the speed sensor is switched on in the settings |
| `rpm` | number | revolutions per minute |
| `temp_c` | number or null | the temperature of the spindle; null without a reading |
| `heat` | text | `unknown`, `ok`, `warm` or `hot` |
| `protect_open` | bool | the protect output is open: the spindle must not run |
| `uptime_s` | number | seconds since the start |
| `light` | bool | the ring of LEDs was found |
| `light_on` | bool | the ring is shining |
| `light_level` | number | 0 to 100 |
| `laser_mode` | text | `short` or `long` |
| `laser_budget_ms` | number | timing budget of the sensor |
| `laser_roi` | text | the receiving area, `WxH` |
| `laser_cal_offset_mm` | number | the offset found by the calibration |
| `laser_cal_xtalk_cps` | number | the crosstalk found by the calibration |
| `laser_cal_allowed` | bool | the calibration is allowed in the settings |
| `laser_last_mm` | number | the last reading of the laser, with the offsets |
| `laser_last_status` | text | `valid`, `sigma_high`, `signal_low`, `out_of_range`, `sensor_fault`, `other` or `none` |
| `laser_age_ms` | number | how old the last reading is; -1 when there is none |
| `temp_roms` | text | the DS18B20 found on the wire, separated by commas |
| `temp_rom_used` | text | the one that is read |
| `temp_resolution` | number | bits of the conversion |
| `temp_guess` | bool | the sensor was a guess among several |
| `rpm_input` | text | `digital` or `analog` |
| `rpm_quality` | text | `none`, `good` or `noisy` |
| `rpm_rejected` | number | pulses refused as noise |
| `rpm_level_mv` | number | analogue input: the level |
| `rpm_th_hi_mv` | number | analogue input: the high threshold |
| `rpm_th_lo_mv` | number | analogue input: the low threshold |
| `selfcheck` | text | `ok`, `warn`, `fail` or `off` (see below) |
| `selfcheck_codes` | text | the codes behind the verdict, separated by commas; empty when there are none |
| `protect_reason` | text | why the protect output is open now: `too_fast`, `hot`, `sensor_silent`, `no_pulses`, or `none` when it is closed. |
| `protect_trips` | number | how many times the protect output has opened since the start |
| `protect_last` | text | why it opened last (`none` when it has not) |
| `protect_last_s` | number | the running time, in seconds, of the last opening; -1 when it has not opened |
| `protect_latched` | bool | the protect output is held open until a person acknowledges it (setting `protect_latch`), even if no cause is present any more; it is kept through a restart and a loss of power |

The server hands the answer on as it is and reads none of its keys itself; a program that reads the status must ignore a key it does not know, and treat a key that is missing as not known.

## `POST /api/protect/ack`

Needs the token: a person signed in to the panel is not enough on this route (an administrator acknowledges from the panel, on the panel's own route). Acknowledges a protect output that the setting `protect_latch` holds open. It answers `ok`, `result` and `protect_open`: `result` is `cleared` (the output follows the causes again), `not_held` (nothing was held) or `still_active` (a cause is still present: the answer is `409` and nothing changes).

## `POST /api/measure[?samples=N]`

Needs the token. One measure of the height of the table under the head.

| Key | Type | Meaning |
|---|---|---|
| `ok` | bool | the measure can be used |
| `why` | text | `ok`, `no_readings`, `out_of_range`, `too_few` or `too_noisy` |
| `distance_mm` | number | the median of the readings kept, with the offsets |
| `sigma_mm` | number | their spread |
| `asked` | number | readings asked for |
| `used` | number | readings kept |
| `rejected` | number | odd readings thrown away |
| `refused` | number | readings the sensor itself refused |
| `status` | text | the commonest reason the sensor gave for refusing |
| `status_code` | number | and its number |

## The other requests

The same port serves five more requests, for the programs that look at the work. They need the token (a node with no token refuses them), given as `Authorization: Bearer <token>`. `?token=` is read only with the setting `aux_token_in_query`, off from the factory, because an address ends up in logs.

* `GET /stream` is the camera as MJPEG until the viewer closes it.
* `GET /api/snapshot` is one picture of the camera as JPEG; it answers `503` with `{"error":"no camera"}` or `{"error":"no picture"}` when there is none.
* `GET /api/light` is the state of the ring of LEDs as one line of JSON.
* `POST /api/light` changes the ring. The words go in the query: `on` (1 or 0), `level` (0 to 100), `tone`, `color` (six hexadecimal digits), `sectors`, and `cue` with `cue_ms` (100 to 600000) for a short signal. A word that does not fit is a `400` with `{"error":"bad_request","key":"<word>"}`; a ring that was not found is a `503` with `{"error":"no_light"}`.
* `POST /api/laser/calibrate?kind=offset|xtalk|reset&mm=N` calibrates the laser against a flat target `mm` away (10 to 4000; a reset needs none). It works only while the calibration is allowed in the settings; the answer says `ok` or `why` (`disabled`, `no_readings`, `bad_target`...).

The server asks for the status, the measure, the picture and the ring (`GET` and `POST /api/light`) with an empty body, so the node reads every word from the query. A host test cannot run these against a head on a machine; `tools/test_server_contract.py` compares the routes, the verbs, the words of the ring and the range of the readings of a measure with what the server asks for.

## The self-check

The node judges its own status against its settings and says it in `selfcheck` and `selfcheck_codes`. It never touches the hardware to do so. The limits are settings of `head.cfg`: `selfcheck_enabled`, `selfcheck_laser_age_max_s` and `selfcheck_grace_s` (for that many seconds after the start a reading that is not there yet is not a fault).

The verdict is `fail` when any code of severity `fail` is raised, `warn` when the worst is `warn`, `ok` when nothing above `info` is raised, and `off` when the check is switched off. A code is never reused for another meaning.

| Code | Severity | Raised when | Setting to look at |
|---|---|---|---|
| `AUX-C01` | fail | the camera is switched on but did not start | `camera_enabled` |
| `AUX-L01` | info | the laser has not given a reading since the start | `laser_enabled` |
| `AUX-L02` | fail | the laser sensor reports a fault | `laser_enabled` |
| `AUX-L03` | warn | the last laser reading is older than the limit | `selfcheck_laser_age_max_s` |
| `AUX-L04` | warn | the last laser reading had a weak signal or a high spread | `laser_sigma_max_mm` |
| `AUX-L05` | info | the calibration of the laser is allowed | `laser_calibration_enabled` |
| `AUX-R01` | warn | the pulses of the speed sensor are noisy | `rpm_input` |
| `AUX-R02` | fail | the spindle turns faster than `rpm_max` | `rpm_max` |
| `AUX-R03` | fail | the spindle is ordered to turn and the speed sensor reads 0 rpm (stalled); the node learns the order from the run input `spindle_run_gpio` and raises it after `rpm_start_ms` | `rpm_input` |
| `AUX-R04` | fail | the speed measurement is on and has no pin: it always reads 0 rpm | `rpm_gpio` |
| `AUX-T01` | fail | the temperature sensor is on and gives no reading | `temp_sensor` |
| `AUX-T02` | warn | the spindle is warm | `temp_warn_c` |
| `AUX-T03` | fail | the spindle is hot | `temp_critical_c` |
| `AUX-T04` | warn | several temperature sensors on the wire and none chosen | `temp_rom` |
| `AUX-P01` | warn | the protect output is switched off in the settings | `protect_output` |
| `AUX-P02` | warn | the protect output is open: the spindle must not run | |
| `AUX-P03` | fail | the protect output is on and has no pin: nothing stops the spindle | `protect_gpio` |
| `AUX-S01` | warn | the ring of LEDs is switched on in the settings but was not found | `light_enabled` |
| `AUX-S02` | warn | the node has no token: it refuses every command that changes something | `token` |
| `AUX-S03` | info | RTSP or ONVIF is on and has no password: nobody is served | `stream_password` |
| `AUX-U01` | warn | uploaded firmware is accepted with no signature and no newer version (bench setting) | `allow_unsigned_upload` |

## The login of the camera

* RTSP and the snapshot ask for Digest. The ONVIF user token is taken only as a digest, fresh within five minutes of the clock of the node (when it knows the time) and with a nonce that has not been used before. Basic and the plain ONVIF password are refused unless `stream_allow_plain` is on (off by default).
* The ONVIF route, the snapshot route and the RTSP port follow `admin_sources`: a source outside it gets `403` (RTSP: the connection is closed). Only the IPv4-mapped form of an IPv6 address counts as an IPv4 source; any other address is refused.
* A source that sends `stream_brake_tries` wrong logins in a row (5; 0 is no brake) is refused (`429`) for `stream_brake_first_wait_s` (2 s), and the wait doubles with each further wrong login up to `stream_brake_max_wait_s` (300 s). A right login puts the count back. Eight sources are kept at a time.
* The routes of the programs (`/api/status`, `/api/measure`, `/api/snapshot`, `/api/light`, `/stream`, ...) follow the same rules: a source outside `admin_sources` gets `403`, a source that sends `stream_brake_tries` wrong access tokens in a row gets `429` while it waits (the right token does not open it then), and a right token puts the count back. A request with no token counts as nothing. The switch `stream_allow_plain` is in the stream card of the panel.
* Wi-Fi over the USB setup protocol (Improv) is taken only while the node has no user.

## The simulator

`core/head_sim.hpp` is a head on a computer: a table that is not flat under a laser, a spindle that speeds up and heats, a ring of LEDs and a camera, with faults that can be switched on (camera down, laser fault or weak, a laser that glitches every third reading, noisy pulses, a spindle that stalls, missing temperature reading, ring not found). `answer("GET /api/status")` and `answer("POST /api/measure?samples=5")` give the bodies the firmware would send. The numbers of the table, of the noise and of the heating are made up for the simulation. `tests/head_sim_cli.cpp` is a small program that reads request lines and prints the answers, for a program that wants to read a head that is not there.

## Update sent by EH3D-SERVER

Off from the factory: with `server_update_enabled` on and the key of this node in `server_update_key`, EH3D-SERVER sends a signed image (protocol `eh3d-node-update/1`, described in the server's `docs/NODE_UPDATE.md`). `GET /api/v1/server-update` says the product, the board, the version, whether it is enabled and a nonce that is good once and for a minute (four are kept). `POST /api/v1/server-update/image` carries the `.sig` and the image with an HMAC-SHA256 of the request made with the key (`core/server_update.hpp`). There is no sign-in; the limit of the panel to the home network applies. The proof is checked before a byte of flash is written; a wrong one is counted and braked like a wrong password, in a count of its own. It is refused while the setting is off or there is no key, while the spindle turns or the protect output is held by its latch (the answer is `machine_armed`), and while another image is being written. The image is then checked as an upload is, never with the bench setting, and its version must be the one announced. With `web.mode = https` these two routes answer over HTTPS only, like every route of a program that asks for a token or a key: the server has to have the node registered with the scheme `https` and the fingerprint of its certificate confirmed. Tested on a computer against a twin of the node; it has not run on a board.

## The panel asks for the password again

This is about the panel's own routes, not about the routes of the programs. A change of `protect_output`, `protect_latch`, `temp_sensor`, `temp_rom`, `temp_critical_c`, `temp_stale_ms`, `ntc_*`, `rpm_enabled`, `rpm_max`, `rpm_pulses_per_rev`, `rpm_stale_ms`, `rpm_input`, `rpm_edge`, `rpm_auto_threshold`, `rpm_threshold_*`, `rpm_require_pulses`, `rpm_start_ms`, `spindle_run_*`, `stream_brake_*`, changing `server_update_key`, or switching on `stream_allow_plain`, `laser_calibration_enabled`, `allow_unsigned_upload`, `server_update_enabled` or `aux_token_in_query`, sent to `PUT /api/v1/head` or `PUT /api/v1/config`, also needs the member `password_again` with the password of the person signed in; the node checks it (`core/password_again.hpp`). Without it the answer is `403 password_again`, with a wrong one `403 wrong_password`, and under the limit of the sign-in `429 too_many_attempts` with `wait_s`. Nothing of the request is saved in those three cases. The settings sent over the USB console are not affected. The same member is needed by `POST /api/v1/users`, by `PUT /api/v1/users/{name}` with a new `password` or `role` `admin`, and by `POST /api/v1/factory-reset`; `PUT /api/v1/account` takes the current password in `current`, with the same limit. The member is also needed to change a network setting (`uplink`, `ip.*`, `ap.*`, `sta.*`, `node.id`, `node.hostname`, `web.*`, `address`, `port`, `rtsp_port`, `rtsp_enabled`, `onvif_enabled`) or the access data (`token`, `stream_user`, `stream_password`), by `POST /api/v1/config/export` (the export holds the secrets; it replaces the former `GET`) and by `DELETE /api/v1/users/{name}`.
