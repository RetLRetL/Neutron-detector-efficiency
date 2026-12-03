# Quick Start: Neutron Detector Efficiency

## Build

```bash
# Default FREYA location: $HOME/llnl/fission_v2.0.5
./compile.sh

# If FREYA is installed elsewhere:
FREYA_ROOT=/full/path/to/fission_v2.0.5 ./compile.sh
```

The executable `main` is created in the project directory.

## Run

```bash
./main              # default: 20 cm PE, 1 event
./main 20 10000     # 20 cm PE, 10000 events
```

Arguments: `<PE_thickness_cm> <n_events>`

## Key Parameters in `settings.h`

| Parameter | Default | Description |
|-----------|---------|-------------|
| `GENERATION_MODE` | `GenerationMode::GEANT` | Switch between `GEANT` and `FREYA`. Rebuild after changing. |
| `N_IONS` | `10` | Number of source points (Cf-252 nuclei in GEANT, fission acts in FREYA) per Geant4 event. |
| `DEFAULT_PE_THICKNESS` | `20.0 * cm` | Default PE thickness if not given on the command line. |
| `DEFAULT_N_EVENTS` | `1` | Default number of Geant4 events if not given on the command line. |
| `ENABLE_VISUALIZATION` | `false` | Enable/disable Geant4 visualization. |
| `OUTPUT_DETECTED_NEUTRON_ENERGIES` | `false` | Enable to print neutron energies for spectrum collection (`energy_parce.C`). Keep `false` for efficiency scans. |
| `ENABLE_TIMING` | `false` | Measure and print `BeamOn` execution time. |
| `CF252_DECAY_DATA_FILE` | `"data/z98.a252_modify.txt"` | Custom GEANT decay table path (relative to working directory). Overridable via `G4_CF252_DECAY_DATA_FILE`. |

## GEANT Mode: Custom Decay Table

Place the custom Cf-252 decay table at `data/z98.a252_modify.txt` or set:

```bash
G4_CF252_DECAY_DATA_FILE=/absolute/path/z98.a252_modify.txt ./main 1 10
```

The table must define only the spontaneous fission branch with 100% probability.

## FREYA Data Path

If `FREYADATAPATH` is not set, the code expects `$HOME/llnl/fission_v2.0.5/data_freya`. Override with:

```bash
export FREYADATAPATH=/full/path/to/data_freya
```

## ROOT Analysis Quick Reference

### Efficiency Scan

```bash
# In settings.h: OUTPUT_DETECTED_NEUTRON_ENERGIES = false
./compile.sh
root -l -q 'run_scan.C()'
root -l -q 'plot_efficiency.C()'
```

### Detected-Neutron Spectrum

```bash
# In settings.h: OUTPUT_DETECTED_NEUTRON_ENERGIES = true
./compile.sh
# Edit PE_THICKNESS_CM and EVENTS_PER_RUN in energy_parce.C
root -l -q 'energy_parce.C()'
root -l -q 'fit_neutrons.C()'
```

## Efficiency Formula

$$
\epsilon = \frac{\texttt{DetectedDecays}}{\texttt{TotalDecays}}, \quad \sigma_\epsilon = \sqrt{\frac{\epsilon(1-\epsilon)}{\texttt{TotalDecays}}}
$$

- `TotalDecays` = number of all source decays/fission acts.
- `DetectedDecays` = number of unique sources that produced at least one ³He(n,p)³H reaction.
