# Taster Implementation Plan

Taster is a MIDI-triggered sampler player inspired by the architecture and workflow of RVRSE. It allows users to load a one-shot sample and trigger it via MIDI notes.

## 1. Objectives
- Load WAV/AIFF samples from disk.
- Trigger playback on MIDI Note-On.
- Support velocity sensitivity.
- Provide a clear waveform visualization.
- Maintain a thread-safe, real-time safe architecture.

## 2. Architecture (Two-Layer Model)
Following the RVRSE design, we will use a strict separation between offline and real-time processing.

### Offline Layer (Background Thread)
- **Sample Loading**: Use `dr_wav` to decode audio files.
- **Preprocessing**: Resample to host sample rate, normalize if needed.
- **Buffer Management**: Store deinterleaved float32 samples in a shared structure.

### Real-Time Layer (Audio Thread)
- **Voice Management**: Handle a single (or multiple) playback voices.
- **MIDI Processing**: Sample-accurate triggering using `IMidiQueue`.
- **Playback**: Read from the pre-computed buffer with velocity scaling and basic envelopes.

## 3. Component Breakdown

### DSP & Logic
- `SampleData.h`: Struct for holding audio buffers (stereo).
- `SampleLoader.h/.cpp`: Wrappers for `dr_wav` to load files into `SampleData`.
- `Taster.h/.cpp`: Main plugin class.
    - `ProcessBlock()`: Real-time playback logic.
    - `OnIdle()`: Check for background task completion.
- `Voice.h`: Represents an active playback instance (position, velocity, state).

### GUI
- `WaveControl.h`: A custom IControl to display the loaded sample and the current playback position (already partially present).
- `Taster.cpp`: Layout logic for parameters (Gain, maybe ADSR in the future).

## 4. Implementation Steps

### Phase 1: Basic Sample Loading & Playback
- [x] Integrate `dr_wav`.
- [x] Implement `SampleLoader` to read a file into a buffer.
- [x] Implement basic MIDI Note-On triggering in `ProcessBlock`.
- [x] Basic gain and velocity support.

### Phase 2: Architecture Refinement
- [x] Implement the background loading thread (avoiding UI hangs).
- [x] Use `std::atomic` for thread signaling.
- [ ] Implement a simple AHD (Attack-Hold-Decay) envelope to prevent clicks.

### Phase 3: GUI & Visualization
- [x] Create `WaveControl` using `IGraphics`.
- [x] Connect waveform display to the loaded buffer.
- [x] Add a playhead indicator.

### Phase 4: Advanced Features (Optional)
- [ ] Pitch shifting (note-to-pitch mapping).
- [ ] Loop points.
- [ ] Multiple voices (polyphony).

## 5. File Map
- `Taster.h / .cpp`: Main entry point.
- `SampleData.h`: Audio storage.
- `SampleLoader.h / .cpp`: Disk I/O.
- `WaveControl.h`: UI visualization.
