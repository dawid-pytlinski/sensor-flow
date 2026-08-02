# Roadmap

## M0 — Architecture smoke test

- [x] CMake project
- [x] Gaze-source interface
- [x] Mock gaze source
- [x] JSON Lines diagnostic stream
- [x] Python stream validator
- [x] Basic automated tests

## M1 — Tobii 4C diagnostics

- [ ] Confirm runtime, driver, SDK, and licensing constraints
- [ ] Detect tracker connection
- [ ] Read gaze samples
- [ ] Detect invalid/stale tracking
- [ ] Visualize gaze without moving the system cursor

## M2 — Safety core

- [ ] Explicit armed/disarmed state machine
- [ ] Native emergency stop
- [ ] Watchdog and heartbeat
- [ ] Configuration validation
- [ ] Structured event log without raw gaze retention

## M3 — Voice commands

- [ ] Offline speech-recognition prototype
- [ ] Restricted command grammar
- [ ] Confidence thresholds
- [ ] Cancellation command

## M4 — Controlled interaction sandbox

- [ ] Gaze selects only inside a dedicated SensorFlow window
- [ ] Voice confirms actions
- [ ] No global Windows input

## M5 — Windows integration

- [ ] Cursor and click adapter
- [ ] UI Automation adapter
- [ ] Permission and integrity-level handling
- [ ] Application allowlist
