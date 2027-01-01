# SensorFlow

SensorFlow is a C++ and Python accessibility system for Windows, combining eye
tracking, voice control, and sensor input for safe, adaptive computer interaction.

## SensorFlow Voice MVP

SensorFlow Voice is a personal dictation workspace designed to support
accessible computer interaction, programming education, academic writing,
and everyday communication.

### Implemented features

- C++20 and Qt6 desktop application.
- Polish and English speech recognition.
- ReSpeaker Lite audio capture on Raspberry Pi.
- NVIDIA GPU-accelerated Whisper large-v3-turbo inference.
- Live transcription and a real audio RMS waveform.
- Word counter, clipboard export, and TXT file export.
- Configurable application launcher.
- User-controlled recording start and stop.

### Architecture

    ReSpeaker Lite
          |
    Raspberry Pi / Python
          |
    PCM framing, Silero VAD and speech segmentation
          |
    SSH TCP forwarding
          |
    Windows GPU ASR + Qt desktop application

The waveform uses actual audio RMS measurements, not a simulated animation.

### Development requirements

- Windows 10/11, x64.
- Visual Studio 2022 with C++ development tools.
- CMake 3.24 or newer.
- Qt6 MSVC x64 development kit.
- Python 3.13 x64.
- OpenSSH client.
- NVIDIA GPU and compatible driver.
- Raspberry Pi with the companion SensorFlow voice runtime.
- ReSpeaker Lite microphone.

The tested development configuration uses an RTX A2000 Laptop GPU with
4 GB VRAM and a Raspberry Pi 4B.

### Build the desktop application

From the SensorFlow-initial-scaffold directory, adjust the Qt path to match
your installed version:

```powershell
$qtRoot = "C:/Qt/6.12.1/msvc2022_64"

cmake -S . -B build-msvc -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="$qtRoot"

cmake --build build-msvc --config Release --target sensorflow_desktop
```

### Prepare the Windows GPU environment

Install Python 3.13 before running:

```powershell
py -3.13 -m venv .venv_pasr_gpu

.\.venv_pasr_gpu\Scripts\python.exe -m pip install -r gpu_asr/requirements-windows-gpu.txt
```

Download the pinned model revision to the default Hugging Face cache:

```powershell
.\.venv_pasr_gpu\Scripts\python.exe -c "from huggingface_hub import snapshot_download; snapshot_download(repo_id='mobiuslabsgmbh/faster-whisper-large-v3-turbo', revision='0a363e9161cbc7ed1431c9597a8ceaf0c4f78fcf')"
```

The dependency list was captured from the tested development environment.
Installation on a second computer has not yet been validated.

### Configure the launcher

```powershell
Copy-Item SensorFlow.config.example.json SensorFlow.local.json
```

Edit SensorFlow.local.json to match:

- Raspberry Pi hostname or IPv4 address.
- SSH username.
- Verified SSH host key alias.
- Remote voice project directory.
- Local Qt binary directory.

Verify the SSH host key against a trusted fingerprint before connecting.

The local configuration is excluded from Git. Passwords must not be stored
in the configuration file.

### Run SensorFlow Voice

```powershell
.\Start-SensorFlow.cmd
```

The launcher starts the GPU ASR service, establishes the SSH connection,
starts the remote voice server, and launches the desktop application.

The Windows and Raspberry Pi services use loopback addresses with SSH
forwarding on TCP ports 8765 and 8766.

This repository requires the compatible companion voice runtime on
Raspberry Pi. It is not yet a standalone Windows installer.

### Privacy and current limitations

- Speech processing takes place on the local devices.
- Personal audio recordings, transcripts, local configuration, model
  weights, virtual environments, and build outputs are not release assets.
- GPU support is currently validated on one NVIDIA development system.
- ReSpeaker USB stability and long-duration dictation require further
  testing.
- Automatic system-wide text insertion and cursor control are not included
  in this MVP.

### Validation status

The desktop workflow, multilingual ASR integration, real speech waveform,
launcher, configuration separation, TXT export, and clipboard export have
been functionally validated on the development system.

This is a development MVP, not yet a generally validated packaged product.

## Gaze subsystem - preserved architecture documentation

### Current milestone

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

### Requirements

- Windows 10 or 11
- CMake 3.24 or newer
- A C++20 compiler, preferably Visual Studio 2022
- Python 3.11 or newer

### Build the C++ components

Open PowerShell in the repository root:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="$qtRoot"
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

### Test the C++ → Python stream

From the repository root:

```powershell
$env:PYTHONPATH = "$PWD\python"
.\build\bin\sensorflow_gaze_diagnostic.exe --samples 300 --rate 60 |
    python -m sensorflow_diagnostics.stream_viewer
```

The Python process validates the protocol and periodically reports stream
statistics.

### Run tests

```powershell
ctest --test-dir build -C Release --output-on-failure
python -m unittest discover -s tests/python -v
```

### Safety boundary

The current milestone **does not move the Windows cursor, click, type, or retain
real gaze data**. System input will be introduced only after the gaze stream,
emergency stop, watchdog, and explicit activation model are tested.

### Next milestone

**M1 — Tobii 4C diagnostic adapter**

1. Confirm the installed Tobii runtime and available SDK/API.
2. Implement `TobiiGazeSource` behind the existing `IGazeSource` interface.
3. Report connection and tracking loss without controlling the cursor.
4. Preserve the mock source for development and automated tests.

### Future milestone (not scheduled)

**M? — ML-based intent fusion (gaze + voice)**

Once the safety-critical substrate (gaze stream, emergency stop, watchdog,
explicit activation) is proven, a machine-learning layer may be introduced to
interpret combined gaze and voice input rather than relying on hand-tuned
heuristics. Candidate approach:

- Model gaze as a temporal sequence of fixations/saccades.
- Fuse it with tokenized voice transcripts using cross-attention (borrowed
  from a separate transformer-from-scratch learning project).
- Target tasks: intent classification (e.g. "reading" vs "intent to select"),
  per-user gaze pattern calibration.

This is explicitly out of scope for M0/M1 and will not affect the current
safety boundary — any ML component sits downstream of, and never replaces,
the deterministic safety layer.