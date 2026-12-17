# ci-regression-gate-c17

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25305918.svg)](https://doi.org/10.5281/zenodo.25305918)
[![Standard: ISO C17](https://img.shields.io/badge/Standard-ISO%20C17-00599C.svg)]()
[![ORCID](https://img.shields.io/badge/ORCID-0009--0009--8291--4263-A6CE39.svg)](https://orcid.org/0009-0009-8291-4263)
[![Bitcoin Prior Art](https://img.shields.io/badge/Bitcoin%20Block-%23980431-F7931A.svg)](proof/registrarobra/README.md)

**Reproducible artifact (`v1.2.0`, ACM/USENIX artifact evaluation guidelines) for ZND-04:** *"Automated Detection of Silent Performance Regressions in Local Zero-Cloud CI: Dual-Silicon Empirical MDE and ROC Analysis"* (R. Morbeck, Merun Labs, Brasília, DF, Brazil).

## Overview

A zero-dependency ISO C17 controlled slowdown-injection benchmark quantifying empirical **Minimum Detectable Effect Size (MDE)** and **False Alarm Rate (FAR)** across **`560` real bare-metal CI trials** (`40` independent runs $\times$ `7` exact slowdowns $\delta \in \{0\%, +1\%, +2\%, +3\%, +5\%, +10\%, +20\%\}$ on each host, parity hash `0xc4c4e09f95bdd214`):
1. **Statistically Significant False-Alarm Reduction (`0/80 = 0.0%`, 95% CI `[0.0%, 4.5%]`):** At $\delta = 0\%$, sequential Welch-$t$ fires `1/40` (`2.5%`) on Windows and `8/40` (`20.0%`, Fisher $p = 0.0053$) on bare-metal Linux v1.2 (`9/80 = 11.3%` combined; two-sided Fisher $p = 0.0031$ vs. `0/80` for `ABBA+IQR`).
2. **`+2.0%` Cross-OS Power Advantage (`97.5%` combined, Fisher $p = 0.0094$):** Targeting $\ge 90\%$ power, `ABBA+IQR` achieves **`95.0%` (`38/40`)** on Windows 11 (`AMD Zen 2 / MSVC 19.50`) and **`100.0%` (`40/40`)** on bare-metal Ubuntu 26.04.1 (`Intel Arrow Lake / GCC 15.2.0` v1.2), vs. `85.0%` (`68/80`) for sequential Welch-$t$.
3. **Threshold-Independent Empirical ROC AUC & Equal-FAR Recall (Linux v1.2, [`results/linux_arrow_lake_v12.txt`](results/linux_arrow_lake_v12.txt)):** At strictly matched `FAR = 0% / 2.5%`, `ABBA` achieves **`AUC = 0.9931` (`82.5% / 95.0%` recall)** at `+1.0%` (vs. `0.7769` / `10.0% / 12.5%` Welch-$t$) and perfect **`AUC = 1.0000` (`100.0% / 100.0%` recall)** from `+2.0%` upward (vs. `17.5% / 30.0%` Welch-$t$, Fisher $p = 1.17 \times 10^{-15}$ at `FAR = 0%`).

## Dual-Silicon Reference Results (`560` Bare-Metal CI Trials, Core `2`)

| Injected $\delta$ | Win11 v1.1 Welch-$t$ | Win11 `ABBA+IQR` | Linux v1.2 Welch-$t$ | Linux v1.2 `ABBA+IQR` | Linux v1.2 ROC AUC (Welch / **ABBA**) | Linux v1.2 Equal-FAR0 (Welch / **ABBA**) |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **`+0.0%` (FAR)** | `2.5%` (`1/40`) | **`0.0%` (`0/40`)** | `20.0%` (`8/40`) | **`0.0%` (`0/40`)** | — | — |
| `+1.0%` | `80.0%` | `77.5%` (`31/40`) | `60.0%` | `47.5%` (`19/40`) | `0.7769` / **`0.9931`** | `10.0%` / **`82.5%`** |
| **`+2.0%` (MDE)** | `85.0%` | **`95.0%` (`38/40`)** | `85.0%` | **`100.0%` (`40/40`)** | `0.8869` / **`1.0000`** | `17.5%` / **`100.0%`** |
| `+3.0%` | `85.0%` | `92.1%` (`35/38`) | `90.0%` | **`100.0%` (`39/39`)** | `0.9381` / **`1.0000`** | `55.0%` / **`100.0%`** |
| `+5.0%` | `90.0%` | **`100.0%` (`38/38`)** | `100.0%` | **`100.0%` (`40/40`)** | `0.9962` / **`1.0000`** | `90.0%` / **`100.0%`** |
| `+10.0%` | `100.0%` | **`100.0%` (`40/40`)** | `100.0%` | **`100.0%` (`40/40`)** | `1.0000` / **`1.0000`** | `100.0%` / **`100.0%`** |
| `+20.0%` | `100.0%` | **`100.0%` (`40/40`)** | `100.0%` | **`100.0%` (`40/40`)** | `0.9981` / **`1.0000`** | `97.5%` / **`100.0%`** |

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

- **Bilingual Preprints (`v1.2`, `CC BY 4.0`):** [`paper/ZND-04_Local_CI_Regression_MDE_ROC_C17_EN.pdf`](paper/ZND-04_Local_CI_Regression_MDE_ROC_C17_EN.pdf) (`EN`) · [`paper/ZND-04_CI_Local_Regressao_MDE_ROC_C17_PT-BR.pdf`](paper/ZND-04_CI_Local_Regressao_MDE_ROC_C17_PT-BR.pdf) (`PT-BR`).
- **Prior-Art Anchoring (Bitcoin Block `#980431`):** Independent Bitcoin mainnet timestamping via RegistrarObra in [`proof/registrarobra/`](proof/registrarobra/README.md) (`TX 649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f` — 8-language certificates + `.ots` OpenTimestamps proofs for the `v1.0` prior-art release).

## Methodology Note

*AI-Accelerated Research:* Conception, architecture, experimental hypotheses, engineering decisions, and full accountability belong to the human author (R. Morbeck, Merun Labs). AI coding and editorial assistants were used to accelerate drafting, typesetting, and bilingual editing; all benchmarks, disassembly audits, and verification runs were executed deterministically on real hardware and are independently reproducible with the build scripts above.

## License

Code is released under the **MIT License** (`LICENSE`). Accompanying bilingual preprints (`EN` and `PT-BR`) in `paper/` and on Zenodo are licensed under **CC BY 4.0**.
