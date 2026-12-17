# Bitcoin Blockchain Provenance (RegistrarObra)

This directory contains independent prior-art proofs anchored in the **Bitcoin mainnet** via [RegistrarObra](https://registrarobra.com.br) (OpenTimestamps / Merkle root anchoring) for **`ci-regression-gate-c17` (`ZND-04`)**.

> **Version Note (`v1.0` Prior-Art Anchor -> `v1.1` ACM/IEEE/USENIX Edition):** The SHA-256 hashes anchored in Bitcoin Block `#980431` below prove independent prior art for the initial `v1.0` twin preprints and `v1.0.0` source bundle. The repository's `paper/` directory and source code have since been expanded to **`v1.1.0`** with bare-metal Linux dual-silicon measurements, non-parametric inference, Threats to Validity, and ACM/USENIX Artifact Appendix.

## Bitcoin Mainnet Anchor Summary

| Field | Value |
| :--- | :--- |
| **Bitcoin Block** | `#980431` |
| **Block Timestamp** | `2026-12-16 16:11:14 UTC` (`16/12/2026 13:11:14 BRT`) |
| **Block Hash** | `0000000000000000000064c7885363f3b21fab4d062dfe08822c59845a798615` |
| **Bitcoin Transaction (TXID)** | [`649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f`](https://mempool.space/tx/649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f) |
| **Declared Author / Holder** | `R. Morbeck` (`Merun Labs Ltda · CNPJ 42.879.955/0001-00`) |

## Anchored Artifacts (`v1.0.0` Prior Art)

| Artifact | SHA-256 | Certificates | OpenTimestamps Proof |
| :--- | :--- | :--- | :--- |
| `ZND-04_Local_CI_Regression_MDE_ROC_C17_EN.pdf` *(v1.0 EN)* | `b70239bdfc06e4147dee84b447dcf50a6a026764621e3117b86d2e68a359b581` | [`paper-en/`](paper-en/) (8 languages: `pt-BR`, `en`, `es`, `fr`, `it`, `de`, `zh-CN`, `ja`) | [`ots/prova-blockchain-arquivo-10C0EE94.ots`](ots/prova-blockchain-arquivo-10C0EE94.ots) |
| `ZND-04_CI_Local_Regressao_MDE_ROC_C17_PT-BR.pdf` *(v1.0 PT-BR)* | `d323df48e2988f3afc07dfbb795345cd57f8f10a7e2b20b8fe67a68f280b72e3` | [`paper-pt-br/`](paper-pt-br/) (8 languages: `pt-BR`, `en`, `es`, `fr`, `it`, `de`, `zh-CN`, `ja`) | [`ots/prova-blockchain-arquivo-92758359.ots`](ots/prova-blockchain-arquivo-92758359.ots) |
| `ZND-04_ci-regression-gate-c17_v1.0.0.zip` *(v1.0.0 source archive)* | `5f980c8abb248b6339b9ed9e26bb8b59aeae5d63706b1dc35a2c79d9c55280d8` | [`source-v1.0.0/`](source-v1.0.0/) (`en`) | [`ots/prova-blockchain-arquivo-AC0144E9.ots`](ots/prova-blockchain-arquivo-AC0144E9.ots) |

## Independent Verification (Zero Third-Party Trust Required)

### 1. Verify Online
- **Bitcoin Explorer (TX):** https://mempool.space/tx/649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f
- **Bitcoin Explorer (Block):** https://mempool.space/block/0000000000000000000064c7885363f3b21fab4d062dfe08822c59845a798615
- **RegistrarObra Public Portal:**
  - Paper EN: https://registrarobra.com.br/verificar?hash=b70239bdfc06e4147dee84b447dcf50a6a026764621e3117b86d2e68a359b581
  - Paper PT-BR: https://registrarobra.com.br/verificar?hash=d323df48e2988f3afc07dfbb795345cd57f8f10a7e2b20b8fe67a68f280b72e3
  - Source `v1.0.0`: https://registrarobra.com.br/verificar?hash=5f980c8abb248b6339b9ed9e26bb8b59aeae5d63706b1dc35a2c79d9c55280d8

### 2. Verify Independently via OpenTimestamps (`ots`)
```bash
# Requires opentimestamps-client (`pip install opentimestamps-client`)
ots verify proof/registrarobra/ots/prova-blockchain-arquivo-10C0EE94.ots -f /tmp/v10_anchored.pdf  # extract v1.0 via: git show 2f6d3ac:paper/ZND-04_Local_CI_Regression_MDE_ROC_C17_EN.pdf
ots verify proof/registrarobra/ots/prova-blockchain-arquivo-92758359.ots -f /tmp/v10_anchored.pdf  # extract v1.0 via: git show 2f6d3ac:paper/ZND-04_CI_Local_Regressao_MDE_ROC_C17_PT-BR.pdf
```

> **Version Provenance Note (`v1.0` Anchor vs. `v1.2` PDFs):** The SHA-256 digests and OpenTimestamps (`.ots`) proofs in this directory anchor the **initial `v1.0` release** prior to subsequent `v1.1`/`v1.2` academic revisions. To verify the `.ots` proofs against the exact anchored `v1.0` bytes, extract the `v1.0` file via `git show 2f6d3ac:paper/<file>.pdf > /tmp/v10.pdf` (when present in repository history) or use the original `v1.0` Zenodo archival zip rather than passing the revised `v1.2` PDF in `paper/`.
