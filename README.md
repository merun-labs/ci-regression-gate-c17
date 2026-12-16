# ci-regression-gate-c17

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Standard: ISO C17](https://img.shields.io/badge/Standard-ISO%20C17-00599C.svg)]()
[![ORCID](https://img.shields.io/badge/ORCID-0009--0009--8291--4263-A6CE39.svg)](https://orcid.org/0009-0009-8291-4263)

**Reproducible artifact for ZND-04:** *"Automated Detection of Silent Performance Regressions in Local Zero-Cloud CI: Empirical MDE and ROC Analysis"* (R. Morbeck, Merun Labs, Brasília, DF, Brazil).

## Overview

A zero-dependency ISO C17 controlled slowdown-injection benchmark quantifying empirical **Minimum Detectable Effect Size (MDE)** and **False Alarm Rate (FAR)** across `280` real hardware CI trials (`40` independent runs per slowdown level $\delta \in \{0\%, +1\%, +2\%, +3\%, +5\%, +10\%, +20\%\}$):
1. **Ground-Truth Injection:** unoptimizable 64-bit serial dependency chain scaled linearly by `volatile uint32_t steps` (`4,000` base steps, `~250 us` per sample on Core `2`).
2. **`+2.0%` MDE at `0.0%` False Alarms:** Merun `ABBA + rIQR <= 5%` + exact `13/15` binomial sign test (`p = 0.00369`) achieves **`95.0%` recall at `+2.0%`**, **`100.0%` at `>= +5.0%`**, and **`0/40 (0.0%)` false alarms at `0.0%`**.
3. **`5.4x–10.8x` Lower Estimation Error:** MAE stays within **`0.082%–0.254%`** vs. `0.325%–2.017%` for sequential Welch-$t$.

## Reference Results (`MSVC 18 x64 /O2`, Core `2`, `280` CI Trials, Parity `0xc4c4e09f95bdd214`)

| Injected $\delta$ | Seq Welch-$t$ | Seq Median | **Merun `ABBA+IQR`** | `ABBA` MAE | Seq MAE |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **`+0.0%` (FAR)** | `1/40 (2.5%)` | `0/40 (0.0%)` | **`0/40 (0.0%, noisy=0)`** | **`0.123%`** | `1.331%` |
| `+1.0%` | `32/40 (80.0%)` | `5/40 (12.5%)` | `31/40 (77.5%, noisy=0)` | **`0.082%`** | `0.325%` |
| **`+2.0%` (MDE)** | `34/40 (85.0%)` | `35/40 (87.5%)` | **`38/40 (95.0%, noisy=0)`** | **`0.116%`** | `1.235%` |
| `+3.0%` | `34/40 (85.0%)` | `38/40 (95.0%)` | `35/38 (92.1%, noisy=2)` | **`0.140%`** | `1.841%` |
| `+5.0%` | `36/40 (90.0%)` | `38/40 (95.0%)` | **`38/38 (100.0%, noisy=2)`** | **`0.238%`** | `1.435%` |
| `+10.0%` | `40/40 (100%)` | `40/40 (100%)` | **`40/40 (100.0%, noisy=0)`** | **`0.204%`** | `1.104%` |
| `+20.0%` | `40/40 (100%)` | `40/40 (100%)` | **`40/40 (100.0%, noisy=0)`** | **`0.254%`** | `2.017%` |

## Quick Reproduction

### Linux / macOS (GCC or Clang)
```bash
make test
```

### Windows (MSVC x64 Developer Command Prompt)
```bat
build_msvc.bat
```

## Companion Papers & Provenance

- **Bilingual Preprints (`CC BY 4.0`):** `paper/ZND-04_Local_CI_Regression_MDE_ROC_C17_EN.pdf` (`EN`) · `paper/ZND-04_CI_Local_Regressao_MDE_ROC_C17_PT-BR.pdf` (`PT-BR`) *(attached upon Zenodo release after Bitcoin prior-art confirmation)*.
- **Prior-Art Anchoring:** Independent Bitcoin blockchain timestamping via RegistrarObra (`proof/registrarobra/`, added upon block confirmation prior to public release).

## Methodology Note

*AI-Accelerated Research:* Conception, architecture, experimental hypotheses, engineering decisions, and full accountability belong to the human author (R. Morbeck, Merun Labs). AI coding and editorial assistants were used to accelerate drafting, typesetting, and bilingual editing; all benchmarks, disassembly audits, and verification runs were executed deterministically on real hardware and are independently reproducible with the build scripts above.

## License

Code is released under the **MIT License** (`LICENSE`). Accompanying bilingual preprints (`EN` and `PT-BR`) in `paper/` and on Zenodo are licensed under **CC BY 4.0**.
