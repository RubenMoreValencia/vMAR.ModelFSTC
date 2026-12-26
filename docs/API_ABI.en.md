# API and ABI

The C API is declared in include/vmar_modelfstc. model.h provides construction, compilation and balances. causal.h exposes graphs and cycles. delay.h defines states and the dynamic field. export.h, import.h and xmile.h cover interchange. session.h provides an opaque consumer session. The vMAR and EQUDIF adapters require their build options.

Release created objects using their corresponding destroy or close function. Query pointers are borrowed. Output buffers belong to the caller and capacities are measured in elements. A session owns a compiled copy.

Version 0.1.0 has an experimental 0.x ABI. Binary compatibility across revisions is not guaranteed. R and Python use sessions in the shared library. The EQUDIF adapter compares linear fields at supplied points. XMILE covers an experimental subset.
