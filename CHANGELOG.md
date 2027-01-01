# Changelog

All notable changes to this project are documented here.

## [Unreleased]

## [0.2.1] - Settable head pins, spindle run input and safer panel and video (not tried on a board)

**Head:** its pins are settings of the node, and the node can be told that the spindle is ordered to turn.

**Safety:** the latch of the protect output survives a restart, and restarts and updates from the panel look at the spindle first.

**Network, video and security:** the rescue access point opens and closes as it should, the video address is right on Wi-Fi and routes with a token do not answer over plain HTTP in https mode.

This version was not tried on a board or a sensor.

### Added

- **The node can be told that the spindle is ordered to turn (not built or tried on a board):** a new run input (`spindle_run_gpio`, not wired from the factory, `spindle_run_active_low`) lets the self-check raise `AUX-R03` on a stalled spindle, and with `rpm_require_pulses` (off from the factory) the protect output opens (`no_pulses`) when no pulse has come `rpm_start_ms` after the order; it stays open until the order is removed. Restarts also wait while the spindle is ordered. Take the signal before the protect contact.

### Changed

- **The pins of the head are settings of the node (tested on a computer, not on a board):** speed sensor, protect output, ring of LEDs, laser I2C, DS18B20 and NTC pins are set on the Head page of the panel (`rpm_gpio`, `rpm_analog_gpio`, `protect_gpio`, `light_gpio`, `i2c_sda_gpio`, `i2c_scl_gpio`, `onewire_gpio`, `ntc_gpio`; -1: not wired), checked against the pins of the board and kept in flash; a change needs a restart. The menuconfig values are only what a node starts with while nothing is stored. A node that goes from an image you built with your own pins to an image built without them before it has started once with this version must be given the pins again.
- The workflows use the current releases of the checkout, Python setup, artifact upload, artifact download and build attestation actions, the same ones other repositories of the suite use, so that no step runs on the retired Node 20 runtime.

### Fixed

- The README files and the example no longer say that `port` is the port of the web server: it is stored and not applied.
- The example settings file reads with no problem again: its note about `port` is on a line of its own, not after the value.
- **Being reached (tested by reading the sources and on a computer, not on a board):** the rescue access point is now opened after 90 seconds without an address at any moment, not only at the start, and a new image is not confirmed because that access point is up.
- **The rescue access point is closed again (tested by reading the sources and on a computer, not on a board):** it stayed open until a restart after a short cut of the network. It is now closed once the node has had its address back for 60 seconds with nobody on the access point (10 minutes with somebody on it), and it is opened again if the network is lost.
- The set-up code is printed on the USB console only: it is no longer written to the log that the panel shows. The first set-up stores the settings before it creates the administrator, and says when they could not be stored.
- Changing `temp_warn_c`, `temp_hysteresis_c` or `rpm_hysteresis` asks for the password again.
- The list of DS18B20 sensors is protected against being read while the wire is searched.
- A laser measure throws away the first reading, which the sensor may have finished before the head was where it is asked (not tried with the sensor).
- ONVIF announces port 80 (the one the node answers on), the version of the firmware and the board of the image.
- With the RTSP stream on, a picture larger than 2040 points a side is refused: the stream cannot carry it.
- Both ways of installing take the same largest image, the size of a slot.
- The limits of the Head page of the panel for the laser, the speed and the temperature are the ones the node accepts.
- The documents: signed releases, what is not encrypted, `address` and `port` (stored, not applied), the web mode and `admin_sources` (API only) and the board checks of the protect output.
- The firmware links again with the laser driver now that the pins of the head are settings.
- **The video address of a node on Wi-Fi:** ONVIF and RTSP told viewers the address of the cable only (0.0.0.0 without it); they now tell the address of the node on its network, or that of its own access point.
- **The heat of the spindle in the panel:** a hot or warm spindle was shown as normal; the panel now reads the words the node sends, and says when there is no temperature reading.
- **Building with the analogue speed sensor:** the sensor code used the settings before declaring them, so an image with that pin set did not build.
- The laser of the head gives whole millimetres: a measure was refused as too noisy as soon as one reading differed, and reported a spread of 0 when the rest were thrown away. A difference of one step is now kept and the spread is never reported finer than the step allows (not tried with the sensor).
- Only the update sent by EH3D-SERVER looked at the spindle before restarting. The restart button, factory reset, slot change, firmware upload and installation from GitHub are now refused (409 `spindle_busy`) while the spindle turns or the protect output is held, and the periodic restart and the guard's restart for memory wait (not tried on a board).
- A protect output or a speed measurement switched on with no pin did nothing and was not said: the self-check now raises `AUX-P03` and `AUX-R04`. The documents say that `AUX-R03` (stalled) only comes out of the simulator, and that the output opens or closes without the node having seen the spindle turn.
- The latch of the protect output was lost at a restart or a loss of power, so the output allowed the spindle again with nobody acknowledging it. The reason is now kept in the flash. A temperature sensor that has not given its first reading (5 s) no longer latches the output at every start (not tried on a board).
- A video player that disappeared without saying goodbye kept one of the three places (and the UDP port of the picture) until the node restarted. The connection is now probed, a send it does not take ends it, a player by UDP that says nothing for one and a half times the announced 60 s is closed, the picture of the camera is given back before it is sent, and a paused session is no longer closed after 20 s (not tried on a board).
- **In the `https` web mode no route that asks for a token or a key answers over plain HTTP** (tested by reading the sources, not built or run on a board): the two routes of the EH3D-SERVER update no longer answer there, so the node has to be registered in the server with the scheme `https`; if the HTTPS server cannot start, port 80 serves only the panel; ONVIF now gives `https://` addresses. A program that speaks HTTP alone, EH3D-SERVER reading the head among them, needs the mode `both`.

## [0.2.0] - Pending changes of the auxiliary node

### Added

- **More tests of the update sent by EH3D-SERVER (on a computer, not on a board):** a signed image that names no board is refused; a flash that cannot be opened or written leaves nothing to boot; after a connection cut at the start, after the signature or at the last byte, the next request installs; and which routes plain HTTP still serves in HTTPS-only mode.

### Changed

- **Pictures of the README:** the pages of the panel taken again; the screenshot scripts start again and ask the browser for English.
- **The node takes the chip layer of the shared firmware (builds for the same two ESP32-S3 boards; not tried on a board):** `core/board.hpp` names the chip and its pin table, and the shared sources (network, entropy, the panel's shared routes, the guard, the board mark, the settings) are again the same files as in EH3D-COMMON.
- **In HTTPS-only mode, plain HTTP serves exactly the two routes of the server update:** the test was a prefix of the address, which also let through other addresses that began the same way. The rule is now in `core/server_update.hpp`, where it is tested.

### Fixed

- **Old sentences of the documentation:** the README said the firmware had not been built and no release had been published (eight languages); the security policy and the project manifest said the sensor drivers were not written.

## [0.1.9] - Images without a board mark are refused

### Added

- **The node accepts a firmware update sent by EH3D-SERVER (off from the factory; tested on a computer, not on a board):** protocol `eh3d-node-update/1`, `GET /api/v1/server-update` and `POST /api/v1/server-update/image`. New settings `server_update_enabled` and `server_update_key` (write-only, 64 hex characters), in the eight languages; switching it on or changing the key asks for the password again. A request is let in only with a proof made with the key and a single-use nonce, before a byte of flash is touched; wrong proofs are braked like wrong passwords; it is refused while the spindle turns, while the protect output is held or while another image is being written. The image must carry the signature of the releases, be for this board, be of the version announced and be newer: the bench setting never applies. In HTTPS mode the two routes also answer on plain HTTP while the setting is on.

### Security

- **CHANGE OF BEHAVIOUR: the node refuses a firmware image that names no board (`wrong_firmware`; tested on a computer, not on a board):** `kRequireMark` is on. **The images already published (up to 0.1.8) carry no mark and are refused** (upload, GitHub, EH3D-SERVER and the start of the other slot); they can only be put back by cable (`-complete.bin`, see the wiring and flashing guide). `main/node_guard.cpp` now keeps the mark in the image by itself (`start()` reads it through a volatile pointer, so the linker cannot drop it) and refuses to compile when the mark and the board of the build differ.
- **CHANGE OF BEHAVIOUR: the access token in the address (`?token=`) is no longer read unless the new setting `aux_token_in_query` is on (off from the factory):** programs send `Authorization: Bearer`, as the programs of the suite already do. A player or a script of your own that used `?token=` needs the header, or the setting.

### Changed

- **One word for one thing in the translations:** Spanish says "archivo" (it said "fichero" in places); Japanese says "スピンドル" for the spindle and "機械" for the machine; Chinese says "机器" for the machine. The term the suite already used most was taken; no native speaker reviewed it.
- **The workflows are checked by zizmor, as advice:** `.github/workflows/zizmor.yml` calls the shared reusable workflow, pinned by its full commit; only a finding of high severity fails the run, and everything from low severity up is listed in the summary of the run.
- **A clone of a sibling repository is tried again, three times, when the network fails:** the step of the workflow that clones the sibling repositories waits a few seconds and tries again before it fails, so that a runner that is slow to reach GitHub does not turn the run red.

### Fixed

- **The image carries the mark of its board:** the linker left out the constant that held it, so an image made for another board of this node was accepted. The node now writes the mark in its log at start, which keeps the text in the image, and the firmware build fails when the image does not name its own board alone (checked in the build; not tried on a board).
- **The documentation matches the code:** the list of what is missing no longer says that an older uploaded version is accepted: the firmware refuses it.

## [0.1.8] - The password is asked again to export, change the token or the network and delete a user (not tried on a board)

### Added

- **A contract test between EH3D-SERVER and the node of the drill head runs in the CI:** every route the server asks the node for, the words of its queries and the fields it reads of the answer have to be in the firmware (`suite_contract.py --only nodes` of EH3D-DOCS; it reads both sources, nothing is run against a board).

### Security

- **CHANGE OF BEHAVIOUR: the panel asks the password again to export the settings, change the access token, delete a user and change the network settings (written and tested on a computer; the firmware of this change is not tried on a board):** the node checks it itself, with the same limit on wrong passwords as the sign-in. The export holds the secrets and is now `POST /api/v1/config/export` with `password_again` in the body (the `GET` is gone); `DELETE /api/v1/users/{name}` needs `password_again` too. Network settings: `uplink`, `ip.*`, `ap.*`, `sta.*`, `node.id`, `node.hostname`, `web.*`, `address`, `port`, `rtsp_port`, `rtsp_enabled`, `onvif_enabled`; access token: `token`, `stream_user`, `stream_password`. The name of the node, the language and the clock are saved as before. The self-test tool sends the password to read the export.

## [0.1.7] - The panel asks the password again for protection and user changes (not tried on a board)

### Security

- **CHANGE OF BEHAVIOUR: the ways around the question for the password are closed (written and tested on a computer; nothing was seen on a board):** creating a user, setting any password, making somebody an administrator and resetting the node to factory settings now ask for the current password of the person signed in. So do everything the protect output reads of the temperature and the speed of the spindle (critical temperature, maximum speed, sensors), and what keeps strangers from the camera and token routes. Same limit on wrong passwords as the sign-in. A program that uses these routes must send `password_again`.

- **CHANGE OF BEHAVIOUR: some settings of the panel ask for the password again (written and tested on a computer; nothing was seen on a board):** changing the protect output (`protect_output`, `protect_latch`) or the temperature sensor (`temp_sensor`), or switching on unsigned uploads (`allow_unsigned_upload`) is no longer saved on an open session alone. The node asks for the password of the person signed in and checks it itself, with the same limit on wrong passwords as the sign-in; the password is never stored or logged. A program that sends these changes to the panel's routes must add `password_again` to the body. Every other setting is saved as before.

## [0.1.6] - A rejected image cannot boot and slow requests are cut (not tried on a board)

### Security

- **A refused firmware image can no longer be started (written and tested on a computer; the firmware of this change is NOT compiled and nothing was seen on a module):** an image refused for its signature stayed in the other slot and the change of slot booted it. The first bytes of a received image are now written only after it is accepted (upload and update from GitHub), an image refused after that is erased, and the change of slot waits for a write to end and checks the board of the image.

- **A slow request body no longer keeps the panel (written and tested on a computer; the firmware of this change is NOT compiled and nothing was seen on a module):** a client that sent a byte now and then, without signing in, held the only task of the server, so the panel did not answer. A body (JSON, a signature, and what a refused request leaves unread) now has 10 seconds in all, and the wait for the signature of an upload has a limit.

- **The bench switch that accepts unsigned images is said by the self-check (`AUX-U01`, warn) (written and tested on a computer; the firmware of this change is NOT compiled and nothing was seen on a module).**

### Added

- A wiring and flashing guide in eight languages (`docs/WIRING_AND_FLASHING.md` and its translations): board, pins, power, inputs and outputs, the physical stop, how to flash the published files and how to check the result; what is not known is said so. Linked from the user manual.
- A user manual in eight languages (`docs/USER_MANUAL.md` and its translations), written from the code: wiring as the code defines it, first setup, interfaces, settings, safety, errors, limits and what was never tried on real boards.

## [0.1.5] - Stricter camera logins and newer firmware only

### Security

- **A firmware image from the panel, or the other slot, must be newer than the one that runs (written and tested on a computer; the firmware of this change is NOT compiled and nothing was seen on a module):** the upload of an image and the change of boot slot only checked the project name and the board, so a session of the panel could bring back an older version whose faults are fixed (the installation from GitHub already refused it). Both now answer `not_newer` (409) when the image is the same or older, unless the bench setting that lets an unsigned image in is on (off by default); the signature of an upload was already required. `upload_sig::judge_version`, tested. Going back to the previous version from the panel now needs that bench setting.
- **A brake on wrong camera logins:** the RTSP, ONVIF and snapshot routes count wrong passwords for each source; after `stream_brake_tries` (5) in a row the source is refused for `stream_brake_first_wait_s` (2 s), doubling up to `stream_brake_max_wait_s` (300 s). Tests cover the doubling, the right login putting the count back and the wrap of the clock.
- **No password in the clear by default:** RTSP and the snapshot ask for Digest only, and ONVIF takes only the digest of the user token (fresh within five minutes, a nonce is taken once). The setting `stream_allow_plain` (off) allows Basic and the plain ONVIF password again for clients that need them.
- **The ONVIF and snapshot routes follow the allowed networks (`admin_sources`):** a source outside the filter gets `403` and a refused one `429`; the RTSP port refuses such a connection before reading it.
- **The filter of the allowed networks no longer lets IPv6 through:** only the IPv4-mapped form of an IPv6 address is taken as an IPv4 source; any other address or family is refused.
- **Wi-Fi over the USB setup protocol (Improv) needs a node with no user:** once a user exists the node answers "authorization required" and changes nothing.
- **The routes of the programs (`/api/*`, `/stream`) follow the allowed networks and brake wrong tokens:** a source outside `admin_sources` gets `403`, a source with `stream_brake_tries` wrong access tokens in a row gets `429` while it waits (same settings as the camera's brake), a right token puts the count back and a request with no token counts as nothing. The decision is in `core/api_gate.hpp` and a host test covers the filter, the doubling wait, the query token, the status route and the signed-in panel.

### Changed

- **Portuguese of Portugal in the panel:** the panel no longer addresses the person as "você" (the word is now "tu", and the note about the copy of the settings says "o utilizador"), and the sentence about loading a `.bin` file no longer uses Brazilian gerunds.

- **The switch `stream_allow_plain` is in the panel:** the stream card has a checkbox (off by default, with a warning text in the eight languages) for the Basic login and the plain ONVIF password, and a check of the panel texts keeps it painted, translated and off by default.
- The README and its seven translations said that the camera takes "Digest or Basic": they now say Digest by default, Basic and ONVIF in the clear only with `stream_allow_plain`.
- The README now starts with the name and e-mail of the author.

## [0.1.4] - Signed firmware only

- **No workflow runs on a timer any more:** the scheduled triggers (and the notice sent to the central dashboard, where there was one) are removed, so GitHub Actions only works on the software of this repository when it changes or when a person starts it.

- **The pulse ring builds with MSVC (host tests):** `core/pulse_ring.hpp` named the GCC attribute `always_inline` directly, which MSVC rejects (C2059), so `tests/test_rpm` could not be built on a PC. A macro now picks `__forceinline` for MSVC and keeps the same attribute for the firmware compilers; the board code is unchanged. Two narrowing conversions in `core/head_sim.hpp` (the clock of the simulation, 64 bits, into the 32-bit clock of the temperature state) are now explicit casts, because MSVC treats them as errors in the host tests; the result is the same as before.
- **The host tests that read repository files find them from any build folder:** `tests/CMakeLists.txt` runs every C++ test with the root of the repository as working directory; before, `head_settings`, `head_roundtrip` and `head_sim` failed (files such as `core/node_settings.hpp` not found) when the build folder was far from the sources. Tests only.

- **Every code file carries the header of authorship with the mail of the author:** the name of the repository and the path of the file, the author with his mail and the licence; `tools/headers.py` writes it (`--write`) and `tools/ci_validate.py` fails on a code file without it.
- **The validation of the repository refuses the address of a real machine of the workshop:** `tools/ci_validate.py` (the shared copy) fails when a tracked file holds it and asks for an address of the documentation range (192.0.2.0/24).
- **An uploaded firmware needs the signature of the releases too (security):** the update page of the panel asks for the `.sig` of the release with the `.bin`; the node keeps it a few minutes, hashes the image while it is written and sets it to boot only when the signature of the key of the EH3D releases covers it. Without a signature the upload is refused before the slot is written; a bench setting, `allow_unsigned_upload` (off by default, with a red warning), lets an image without one in, and a signature that is sent is always checked. Texts in the eight languages; seen on a computer and with the panel mock, not on a board.
- **The update from GitHub checks the signature of the releases (security):** besides the SHA-256, the image must carry its `<image>.sig`, an OpenSSH signature by the key of the EH3D releases, which the node checks while nothing is set to boot yet; a release without it, or signed by another key or over other bytes, is refused with a message in the panel. The upload of a file in the panel is not checked against it. Tested on a computer against a signature made by `ssh-keygen`; not tried on a board.
- **The launchers wait before they close without python:** `build.bat` and `test.bat` pause at the end when the pretty runner cannot start, and `build.sh` and `test.sh` wait for Enter in a terminal; `NOPAUSE=1` skips the wait. A `.gitattributes` keeps the line ends and Dependabot keeps the pinned actions up to date.

## [0.1.3] - Third-party notices - firmware not tested on hardware

- **Third-party notices:** `docs/THIRD_PARTY_NOTICES` holds the licences and copyright notices of ESP-IDF, of the third-party code inside it and of the components the firmware is built with, made by `tools/third_party_notices.py` from the build of every board. The CI fails when a declared dependency is not listed.

## [0.1.2] - Clearing the latched protection needs the token - firmware not tested on hardware

- **A panel session alone no longer releases a held protect output (security):** `POST /api/protect/ack`, the route of the programs, accepted any signed-in person, a viewer too. It now takes the access token of the head; an administrator acknowledges from the panel as before. Built in CI, not tried on a board.
- **The shared lessons check reads only what is part of the repository:** what git ignores, and folders such as `managed_components` that a firmware build downloads, are no longer analysed, so the local validation no longer fails over downloaded code.
- **The test counts of the eight README files are the ones the host tests print today**.
- The shared checks (`tools/ci_validate.py` version 6, `tools/status_lights.py`, `tools/lessons_lint.py`) are the current ones of the documentation hub: the validation now also runs the workflow checker and the lessons of past CI failures against their baselines, and a README that states another maturity than the manifest fails.
- **More tests of the ONVIF side:** requests cut at any place, tokens with a part changed or missing, the plain text password and a node name with XML characters (`tests/test_stream.cpp`).

## [0.1.1] - Protect latch and new failure checks - firmware not tested on hardware

- **The web panel has the eight languages of the project, no more:** English, Spanish, Italian, German, French, Portuguese (of Portugal), Chinese and Japanese. The folder `panel/locales` (the words of 29 more languages), the file `/langs.js` and the code that asked for it are gone, so the firmware no longer embeds them; a browser or a stored choice of `pt-br` or `fr-ca` is read as Portuguese or French, and any other language shows English. `tests/check_panel_text.py` fails if the languages come back, and the README in the eight languages, the architecture and the structure of the repository say eight instead of 37.
- **The shared firmware base is taken again:** `core/node_settings.hpp` is the copy of the base of EH3D-COMMON, which now knows the eight languages of the project only.

- **Contract tests against the server, run without the board:** `tools/test_server_contract.py` reads the sources of EH3D-SERVER when it sits next to this repository and fails when the server asks the node for a route or a verb the node does not have, when a word of the ring of light that the server lets through (or documents: tones, sectors, cues) is not one the node reads, when the range of the readings of a measure (1 to 31) differs, or when an address without a port would not reach the port of the node; it also checks that the firmware registers exactly the routes of `core/protocol.hpp` and that the contract page names every route. Nothing was tried on a head on a machine.
- **The contract page names the other requests and no longer says the server refuses a status:** `docs/CONTRACT.md` now describes `GET /stream`, `GET /api/snapshot`, `GET` and `POST /api/light` and `POST /api/laser/calibrate` (their words, their refusals and that they need the token), and says that the server hands the status on as it is and reads none of its keys. The sentence it replaces claimed a refusal that the server never makes.
- **Requirements with identifiers and tests that name them:** `docs/REQUIREMENTS.md` is the register of what the program must do, one row for each capability with an identifier (`NBAX-001` on), its state (planned, prototype, implemented or validated), how far it is (done, partial, pending or blocked), its evidence and the test that shows it; a capability that is not written names the test that will show it. `tools/test_requirements.py` reads the table and fails when a test does not exist, when a state does not agree with the progress or the evidence, when `docs/STATUS.md` does not say the same numbers, when a README does not link the documents or when a document holds a date or a private reference. The five documents of the family (`docs/SCOPE.md`, `docs/REQUIREMENTS.md`, `docs/STATUS.md`, `docs/NOT_YET.md` and `AGENTS.md`) are in the repository and are linked from the eight READMEs.
- The shared workflow checker (`tools/workflow_hygiene.py`) is the current one of the documentation hub: the filters under a trigger (branches, paths, types) are no longer read as events.

## [0.1.0] - Newest improvements of the auxiliary node of the drill

- **The protect output can be held open until a person acknowledges it:** the new setting `protect_latch` (off by default, so nothing changes until it is switched on) keeps the output open after the cause of an opening has gone, until the opening is acknowledged with `POST /api/protect/ack` (the token, or the administrator's button on the status page, in the 37 languages). The acknowledgement is refused with `409` while a cause is still present. The status tells it with `protect_latched`. The new setting `rpm_hysteresis` (0 by default) keeps the output open after an overspeed until the speed is that many rpm below `rpm_max`, so a speed that hovers around the limit does not make the output chatter. The simulated head plays both and the tests cover the latch, the refused and the accepted acknowledgement, the hysteresis and the ranges. Not built or run on a board.

- **A temperature task that hangs no longer leaves the last good reading in charge:** the state of the temperature now goes with the time of its last reading, and one older than `temp_stale_ms` (2000 ms by default, 0 = never too old) counts as unknown, so the protect output opens with the code `AUX-T01` as it does for a silent sensor. A task that cannot be created is logged and leaves the state unknown. The head simulator has a `temp_task_stuck` fault and tests cover the stale reading, its recovery and the limit turned off.

- **A stalled spindle is a failure of its own, `AUX-R03`:** the self-check raises `AUX-R03` (severity fail, setting to look at `rpm_input`) when the spindle is ordered to turn and the speed sensor reads 0 rpm after the start-up grace; a spindle that is not ordered to turn and reads 0 is not a fault. The simulated head has the fault (`spindle_stalled`: the order is given and the spindle does not turn) and the test follows it through the failure, the spindle freed, and the order withdrawn. The page `docs/CONTRACT.md` lists the code and the README files in the eight languages name it. The order is not in the answer of the status and the firmware has no source for it yet, so on a real head the code is not raised until that is wired.

- **A laser that glitches in the simulated head:** the fault `laser_spikes` of `core/head_sim.hpp` (also `fault laser_spikes on` in `head_sim_cli`) makes every third reading of a measure 3 mm too far; `tests/test_head_sim.cpp` checks that the three odd readings are thrown away, that the measure stays within 0.05 mm of the true distance, that the same seed gives the same measure and that the sensor is judged fine again when the fault is off. Not run on a board.
- **The CI validation checks the workflows and the lessons of past CI failures against a baseline:** `tools/workflow_hygiene.py` and `tools/lessons_lint.py` (copies of the shared tools) run in the validation, and only findings that are not in `tools/workflow_hygiene_baseline.json` and `tools/lessons_lint_baseline.json` fail it, so what exists today stays as it is and a new one is caught. `python tools/workflow_hygiene.py --root . --detail` and `python tools/lessons_lint.py --repo .` list the findings.
- **The validation of the CI is the reusable one of the documentation hub:** the job `validate` calls `validate.yml` of EH3D-DOCS (pinned by commit) and what the repository checks besides it is in jobs of their own, with the check of the CHANGELOG.

## [0.0.9] - Why the protect output opened, stuck-task guard, board mark and core dump

- **The status page tells why the protect output is open now:** next to the number of times it has opened and the last cause, the page shows the reason that holds it open at this moment (speed over the limit, spindle too hot, temperature sensor not answering), in the 37 languages. `tests/check_panel_text.py` reads the reasons from `core/spindle.hpp` and fails if one has no text in the panel.

- **The ONVIF discovery task has a bigger stack:** the build's stack report showed its main function using 2480 bytes of the 4096 it had; it now has 6144.

- **The panel tells why the protect output opened:** under the protection card the status page says how many times it has opened since the start and the last cause (speed over the limit, spindle too hot, temperature sensor not answering), in the 37 languages of the panel.

- **The build in GitHub Actions lists the biggest stack frames:** with `EH3D_STACK_REPORT=1` (set only by that build) the compiler writes the stack use of every function and the build prints the twenty biggest of `main/` and `core/` in its summary, with a warning on any above 2048 bytes; the image does not change.

- **The settings header no longer carries the name of a machine:** `core/bungard_config.hpp` is now `core/node_config.hpp`, the header the shared firmware base includes, and the base and the copies in the nodes are kept equal by `tools/sync_firmware_base.py`.

- **The host tests also run under AddressSanitizer and UBSan in the CI:** the same programs are built with `-fsanitize=address,undefined` and run (an undefined behaviour stops the test), and `test.sh` / `test.bat` run the same steps as the CI (the repository checks, the tests of the tools, the pictures and the languages, and the host tests).

- **A task that is there but stuck is told:** the tasks that must keep moving call `nodeguard::beat(name)` each time round their loop, and the guard (`find_stalled` in `core/node_guard.hpp`) treats a task whose count has not changed for 30 seconds like a missing one: it is told in the log (`guard: task X stalled`) and, after a minute, the node restarts once, cleanly, under the same limit of three an hour.
- **A new image is confirmed only when what drives the machine has started:** the subsystems each node needs (`kSub*` bits in `core/node_guard.hpp`) report themselves up when they start, and the confirmation task goes back to the previous image, naming what is missing, when one of them did not start.
- **An image made for the other board is refused:** every image carries `EH3D-BOARD-MARK:<board>`; after `esp_ota_end` the node reads the written image back (`image_board_ok`, `core/board_mark.hpp`) and refuses one that names another board, from the upload and from GitHub, with the answer `wrong_firmware`. An image made before the mark existed is still accepted.
- **A crash leaves a core dump:** `sdkconfig.defaults` turns on the core dump to the existing partition and the log says at the next start that one is there.

- **Why the protect output is open:** the status says `protect_reason` (`too_fast`, `hot`, `sensor_silent` or `none`), `protect_trips` (how many times it has opened since the start), `protect_last` and `protect_last_s` (why and when it opened last); the rules are in `core/spindle.hpp` and tested on a computer, and the simulated head tells the same.

## [0.0.8] - Self-check of the head, simulated drill head with a tested contract and every setting written to flash

- **Settings that were forgotten at the next start:** the `head` section that is written to flash, shown to the panel and compared to decide whether a restart is needed left out the picture of the camera (mirror, flip, brightness, contrast, saturation, exposure, white balance), the input, edge and thresholds of the speed sensor, and the resolution and the address of the DS18B20. A change to any of them was applied to the running node, lost at the next start, and never asked for a restart. All of them are written now. A host test (`tests/test_head_roundtrip.cpp`) reads every key the settings parser accepts and fails when one is missing from the written document, and takes a document with every key changed through flash and back.
- **`head.cfg.example` lists every key, and is the defaults:** the laser (distance mode, timing budget, receiving area, outliers, calibration) and the ring of LEDs were missing; the host test fails for a key the parser knows and the example does not, for a key twice or unknown, and when the example read as settings is not the defaults.
- **The node judges itself:** `core/self_check.hpp` turns the status the node already builds and its settings into a verdict (`selfcheck`: `ok`, `warn`, `fail` or `off`) and the stable codes behind it (`selfcheck_codes`, `AUX-C01` to `AUX-S03`: the camera that did not start, a laser fault or an old or weak reading, noisy speed pulses or a speed above `rpm_max`, a temperature sensor that is silent or a spindle that is warm or hot, the protect output off or open, a ring of LEDs that was not found, no token, no stream password). Both keys are in `/api/status`. The limits are settings in `head.cfg` (`selfcheck_enabled`, `selfcheck_laser_age_max_s`, `selfcheck_grace_s`), the verdict never touches the hardware, and a reading that has not arrived yet in the first seconds after the start is not a fault. Tested on a computer; not run on a board.
- **A head that is not there:** `core/head_sim.hpp` is a simulated drill head (a table that is not flat under a laser, a spindle that speeds up and heats, the ring of LEDs, the camera) that builds the status and the answer to a measure through the same code as the firmware, with faults that can be switched on (camera down, laser fault or weak signal, noisy pulses, missing temperature reading, ring not found). `tests/head_sim_cli.cpp` answers request lines on the standard input for a program that wants to read a head that is not there. The numbers of the table, the noise and the heating are made up; nothing here is a measurement of a machine.
- **The contract with the programs is written down and tested:** `docs/CONTRACT.md` lists every key of `/api/status` and of the answer to a measure, which ones the server cannot do without, and every self-check code with its severity; `tests/test_head_sim.cpp` reads that page and fails when a key or a code is on one side and not on the other.
- **The self-test reads the verdict:** `tools/selftest.py` has a step that shows the node's own check and fails it when the node says `fail`.

## [0.0.7] - Shared firmware base and checks brought up to date

- **Brand:** Add the application icon and the logos of the program.
- **Shared checks updated:** the validator also compares the badge and the Version row of the README with the manifest, fails when one of its checks cannot run, and the CHANGELOG step of the workflow reads the base branch from the environment.
- **A watchdog for the manual build:** `.github/workflows/build-watchdog.yml` looks every hour for a build that stays queued or running longer than the limit in `.github/build-watchdog.json` and opens (or updates) an issue `build-stuck`, which it closes when no build is stuck.
- **Firmware builds in GitHub Actions:** `.github/workflows/firmware-build.yml` (manual, owner only) builds the images in the pinned ESP-IDF container, writes `SHA256SUMS`, a build manifest and a provenance attestation, checks the version inside every image, opens an issue `build-failed` when it fails and prepares an unsigned draft release only after the owner approves it; the signature stays on the maintainer's computer. See `docs/BUILD.md`.

- **A self-test for the day the head meets the hardware:** `tools/selftest.py` reads the node (version, state, temperature, rpm, light state, a camera picture, the stream, the RTSP answer, one laser reading, the settings export compared with itself and never applied, backup networks, OTA state) and writes `selftest_aux_<time>.txt` with one line per step. With `--active` and a typed confirmation (or `--yes`) it switches the light ring on for two seconds and puts it back, checking the result even when a step fails. It never runs the laser calibration; nothing is written without `--active`; the tokens and the password are never printed. Its tests run against a toy node in the CI.
- **`docs/HARDWARE_CHECKLIST.md`:** the steps to do by hand on the bench, with what must happen and where to write the result.
- **Issue forms and a pull-request template:** the repository now has the bug report (it asks for the versions that `eh3d-updater --cli status --offline` lists), documentation, improvement and hardware validation forms (with the machine used) and the pull-request template of the suite.

- **Three checks that nothing ran are removed from `tools/`:** `_doc_policy.py`, `_readme_parity.py` and `_tracked_names.py` were copies of the checks of another family that no workflow, script or document named, and their header said another family kept them in step. The checks that run are in `tools/ci_validate.py`.
- **The workflows are hardened:** every action is pinned by its commit with its version in a comment, and the checkouts keep no credentials.
- **More host tests:** the settings, the thermistor and its limits, the laser, the speed of the spindle, the light and the words of the panel, at their edges.

## [0.0.6] - A save bar that is always there, a backup of the settings, a quicker guard of the spindle and a stream that does not block

- **The task that writes the protect output is watched:** it is subscribed to the task watchdog (set to panic in `sdkconfig.defaults`) and registered with the node guard, so a hang restarts the chip, the pin goes back to input and the stop line opens instead of staying open for good. Not built or run on a board.
- **The node no longer announces itself as the node of the machine:** the shared firmware base is now kept in step by the base tool, which put this node's own name in the default network name, in the Improv device information and in the headers; the network name the set-up creates is `EH3D-NODE-BUNGARD-AUX-<tail of the MAC>`. A host test fails if the other node's name comes back in those places.
- **The spindle is watched every 100 ms again:** the temperature has a task of its own (a DS18B20 conversion blocks for up to 750 ms, and the search for a lost sensor longer), so the speed is judged on its own beat and an overspeed opens the protect output without waiting for the thermometer.
- **Pulses of the speed sensor:** the ring is now a tested class (`core/pulse_ring.hpp`) with unsigned indices (the signed one went negative after about twenty-five days of a spindle at 1 kHz and wrote outside the array), holds a second of pulses at 60000 rpm instead of half a second, and the interrupt takes the lock of the ring. The meter is fed and read under a lock, because the status of the panel and the watch of the spindle both ask for the speed.
- **The camera picture does not hold the web server:** `/stream` is handed to a task of its own (at most two viewers; a third is told to wait), so the status, the measures and the panel answer while somebody looks at the camera.
- **RTSP is limited:** at most three sessions at a time, a session that has not started to play within twenty seconds is dropped, and a session whose picture port is already taken ends instead of ignoring it.
- **The status carries the name of the node** (it was always empty), and the laser's `rejected` counts only the odd readings, not again those the sensor refused.
- **A save bar that is always there:** Save and Save and restart show on every page with settings (off, with a note, until something changes) and Restart is always at hand for an administrator; before, the buttons appeared only after a change and the whole bar was hidden otherwise.
- **Backup of the settings from the panel:** the System page exports every setting to a `.json` file (it holds the Wi-Fi passwords and the token) and imports one back into the forms without sending anything, so each page is saved with its own Save; the id, name and host name of the node are never changed by an import.
- **The backup Wi-Fi networks are saved:** `networkBody()` did not carry `sta.backup`, so adding or removing one showed no change and was never sent. The fields the network pages send are now one list (`NETWORK_FIELDS`) and `tests/check_panel_text.py` fails when a page paints a field that is not in it (or the machine body lacks one it paints).
- **More of the node's settings in the panel:** the Network page edits the name of the node, the time server and its use, the time zone and the periodic restart (the firmware already had them).
- **Texts:** thirteen new texts in the 37 languages. Written for the browser and tried only on a computer, not on a board.

## [0.0.5] - Laser, one-wire, speed sensor and camera picture settings

- **The picture of the camera, set from the panel:** `camera_hmirror`, `camera_vflip`, `camera_brightness`, `camera_contrast`, `camera_saturation` (-2 to 2), `camera_auto_exposure` and, by hand, `camera_exposure` (0 to 1200), and `camera_auto_whitebalance`, applied to the sensor when the camera starts (the OV2640 and the OV5640 take all of them; one that the sensor does not have is left alone). Tested on a computer (`tests/test_aux.cpp`); not tried on a camera yet. The focus of the OV5640 is fixed: its automatic focus needs the firmware of the focus motor that the driver does not load.

- **A speed sensor that tells noise from turns (TCRT5000):** `rpm_input` = `digital` (the output DO on an interrupt, the one to use) or `analog` (the output AO read by the ADC at 20 kHz, `AUX_RPM_ANALOG_GPIO`, with a Schmitt trigger: `rpm_threshold_hi_mv` and `rpm_threshold_lo_mv`, or thresholds that follow the signal with `rpm_auto_threshold`), and the edge that is a pulse (`rpm_edge`, falling for a module that goes low in front of a bright mark). The pulses go through a filter in `core/spindle.hpp`: a pulse closer than the fastest the spindle may turn (`rpm_max`, a quarter above) is noise, a spike at less than 0.4 of the usual gap is refused, a gap of twice the usual one is two turns with a missed pulse; the status shows the quality (`good`, `noisy`, `none`), the pulses refused and, on the analogue input, the level and the thresholds. The ring of pulses holds half a second at 1 kHz. Tested on a computer with simulated trains (`tests/test_rpm.cpp`); not tried on a spindle yet.

- **Several DS18B20 on the same wire:** the search of every sensor (`core/onewire.hpp`: the algorithm of the search of one-wire devices, with the checksum of each address and the families DS18B20, DS1822 and DS18S20), the choice of the spindle's sensor by address (`temp_rom` = `auto` or the 16 hex digits; with several sensors and `auto` the first found is read and the status page says it is a guess), the resolution (`temp_resolution`, 9 to 12 bits, written into the sensor) and a wait that follows the resolution (94 ms at 9 bits, 750 ms at 12). The status of the head lists the sensors found (`temp_roms`), the one in use and the resolution; the panel shows them and has the two settings. Tested on a computer with a simulated bus (`tests/test_onewire.cpp`); not tried on a real wire yet.

- **The laser, set to the job:** the VL53L1X distance mode (`laser_distance_mode`, short or long) and timing budget (`laser_timing_budget_ms`), the receiving area (`laser_roi`, `laser_roi_center`), the filter of outliers (`laser_outlier_k`, `laser_outlier_floor_mm`), the state of every reading (valid, weak signal, high spread, out of range, shown in the panel) and the calibration at a known distance (`POST /api/v1/head/laser/calibrate`, kinds `offset`, `xtalk` and `reset`; stored in the settings of the node, administrators only, and only when `laser_calibration_enabled` is on, which it is not by default). The registers are a plain list in `core/laser_hw.hpp`, tested on a computer with a simulated sensor (`tests/test_laser.cpp`). Not tried on a sensor yet.

## [0.0.4] - The panel in 37 languages

- **The panel in 37 languages:** Bulgarian, Croatian, Czech, Danish, Dutch, Estonian, Finnish, Greek, Hungarian, Irish, Latvian, Lithuanian, Maltese, Polish, Romanian, Slovak, Slovenian, Swedish, Norwegian, Icelandic, Ukrainian, Russian, Serbian, Albanian, Catalan, Galician, Basque, Brazilian Portuguese and Canadian French join the first eight. The words of the new ones are in `panel/locales/CODE.tsv` and are packed into one file, `/langs.js`, that the browser asks for only when one of them is chosen (about 250 KB packed; the panel of the first eight languages is as light as before); a text that a language does not have is shown in English, or in Portuguese or French for the two variants. The node accepts the new codes in `ui.language`. `tests/check_panel_text.py` checks the files (known keys, placeholders, all the texts, the size). The translations are the work of the model and wait for a review by native speakers.

## [0.0.3] - A ring of RGB LEDs around the camera, colour signals and one picture on request

- **A ring of LEDs around the camera:** eight RGB LEDs of the WS2812 kind on one wire (`AUX_LIGHT_GPIO` in the menu of the firmware, the RMT peripheral, no new component). The light has a level from 0 to 100 that follows the eye, a ceiling it never goes over, a tone (white for the camera, cool, warm, red, green, blue) or any colour (`color=RRGGBB`), the sectors that are lit (one side gives a raking light), and a timer that turns a forgotten light off. `GET` and `POST /api/light` and the status carry it; the panel has its settings and four buttons to try it.
- **Signals in colour:** `cue=ok` (green), `nok` (red blinking), `busy` (a blue spot that turns), `warn` (amber) and `alarm` (fast red) show for a while on top of the light, so the head says how a check went without anyone looking at a screen.
- **One picture on request:** `GET /api/snapshot` gives the camera as JPEG (with the token of the head), for the programs that check the work.
- **Tests:** `test_light` (231 checks): the settings, the curve of the levels, the ceiling, the sectors, the requests and what is wrong with them, the colours and the signals, the timer and the words of the status.

## [0.0.2] - The web panel and the update from GitHub of the other nodes, on their firmware base

- **The firmware base of EH3D-NODE-BUNGARD and its web panel:** the node no longer reads `head.cfg` from its own partition. It has the settings document in flash, the users and the setup access point, the Wi-Fi with up to three backup networks, the Ethernet of the Waveshare ESP32-S3-ETH or the Wi-Fi of an ESP32-S3-WROOM-1 (the `s3-eth` and `s3-wifi` board profiles), the clock, the guard of the tasks and the memory, Improv Wi-Fi over the USB cable and the rollback of a firmware that does not come up. What is only the head's (the camera, the streams, the laser, the sensors of the spindle, the protect output) is in `main/head.cpp` and in the `head` section of the settings.
- **The panel of the other nodes:** the menu in groups with the language and the sign-out at its foot, a Summary, a Wi-Fi page with the backup networks, a Head page that edits the settings of the camera, the streams, the laser and the spindle (the passwords and the token are write-only), Help, About, users, the log and the system page; the status page shows the camera, the laser, the speed, the temperature and the protect output and takes one measure of the table on request. Eight languages in every text, checked by a test.
- **Update from GitHub and copy of a firmware slot:** the node looks for the newest release of its own repository, takes the image of its board (`eh3d-node-bungard-aux-<version>-<board>-app.bin`), checks the SHA-256 that the release publishes and installs it into the other slot with the rollback of the boot loader; the whole firmware of one slot can be copied over the other in both directions. The releases are not signed.
- **The camera needs a signed-in person or the token:** the picture and the readings are served to a program with the access token of the head and to a person signed in to the panel without it; the status route stays readable by the token only.
- **Tests:** the settings document of the head (read, checked, written with the secrets kept out), the update from GitHub, the clock, what the nodes share on both board profiles, the texts of the panel in eight languages and the stacks of the tasks.

- **The firmware builds:** with ESP-IDF 5.5.5 for the ESP32-S3 (608 KB, 81% of the application partition free), with the camera driver, the VL53L1X component and the W5500 of the board; it has not been flashed or run.

- **Through the server:** the node is reached by EH3D-SERVER too (`/api/v1/machines/:id/head/...`), with the address and the token of the node in the machine's configuration.

- **Two cameras, the OV2640 and the OV5640:** `core/camera.hpp` lists the sizes each sensor can give; the sensor is asked which one it is (the product id), the node starts the camera at the largest size that `camera_width` and `camera_height` allow and that sensor can do, reports `camera_model` on `/api/status`, and the ONVIF encoder options list only what that sensor gives. `camera_model = auto | ov2640 | ov5640` in `head.cfg`; the pins of the camera connector of the Waveshare ESP32-S3-ETH are the defaults of `menuconfig`.
- **The drivers of the sensors:** the VL53L1X laser through the component `grrtzm/vl53l1x_library`, and three ways to read the temperature of the spindle: a DS18B20 on one wire, an NTC thermistor on an analogue input (`ntc_series_ohm`, `ntc_r25_ohm`, `ntc_beta`) and an MLX90614 infrared thermometer on the I2C bus. The checksums and the conversions (`core/thermo.hpp`) are tested on a computer, with the published check values of both CRCs; the drivers have never run on a board.
- **More tests:** 203 checks in the two host programs.

## [0.0.1] - The rules of the node: the settings file, the measure of the laser, the watch of the spindle and the words of the network

- **The settings file:** `head.cfg` holds every tuned value (the network, the camera, the laser, the spindle, the temperature, the protect output); a value out of range or an unknown key is reported and the safe default stays, and limits that make no sense together fall back to the defaults.
- **The measure of the table:** several laser readings become one distance: the odd ones are thrown away (median and median absolute deviation), the range and the offset are applied, and a measure that spreads too much, lies out of the range or has too few readings is refused with the reason.
- **The spindle:** the speed from the pulses of a sensor (any number per turn, zero when the pulses stop), the temperature with a warning, a critical level and a hysteresis, and the protect output that opens when the spindle is too fast or too hot or when a sensor that is on does not answer.
- **The words of the network:** `GET /api/status`, `POST /api/measure` and `GET /stream`, the token in the header or the query compared in constant time, the answers as JSON and the line `Z x y height` that the desktop programs read as a point of the map of the table.
- **The firmware, built but never flashed:** the ESP-IDF project for an ESP32-S3 with a W5500 network chip (the network, the web server, the camera, the pulses of the spindle and the protect output); the drivers of the laser and of the temperature sensors are not written.
- **The video as an IP camera sends it:** RTSP (OPTIONS, DESCRIBE, SETUP, PLAY, PAUSE, GET_PARAMETER, TEARDOWN; JPEG over RTP over UDP or interleaved in the TCP connection; Digest and Basic login) and ONVIF (WS-Discovery, and the SOAP services of profile S: capabilities, services, profiles, video sources and encoders with the sizes the camera can do, the address of the stream and of the snapshot, the user token), with the user and the password of the settings; without a password nothing is served. The firmware that carries them is not built.
- **Host tests:** two programs with 175 checks on the rules above and on the video (the hashes of the logins against their published vectors, the RTSP session, the RTP payload of JPEG and ONVIF).
