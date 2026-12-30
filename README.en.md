# vMAR.ModelFSTC · H12

C23 library for constructing Forrester stock-and-flow models and causal graphs from declared system equations. It supports balances, auxiliaries, constants, external inputs and finite-stage delays. JSON interchange and an experimental XMILE subset are available.


## ART01 experimental case — Hospital saturation control and audit

The [Python notebook](examples/notebooks/ART01_Control_Optimo/art01_control_optimo_determinista_auditoria_homeostatica.ipynb) presents an illustrative hospital dynamics model inspired by Piura. It compares E0 without control, E1 with a reactive threshold policy, and E2 with a parameterized, numerically optimized policy.

The JSON model declares stocks, flows, inputs and auxiliaries. ModelFSTC compiles the model and exports diagrams. vMAR performs RK4 integration. The notebook calls vMAR.Opt through ctypes for bounded optimization with finite-difference gradients, and vMAR.HomeoFSTC and vMAR.EntroFSTC for viability and entropy indicators. It includes a Sobol-style sensitivity analysis, LaTeX tables, figures and Forrester and causal diagrams.

### Running on Kaggle

1. Create a Python notebook and enable Internet access to clone the public repositories.
2. Open the linked notebook and run the cells in order. The first cell deletes the vmar_build and vmar_install folders under /kaggle/working before rebuilding the libraries.
3. Requirements include Git, CMake, a C23/C2x compiler, Expat, Graphviz (dot), NumPy, pandas and Matplotlib. Native libraries and bindings must be compatible. Check build output and versions.
4. The notebook writes modelo_hospital.json and diagram sources to salida_fstc/. The paquete_manuscrito_piura.zip archive collects the requested figures and tables under /kaggle/working.

### Experimental scope

Parameters and scenarios are illustrative. The numerical solution depends on parameterization, bounds and the optimizer stopping criterion. Review termination status and check indicator units and sampling intervals. Sensitivity analysis is exploratory. Independent validation is required before clinical or real-world planning use.

The notebook clones default branches. For strict reproducibility, record and pin provider commits and verify API compatibility. Full execution on Kaggle remains to be verified in the user's environment.

## Local validation

Requires CMake 3.21+, CTest, a C23/C2x compiler, Expat, Python 3 and R. The full validation uses vMAR 0.2.0 and optionally vMAR.EQUDIF 0.5.0. Set VMAR_SOURCE, VMAR_PREFIX and VMAR_EQUDIF_SOURCE as needed. Set MF_SKIP_EQUDIF=1 to omit the optional adapter.

Run source("validar_h12.R") from R in the source directory. The validator builds Release and sanitizer profiles, tests installed C and language consumers, audits the evidence and creates a separate local distribution. Normal R and Python interpreters are tested in Release only.

See docs/CIERRE_H12.md and docs/API_ABI.en.md. The scientific bank uses synthetic cases and analytical references. Empirical validation and full XMILE interoperability remain open. The owner controls publication and licensing.

## 0.2.0 candidate

Adds real-valued mathematical functions, contextual import diagnostics, entity lookup, vMAR integration and semantic DOT/Mermaid export. See docs/PLAN_FSTC_02.md, docs/CONTRATO_FSTC_02.md and docs/VALIDACION_FSTC_02.md. The owner controls release approval and publication.

