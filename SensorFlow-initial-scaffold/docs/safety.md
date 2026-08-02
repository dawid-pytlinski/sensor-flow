# Safety requirements

SensorFlow may eventually generate operating-system input. That makes safety a
first-class subsystem rather than a later feature.

## Baseline rules

- No action is executed from gaze alone.
- Loss of tracking invalidates the current target.
- Stale samples are rejected.
- An emergency stop must not depend on the Python process.
- Restarting a crashed component must not resume actions automatically.
- Action execution is disabled by default after startup.
- Real gaze recording is disabled by default.
- Diagnostic and action-capable modes must be visibly distinguishable.

## Current milestone

M0 and M1 are observation-only. They may read or simulate gaze coordinates, but
must not move the cursor or invoke keyboard/mouse input APIs.
