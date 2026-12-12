# Schroeder Reverb | C++ DSP

A mathematical approach to algorithmic reverberation, built from scratch in C++.

This project implements a Schroeder reverberator: parallel feedback comb filters feeding series all-pass filters, to simulate the decay and diffusion of sound in an acoustic space.

The long-term goal is to develop a lightweight, resource-efficient reverb system that can eventually be integrated into Unreal Engine 5 as a native C++ audio effect, with room characteristics driven by physical parameters rather than arbitrary presets.

---

## Project Overview

The project began as an exploration of fundamental digital signal processing concepts, with each component implemented and tested independently (using impulse responses) before being combined into a complete reverb.

The current implementation consists of:

- Four parallel feedback comb filters (29.7, 37.1, 41.1 and 43.7 ms) to generate the reverberation tail.
- Two all-pass filters in series (5.0 and 1.7 ms) to increase echo density and diffusion.
- Adjustable feedback coefficients to control decay.
- Dry/wet mixing to blend the processed and original signals.
- Decibel-based attenuation (pad) on the comb output to manage signal levels.
- An appended silent tail, so the reverb can ring out after the audio ends.
- WAV file input and output using [libsndfile](https://github.com/libsndfile/libsndfile).
- Mono and stereo support. Stereo files are split into left and right channels, each processed by its own independent reverb, then interleaved again. Files with more than two channels are rejected.

---

## Signal Flow

```text
               ┌─ Comb 1 (29.7 ms) ─┐
               ├─ Comb 2 (37.1 ms) ─┤
Input ─────────┤                    ├─► Sum ─► Pad (dB) ─► All-pass 1 (5.0 ms) ─► All-pass 2 (1.7 ms) ─► Wet
               ├─ Comb 3 (41.1 ms) ─┤
               └─ Comb 4 (43.7 ms) ─┘

Output = (1 - mix) x Dry + mix x Wet
```

Every comb filter receives the original input sample. The all-pass filters are chained, so each one is fed by the one before it.

---

## DSP Fundamentals

### 1. Delay Line

The foundation of the system is a circular buffer implementing a discrete-time delay:

$$
y[n] = x[n-N]
$$

Where `N` is the delay length in samples, `x[n]` is the input and `y[n]` is the delayed output. Delay lengths are specified in milliseconds and converted to samples using the audio file's sample rate.

### 2. Feedback Comb Filter

The comb filter feeds a delayed copy of its own output back into its input:

$$
y[n] = x[n] + g \cdot y[n-N]
$$

The feedback coefficient `g` sets how quickly successive echoes decay. It must stay below 1, otherwise the echoes never fade (or grow). Several comb filters with different delay lengths run in parallel to build a more complex tail.

### 3. Feedback All-Pass Filter

The all-pass filter increases echo density while keeping a flat magnitude response:

$$
y[n] = -g \cdot x[n] + x[n-N] + g \cdot y[n-N]
$$

Its purpose is to diffuse the reflections from the comb filters, reducing the perception of distinct, repetitive echoes.

### 4. Pad (Attenuation)

Summing four comb filters raises the level, so the sum is attenuated by a user-set amount in decibels:

$$
\text{gain} = 10^{-\text{pad}/20}
$$

### 5. Dry/Wet Mixing

The final output combines the original signal with the reverberated signal:

$$
y[n] = (1-m) \cdot x[n] + m \cdot r[n]
$$

Where `m` is the wet mix coefficient and `r[n]` is the processed signal.

---

## Building and Running

Requires a C++17 compiler and [libsndfile](https://github.com/libsndfile/libsndfile) installed and linked.

**Visual Studio:** link libsndfile in the project properties, then build and run.

**g++:**

```bash
g++ -std=c++17 *.cpp -o schroeder_reverb -lsndfile
./schroeder_reverb
```

The program asks for, in order:

```text
Input WAV path
Output WAV path
Comb filter feedback gain     0 up to (not including) 1
All-pass feedback gain        0 up to (not including) 1
Dry/wet mix                   0 (dry) to 1 (wet)
Pad in dB                     e.g. 12
```

A reasonable starting point: comb gain 0.8, all-pass gain 0.7, mix 0.3, pad around 12 dB. Adjust the pad by ear and check the output peak so that it does not clip. Short, sharp sounds such as a clap or a drum hit are the easiest to judge a reverb on.

The output file is longer than the input, because silence is appended so the tail can finish.

---

## Current Features

- [x] Circular-buffer delay line
- [x] Milliseconds-to-samples conversion
- [x] Feedback comb filter
- [x] Feedback all-pass filter
- [x] Four parallel comb filters
- [x] Two all-pass filters in series
- [x] Adjustable feedback coefficients
- [x] Dry/wet mixing
- [x] Decibel-based signal attenuation
- [x] WAV file loading and exporting
- [x] Appended tail so the reverb rings out
- [x] Mono and stereo processing

---

## Known Limitations

- **Offline only.** The whole file is processed at once. It is not a real-time effect yet.
- **One gain for every comb.** The shorter combs fade faster than the longer ones, so the tail does not decay evenly. Per-comb gains derived from a target RT60 are planned (Phase 3).
- **Same delay times on both channels.** A centred source gives a centred reverb. Offsetting the right channel's delays to add width is a possible later step.
- **Classic published delay times** and no high-frequency damping, so the reverb has the metallic character typical of a basic Schroeder design.
- **Fixed tail length.** The appended silence is a compile-time constant, so very long decays need it increased.
- **Mono and stereo only.**

---

## Development Roadmap

### Phase 1: DSP Foundations

- [x] Implement and test a circular-buffer delay line.
- [x] Implement a feedback comb filter.
- [x] Implement a feedback all-pass filter.
- [x] Validate filter behaviour using impulse responses.

### Phase 2: Complete Schroeder Reverberator

- [x] Expand to four parallel comb filters.
- [x] Add two serial all-pass filters.
- [ ] Refine delay lengths to minimise repetitive resonances.
- [ ] Evaluate decay characteristics and echo density.
- [x] Compare processed audio against the original in a DAW.

### Phase 3: Physically Informed Reverberation

- [ ] Implement Sabine's reverberation-time equation:

$$
RT_{60} = \frac{0.161 \, V}{A}
$$

Where `V` is room volume in cubic metres and `A` is equivalent absorption area in square metres.

- [ ] Derive comb filter feedback coefficients from the desired RT60:

$$
g = 10^{\frac{-3d}{RT_{60}}}
$$

Where `d` is that comb filter's delay time in seconds.

- [ ] Introduce room dimensions and surface absorption as system parameters.
- [ ] Investigate how room geometry and material properties influence the impulse response.

### Phase 4: DSP Refinement

- [ ] Introduce low-pass filtering into the comb feedback paths to simulate high-frequency absorption.
- [x] Implement stereo processing.
- [ ] Investigate optimisation opportunities and memory allocation.
- [ ] Evaluate CPU performance and processing efficiency.

### Phase 5: Unreal Engine 5 Integration

- [ ] Develop a native C++ audio effect.
- [ ] Integrate the reverb into an Unreal Engine 5 project.
- [ ] Expose room dimensions and material properties as parameters.
- [ ] Connect environmental volume triggers to the reverberation system.
- [ ] Explore dynamic acoustic transitions between spaces.

---

## Design Goals

- **Mathematical foundations:** build the system from established DSP theory instead of relying on pre-existing reverb plugins or black-box implementations.
- **Resource efficiency:** lightweight DSP operations, circular buffers and predictable memory usage, with real-time audio processing as the eventual target.
- **Physical modelling:** explore the relationship between room geometry, absorption and reverberation time to create acoustically informed environments.
- **Interactive audio:** ultimately, allow Unreal Engine environments to influence their own acoustic response dynamically.

---

## Technologies

- **Language:** C++
- **Audio I/O:** libsndfile
- **Engine target:** Unreal Engine 5
- **DSP concepts:** delay lines, feedback networks, comb filters, all-pass filters, impulse responses and reverberation-time modelling

---

## References

- [Julius O. Smith: Physical Audio Signal Processing](https://ccrma.stanford.edu/~jos/pasp/)
- [Julius O. Smith: Schroeder Reverberators](https://ccrma.stanford.edu/~jos/pasp/Schroeder_Reverberators.html)
- [libsndfile](https://github.com/libsndfile/libsndfile)

---

An ongoing exploration of C++, digital signal processing and procedural audio systems.
