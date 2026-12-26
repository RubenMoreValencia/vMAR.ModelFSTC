# Ejecutar desde RStudio en la raíz del proyecto.
# Configure CMAKE_PREFIX_PATH para activar proveedores instalados.
run_checked <- function(command, args) {
  status <- system2(command, args)
  if (status != 0L) stop("Falló ", command, " con código ", status)
}
cmake <- Sys.which("cmake")
ctest <- Sys.which("ctest")
if (!nzchar(cmake) || !nzchar(ctest)) stop("Se requieren cmake y ctest")
root <- normalizePath(".", mustWork = TRUE)
if (!file.exists(file.path(root, "include", "vmar_modelfstc", "pipeline.h")))
  stop("Ejecute desde la raíz de vMAR.ModelFSTC 0.3 H00 H05")
prefix <- Sys.getenv("CMAKE_PREFIX_PATH")
with_vmar <- if (identical(Sys.getenv("MF03_WITH_VMAR"), "ON")) "ON" else "OFF"
for (mode in c("release", "san")) {
  build <- file.path(root, paste0("build-fstc03-", mode))
  args <- c("-S", shQuote(root), "-B", shQuote(build),
            paste0("-DCMAKE_BUILD_TYPE=", if (mode == "release") "Release" else "Debug"),
            paste0("-DMF_SANITIZE=", if (mode == "san") "ON" else "OFF"),
            paste0("-DMF_WITH_VMAR=", with_vmar),
            paste0("-DMF_WITH_PYTHON=", if (mode == "release") "ON" else "OFF"))
  run_checked(cmake, args)
  run_checked(cmake, c("--build", shQuote(build), "--parallel", "4"))
  run_checked(ctest, c("--test-dir", shQuote(build), "--output-on-failure"))
}
cat("Release y SAN completados. Revise la plataforma antes del cierre.\n")
