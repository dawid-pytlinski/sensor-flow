<p align="center">
  <img src="SensorFlow-initial-scaffold/assets/sensorflow_voice.png"
       width="110"
       alt="SensorFlow logo">
</p>

<h1 align="center">SensorFlow</h1>

<p align="center">
  Adaptive Multimodal Accessibility System
</p>

<p align="center">
  C++20 | Qt6 | Python | Raspberry Pi | NVIDIA GPU | Whisper
</p>

## About

SensorFlow is a personalized accessibility system for Windows, designed
to support independent computer interaction, software engineering,
academic research, and everyday communication.

## SensorFlow Voice

A functional local dictation workspace providing:

- Polish and English speech recognition
- GPU-accelerated Whisper large-v3-turbo
- Live transcription
- Real audio waveform visualization
- Word counter
- Clipboard and text file export
- Configurable desktop launcher

## System architecture

```mermaid
flowchart TD
    MIC["ReSpeaker Lite"]
    PI["Raspberry Pi 4B"]
    VAD["PCM framing / Silero VAD / Segmentation"]
    RMS["Audio RMS telemetry"]
    GPU["Windows RTX GPU / Whisper"]
    GUI["SensorFlow Voice / C++20 / Qt6"]

    MIC --> PI
    PI --> VAD
    PI --> RMS
    VAD -->|"Audio via SSH"| GPU
    GPU -->|"Transcription via SSH"| PI
    PI -->|"Text via SSH"| GUI
    RMS -->|"Audio levels via SSH"| GUI

    style MIC fill:#192c44,color:#e5e7eb
    style PI fill:#192c44,color:#e5e7eb
    style VAD fill:#293241,color:#e5e7eb
    style RMS fill:#1e4263,color:#e5e7eb
    style GPU fill:#254523,color:#e5e7eb
    style GUI fill:#192c44,color:#69bffa
```

## Documentation

- [Installation and configuration guide](SensorFlow-initial-scaffold/README.md)
- [C++ and Qt desktop application](SensorFlow-initial-scaffold/cpp/desktop/)
- [GPU speech recognition service](SensorFlow-initial-scaffold/gpu_asr/)

## Development roadmap

- [x] C++ desktop application
- [x] Raspberry Pi audio acquisition
- [x] GPU speech recognition
- [x] Multilingual dictation
- [x] Real audio visualization
- [x] Local configuration separation
- [ ] Portable Windows installer
- [ ] Installation validation on another computer
- [ ] Eye-tracking integration
- [ ] Multimodal adaptive accessibility

## Project status

Functional development MVP validated on the development hardware.

A standalone installer and cross-machine validation are planned.
