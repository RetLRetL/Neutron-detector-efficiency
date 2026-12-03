# Neutron Detector Efficiency Simulation (Geant4 + FREYA)

Monte Carlo simulation of a **Helium-3 proportional neutron counter** (`Helium-50/380-3,25/HN`) surrounded by a **polyethylene (PE) moderator** and irradiated by a **Cf-252** spontaneous fission source. The primary goal is to determine the optimal PE moderator thickness that maximizes neutron detection efficiency.

The codebase supports two interchangeable source generation backends (`GEANT` native radioactive decay and LLNL `FREYA` correlated event-by-event spontaneous fission) and uses per-source early track termination to optimize runtime without biasing per-fission efficiency statistics.

---

## Table of Contents

1. [Detector & Source Geometry](#detector--source-geometry)
2. [Physics & Generation Modes](#physics--generation-modes)
3. [Per-Source Tracking & Efficiency Definition](#per-source-tracking--efficiency-definition)
4. [Prerequisites & Installation](#prerequisites--installation)
5. [Building the Project](#building-the-project)
6. [Configuration (`src/settings.h`)](#configuration-srcsettingsh)
7. [Running the Simulation](#running-the-simulation)
8. [ROOT Analysis & Parsers](#root-analysis--parsers)
9. [Project Structure](#project-structure)

---

## Detector & Source Geometry

All geometrical and physical constants are centralized in `src/settings.h` and constructed in `src/detector.cpp`:

* **Sensitive Volume (`He3Gas`):** Cylindrical active gas region filled with pure $^{3}\text{He}$ at $2.5\text{ atm}$ and $293.15\text{ K}$ (radius $24\text{ mm}$, active length $378\text{ mm}$).
* **Anode Wire & Electric Field:** Central copper anode wire (radius $0.5\text{ mm}$) at $+1450\text{ V}$, generating a radial logarithmic electric field ($E(r) = \frac{V}{r \ln(R_{\text{out}}/R_{\text{in}})}$) inside the gas volume.
* **Detector Housing:** Stainless steel cylindrical body ($1\text{ mm}$ wall thickness, outer radius $25\text{ mm}$, length $380\text{ mm}$) closed by $1\text{ mm}$ steel end caps.
* **Polyethylene Moderator (`Polyethylene`):** Rectangular block surrounding the detector envelope ($Y, Z$ half-widths equal to $T_{\text{PE}} + 25\text{ mm}$; $X$ half-width $200\text{ mm}$, shifted by $+11\text{ mm}$ along the detector axis $X$).
* **Cf-252 Sample (`Cf252Sample`):** Cylindrical source (radius $20\text{ mm}$, height $10\text{ mm}$) centered at $X = 0$, $Z = 0$, and $Y = T_{\text{PE}}$ (half-embedded in the top face of the PE moderator). Source positions are sampled uniformly inside the cylinder volume.

---

## Physics & Generation Modes

* **Hadronic & Electromagnetic Physics:** `FTFP_BERT_HP` (high-precision thermal neutron transport) combined with `G4RadioactiveDecayPhysics`.
* **Detection Criterion:** A neutron step inside `He3Gas` that produces both a **proton** ($p$) and a **triton** ($^{3}\text{H}$) via the $^{3}\text{He}(n,p)^{3}\text{H}$ capture reaction.

You can switch between two source generators in `src/settings.h`:

| Mode | Enum Value | Description |
| :--- | :--- | :--- |
| **FREYA** *(default)* | `Settings::GenerationMode::FREYA` | Calls LLNL FREYA (`fissionEvent`, correlation option `3`) to generate correlated neutron and gamma multiplicities, energies, directions, and emission times for each spontaneous fission of $^{252}\text{Cf}$. Shares Geant4's RNG stream (`G4UniformRand`). |
| **Geant4** | `Settings::GenerationMode::GEANT` | Places a stationary $^{252}\text{Cf}$ ion (`Z=98, A=252`) and lets Geant4 handle the decay. Heavy fission fragments ($A > 4$) are killed immediately in `StackingAction`. |

### Custom Cf-252 Decay Table (GEANT Mode Only)

To compare `GEANT` mode directly against `FREYA` spontaneous fission, `GEANT` mode requires a custom radioactive decay table where $^{252}\text{Cf}$ undergoes **100% spontaneous fission** (excluding the natural $\alpha$-decay branch).

* Default path: `data/z98.a252_modify.txt`
* Runtime override via environment variable:
  ```bash
  export G4_CF252_DECAY_DATA_FILE=/absolute/path/to/z98.a252_modify.txt
  ```

---

## Per-Source Tracking & Efficiency Definition

Each `G4Event` simulates `Settings::N_IONS` (default: `10`) independent $^{252}\text{Cf}$ nuclei/fissions. Because a single fission emits multiple neutrons, efficiency is defined **per fission decay**, not per `G4Event` and not per individual neutron capture:

$$\epsilon = \frac{\texttt{DetectedDecays}}{\texttt{TotalDecays}}, \qquad \sigma_\epsilon = \sqrt{\frac{\epsilon (1 - \epsilon)}{\texttt{TotalDecays}}}$$

* **`TotalDecays`:** Total number of generated $^{252}\text{Cf}$ spontaneous fissions (`N_EVENTS * N_IONS`).
* **`DetectedDecays`:** Number of unique fission sources (`sourceID`) that produced **at least one** $^{3}\text{He}(n,p)^{3}\text{H}$ reaction.

### Early Track Termination Optimization

1. Each source in an event is assigned a local `sourceID` (`0 ... N_IONS - 1`) via `SourcePrimaryParticleInformation`.
2. `TrackingAction` propagates `SourceTrackInformation` to every secondary particle created in the cascade.
3. As soon as any neutron from a given `sourceID` triggers $^{3}\text{He}(n,p)^{3}\text{H}$ in `SteppingAction`, that `sourceID` is recorded once in `EventAction::MarkDetectedDecay()`.
4. All remaining active and queued tracks belonging to that `sourceID` are immediately killed (`fStopAndKill` / `fKill`) in `SteppingAction`, `TrackingAction`, and `StackingAction`, while the remaining `N_IONS - 1` sources in the same `G4Event` continue simulating normally.

> **Note:** Because secondary tracks from a detected source are terminated immediately after its first capture reaction, this optimization is strictly intended for detection efficiency and first-capture neutron energy measurements—not for total energy deposition or multi-capture multiplicity per fission.

---

## Prerequisites & Installation

* **C++17** compatible compiler (`g++`)
* **Geant4** (with `geant4-config` in `PATH` and data libraries sourced)
* **ROOT** (with `root-config` in `PATH`)
* **LLNL FREYA v2.0.5** (`fissionEvent.h` and `libFission`)

### Environment Variables

* `FREYA_ROOT`: Path to the FREYA installation (defaults to `$HOME/llnl/fission_v2.0.5`).
* `FREYADATAPATH`: Path to FREYA nuclear data containing `react.dat` (defaults to `$FREYA_ROOT/data_freya`).
* `G4_CF252_DECAY_DATA_FILE`: Optional path to the custom $^{252}\text{Cf}$ decay file for `GEANT` mode (defaults to `data/z98.a252_modify.txt`).

---

## Building the Project

Run the build script from the repository root:

```bash
./compile.sh
```

If FREYA is installed in a non-default directory:

```bash
FREYA_ROOT=/path/to/fission_v2.0.5 ./compile.sh
```

This compiles all sources in `src/` and produces the `./main` executable in the project root.

---

## Configuration (`src/settings.h`)

Key compile-time parameters in `namespace Settings` (requires `./compile.sh` after editing):

| Parameter | Default | Description |
| :--- | :--- | :--- |
| `GENERATION_MODE` | `GenerationMode::FREYA` | Selects `FREYA` or `GEANT` fission generator. |
| `N_IONS` | `10` | Number of independent $^{252}\text{Cf}$ fissions per `G4Event`. |
| `DEFAULT_PE_THICKNESS` | `20.0 * cm` | Fallback PE moderator thickness if not passed via CLI. |
| `DEFAULT_N_EVENTS` | `1` | Fallback number of `G4Event`s if not passed via CLI. |
| `OUTPUT_DETECTED_NEUTRON_ENERGIES` | `false` | Prints `detected: <energy_eV>` upon each first capture. Keep `false` for efficiency scans; set `true` for spectrum collection. |
| `ENABLE_VISUALIZATION` | `false` | Opens the Geant4 OpenGL GUI (`OGL`) after initialization. |
| `ENABLE_TIMING` | `false` | Measures and prints wall-clock execution time for `BeamOn`. |

---

## Running the Simulation

```bash
./main [PE_thickness_cm] [number_of_events]
```

**Examples:**

```bash
# Run with default settings (20 cm PE, 1 event)
./main

# Run with 12 cm PE thickness and 5000 events (50,000 fissions if N_IONS = 10)
./main 12 5000
```

---

## ROOT Analysis & Parsers

Automated parameter scans, efficiency plotting, spectrum extraction, and Maxwellian fitting are implemented as standalone ROOT macros in `macro/`.

See **[`macro/README.md`](macro/README.md)** for full instructions on running `run_scan.C`, `plot_efficiency.C`, `style_efficiency.C`, `difference.C`, `energy_parce.C`, and `fit_neutrons.C`.

---

## Project Structure

```text
Neutron-detector-efficiency/
├── compile.sh                        # Build script linking Geant4, ROOT, and FREYA
├── main                              # Compiled simulation binary
├── README.md                         # Main project documentation
├── data/
│   ├── README.txt                    # Instructions for custom Cf-252 decay data
│   └── z98.a252_modify.txt           # 100% SF decay table for GEANT mode
├── src/
│   ├── main.cpp                      # Entry point, CLI parsing, run initialization
│   ├── settings.h                    # Geometry, gas, field, and generator settings
│   ├── detector.cpp/.h               # Geant4 detector, PE moderator, and sample geometry
│   ├── he3_electric_field.cpp/.h     # Radial logarithmic electric field in He-3 tube
│   ├── primary_generator.cpp/.h      # Uniform sample sampling & generator routing
│   ├── freya_fission_generator.cpp/.h# LLNL FREYA wrapper and RNG integration
│   ├── freya_fission_result.h        # Plain data structures for FREYA fission products
│   ├── geant4_decay_generator.cpp/.h # Geant4 Cf-252 primary ion generator
│   ├── source_track_information.h    # Event, primary, and track sourceID metadata
│   ├── tracking_action.cpp/.h        # Propagates sourceID; kills stopped source tracks
│   ├── stacking_action.cpp/.h        # Counts born neutrons; filters heavy ions & stopped IDs
│   ├── stepping_action.cpp/.h        # Detects Cf-252 decays and 3He(n,p)3H captures
│   ├── event_action.cpp/.h           # Per-event tracking of unique/stopped sourceIDs
│   └── run_action.cpp/.h             # Accumulates run counters and prints summary
└── macro/
    ├── README.md                     # Documentation for ROOT parsers and plotting macros
    ├── run_scan.C                    # Sweeps PE thickness and stores efficiency counters
    ├── plot_efficiency.C             # Computes efficiency histogram with binomial errors
    ├── style_efficiency.C            # Generates publication-styled percentage plot
    ├── difference.C                  # Overlays GEANT vs. FREYA efficiency curves
    ├── energy_parce.C                # Collects kinetic energies of detected neutrons
    └── fit_neutrons.C                # Fits detected neutron spectrum with truncated Maxwellian
```
