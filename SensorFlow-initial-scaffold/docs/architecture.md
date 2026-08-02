# Architecture

## Initial process boundary

```text
Eye tracker / mock source
          |
          v
SensorFlow Native Core (C++)
  - device adapter
  - timestamps
  - signal validity
  - safety state
          |
          | JSON Lines over stdout during M0
          v
SensorFlow Diagnostics (Python)
  - protocol validation
  - statistics
  - future visualization
```

JSON Lines is temporary but intentional. It provides a transparent protocol that
can be inspected and tested without committing to a production IPC technology.

## Planned modules

```text
cpp/
  core/         Domain types and safety state
  gaze/         Gaze-source interfaces and filters
  adapters/     Tobii and Sensor Y adapters
  windows/      Native Windows integration
  tools/        Diagnostic executables

python/
  diagnostics/  Visualization and stream analysis
  voice/        Speech recognition
  intent/       Command interpretation and multimodal fusion
  profiles/     User-specific configuration
```

## Dependency direction

Hardware and operating-system code may depend on the core domain layer. The core
domain layer must not depend on Tobii, Windows UI, Python, or a specific IPC library.
