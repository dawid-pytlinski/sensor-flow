# SensorFlow agent instructions

## Project objective

Build a safe Windows accessibility system combining gaze, voice, and auxiliary
sensor input. C++ owns hardware/system integration and safety-critical execution.
Python owns diagnostics, voice processing, intent interpretation, and experiments.

## Engineering rules

1. Keep hardware adapters behind small interfaces.
2. Preserve a mock implementation for every hardware-dependent component.
3. Do not add cursor movement, clicking, keyboard injection, or privileged actions
   before an explicit safety milestone permits them.
4. Every action-capable component must support immediate cancellation and fail closed.
5. Avoid retaining raw gaze data by default.
6. Prefer standard-library solutions in the bootstrap phase.
7. Keep C++ code compatible with C++20 and Python code compatible with Python 3.11+.
8. Add or update tests with every behavioral change.
9. Explain architectural trade-offs before introducing a major dependency.
10. Use focused conventional commits, for example:
    `feat(gaze): add mock gaze source`.

## Current scope

The current scope is only the diagnostic data path:

`IGazeSource -> gaze_diagnostic -> JSON Lines -> Python stream viewer`

Do not implement actual Windows input control in this milestone.
