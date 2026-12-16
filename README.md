# ci-regression-gate-c17

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25305919.svg)](https://doi.org/10.5281/zenodo.25305919)
[![Standard: ISO C17](https://img.shields.io/badge/Standard-ISO%20C17-00599C.svg)]()
[![ORCID](https://img.shields.io/badge/ORCID-0009--0009--8291--4263-A6CE39.svg)](https://orcid.org/0009-0009-8291-4263)
[![Bitcoin Prior Art](https://img.shields.io/badge/Bitcoin%20Block-%23980431-F7931A.svg)](proof/registrarobra/README.md)

**Reproducible artifact (`v1.1.0`, ACM/IEEE/USENIX empirical standard) for ZND-04:** *"Automated Detection of Silent Performance Regressions in Local Zero-Cloud CI: Dual-Silicon Empirical MDE and ROC Analysis"* (R. Morbeck, Merun Labs, Brasília, DF, Brazil).

## Overview

A zero-dependency ISO C17 controlled slowdown-injection benchmark quantifying empirical **Minimum Detectable Effect Size (MDE)** and **False Alarm Rate (FAR)** across **`560` real bare-metal CI trials** (`40` independent runs $\times$ `7` exact slowdowns $\delta \in \{0\%, +1\%, +2\%, +3\%, +5\%, +10\%, +20\%\}$ on each host, parity hash `0xc4c4e09f95bdd214`):
1. **Zero False Alarms Across Both OSes (`0/80 = 0.0%`):** Under real Linux `powersave` DVFS, sequential Welch-$t$ and sequential median both suffer **`10.0%` (`4/40`)** false alarms at $\delta = 0\%$ (`5/80 = 6.3%` Welch-$t$ combined), whereas palindromic `ABBA + rIQR <= 5%` + exact `13/15` sign test (`p = 0.00369`) achieves **`0/80 (0.0%)`**.
2. **`+2.0%` Cross-OS Empirical MDE (`97.5%` combined recall):** Merun `ABBA+IQR` achieves **`95.0%` (`38/40`)** on Windows 11 (`AMD Zen 2 / MSVC 19.50`) and **`100.0%` (`40/40`)** on bare-metal Ubuntu 26.04.1 (`Intel Arrow Lake / GCC 15.2.0`), vs. `82.5%` for sequential Welch-$t$.
3. **`5.3x–10.8x` Lower Estimation Error:** MAE stays inside **`0.082%–0.285%`** vs. `0.325%–2.017%` sequential, with only `5/560 (0.89%)` transient host spikes cleanly quarantined as `NOISY_RETRY`.

## Dual-Silicon Reference Results (`560` Bare-Metal CI Trials, Core `2`)

| Injected $\delta$ | Win11 Welch-$t$ | Win11 `ABBA+IQR` | Win11 MAE (ABBA/Seq) | Linux Welch-$t$ | Linux `ABBA+IQR` | Linux MAE (ABBA/Seq) |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **`+0.0%` (FAR)** | `2.5%` (`1/40`) | **`0.0%` (`0/40`)** | **`0.12%`** / `1.33%` | `10.0%` (`4/40`) | **`0.0%` (`0/40`)** | **`0.29%`** / `0.55%` |
| `+1.0%` | `80.0%` | `77.5%` (`31/40`) | **`0.08%`** / `0.33%` | `65.0%` | `64.1%` (`25/39`) | **`0.23%`** / `1.96%` |
| **`+2.0%` (MDE)** | `85.0%` | **`95.0%` (`38/40`)** | **`0.12%`** / `1.24%` | `80.0%` | **`100.0%` (`40/40`)** | **`0.20%`** / `1.03%` |
| `+3.0%` | `85.0%` | `92.1%` (`35/38`) | **`0.14%`** / `1.84%` | `97.5%` | `97.5%` (`39/40`) | **`0.15%`** / `0.37%` |
| `+5.0%` | `90.0%` | **`100.0%` (`38/38`)** | **`0.24%`** / `1.44%` | `97.5%` | **`100.0%` (`40/40`)** | **`0.20%`** / `0.67%` |
| `+10.0%` | `100.0%` | **`100.0%` (`40/40`)** | **`0.20%`** / `1.10%` | `100.0%` | **`100.0%` (`40/40`)** | **`0.23%`** / `0.81%` |
| `+20.0%` | `100.0%` | **`100.0%` (`40/40`)** | **`0.25%`** / `2.02%` | `100.0%` | **`100.0%` (`40/40`)** | **`0.51%`** / `0.75%` |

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

- **Bilingual Preprints (`v1.1`, `CC BY 4.0`):** [`paper/ZND-04_Local_CI_Regression_MDE_ROC_C17_EN.pdf`](paper/ZND-04_Local_CI_Regression_MDE_ROC_C17_EN.pdf) (`EN`) · [`paper/ZND-04_CI_Local_Regressao_MDE_ROC_C17_PT-BR.pdf`](paper/ZND-04_CI_Local_Regressao_MDE_ROC_C17_PT-BR.pdf) (`PT-BR`).
- **Prior-Art Anchoring (Bitcoin Block `#980431`):** Independent Bitcoin mainnet timestamping via RegistrarObra in [`proof/registrarobra/`](proof/registrarobra/README.md) (`TX 649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f` — 8-language certificates + `.ots` OpenTimestamps proofs for the `v1.0` prior-art release).

## Methodology Note

*AI-Accelerated Research:* Conception, architecture, experimental hypotheses, engineering decisions, and full accountability belong to the human author (R. Morbeck, Merun Labs). AI coding and editorial assistants were used to accelerate drafting, typesetting, and bilingual editing; all benchmarks, disassembly audits, and verification runs were executed deterministically on real hardware and are independently reproducible with the build scripts above.

## License

Code is released under the **MIT License** (`LICENSE`). Accompanying bilingual preprints (`EN` and `PT-BR`) in `paper/` and on Zenodo are licensed under **CC BY 4.0**.
