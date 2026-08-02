# SensorFlow

SensorFlow is a C++ and Python accessibility system for Windows, combining eye
tracking, voice control, and sensor input for safe, adaptive computer interaction.

## Current milestone

**M0 — Architecture smoke test**

The repository currently contains:

- a C++ gaze-source abstraction,
- a deterministic mock eye tracker,
- a C++ diagnostic executable producing JSON Lines,
- a dependency-free Python stream viewer,
- a basic C++ test,
- safety and architecture documentation.

The mock source lets us validate the C++ → Python data path before integrating
the Tobii Eye Tracker 4C.

## Requirements

- Windows 10 or 11
- CMake 3.24 or newer
- A C++20 compiler, preferably Visual Studio 2022
- Python 3.11 or newer

## Build the C++ components

Open PowerShell in the repository root:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Run the C++ diagnostic directly:

```powershell
.\build\bin\sensorflow_gaze_diagnostic.exe --samples 120 --rate 60
```

Each line is one JSON object:

```json
{"type":"gaze_point","sequence":1,"timestamp_us":123456,"x":960.0,"y":540.0,"valid":true}
```

## Test the C++ → Python stream

From the repository root:

```powershell
$env:PYTHONPATH = "$PWD\python"
.\build\bin\sensorflow_gaze_diagnostic.exe --samples 300 --rate 60 |
    python -m sensorflow_diagnostics.stream_viewer
```

The Python process validates the protocol and periodically reports stream
statistics.

## Run tests

```powershell
ctest --test-dir build -C Release --output-on-failure
python -m unittest discover -s tests/python -v
```

## Safety boundary

The current milestone **does not move the Windows cursor, click, type, or retain
real gaze data**. System input will be introduced only after the gaze stream,
emergency stop, watchdog, and explicit activation model are tested.

## Next milestone

**M1 — Tobii 4C diagnostic adapter**

1. Confirm the installed Tobii runtime and available SDK/API.
2. Implement `TobiiGazeSource` behind the existing `IGazeSource` interface.
3. Report connection and tracking loss without controlling the cursor.
4. Preserve the mock source for development and automated tests.
