# vMAR.ModelFSTC · H12

C23 library for constructing Forrester stock-and-flow models and causal graphs from declared system equations. It supports balances, auxiliaries, constants, external inputs and finite-stage delays. JSON interchange and an experimental XMILE subset are available.

## Local validation

Requires CMake 3.21+, CTest, a C23/C2x compiler, Expat, Python 3 and R. The full validation uses vMAR 0.2.0 and optionally vMAR.EQUDIF 0.5.0. Set VMAR_SOURCE, VMAR_PREFIX and VMAR_EQUDIF_SOURCE as needed. Set MF_SKIP_EQUDIF=1 to omit the optional adapter.

Run source("validar_h12.R") from R in the source directory. The validator builds Release and sanitizer profiles, tests installed C and language consumers, audits the evidence and creates a separate local distribution. Normal R and Python interpreters are tested in Release only.

See docs/CIERRE_H12.md and docs/API_ABI.en.md. The scientific bank uses synthetic cases and analytical references. Empirical validation and full XMILE interoperability remain open. The owner controls publication and licensing.

## 0.2.0 candidate

Adds real-valued mathematical functions, contextual import diagnostics, entity lookup, vMAR integration and semantic DOT/Mermaid export. See docs/PLAN_FSTC_02.md, docs/CONTRATO_FSTC_02.md and docs/VALIDACION_FSTC_02.md. The owner controls release approval and publication.
