# Ejecutar en RStudio desde la raíz H00_H08.
run_checked <- function(command, args) {
  status <- system2(command, args)
  if (status != 0L) stop("Falló ", command, " con código ", status)
}
root <- normalizePath(".", mustWork = TRUE)
stopifnot(file.exists(file.path(root, "include", "vmar_modelfstc", "viewer.h")))
cmake <- Sys.which("cmake")
ctest <- Sys.which("ctest")
if (!nzchar(cmake) || !nzchar(ctest) || !nzchar(Sys.which("Rscript")))
  stop("Se requieren cmake, ctest y Rscript en PATH.")
if (!nzchar(Sys.which("python3"))) stop("Se requiere python3 en PATH.")
# CMAKE_PREFIX_PATH debe localizar vMAR 0.2.0 instalado.
for (mode in c("release", "san")) {
  build <- file.path(root, paste0("build-fstc03-h08-", mode))
  run_checked(cmake, c("-S", shQuote(root), "-B", shQuote(build),
    paste0("-DCMAKE_BUILD_TYPE=", if (mode == "release") "Release" else "Debug"),
    paste0("-DMF_SANITIZE=", if (mode == "san") "ON" else "OFF"),
    "-DBUILD_SHARED_LIBS=ON", "-DBUILD_TESTING=ON", "-DMF_WITH_VMAR=ON",
    paste0("-DMF_WITH_R=", if (mode == "release") "ON" else "OFF"),
    paste0("-DMF_WITH_PYTHON=", if (mode == "release") "ON" else "OFF")))
  run_checked(cmake, c("--build", shQuote(build), "--parallel", "4"))
  run_checked(ctest, c("--test-dir", shQuote(build), "--output-on-failure"))
}
prefix <- file.path(root, "build-fstc03-h08-install")
run_checked(cmake, c("--install", shQuote(file.path(root, "build-fstc03-h08-release")),
                     "--prefix", shQuote(prefix)))
consumer <- file.path(root, "build-fstc03-h08-consumer")
prefixes <- paste(c(prefix, Sys.getenv("CMAKE_PREFIX_PATH")), collapse = ";")
run_checked(cmake, c("-S", shQuote(file.path(root, "consumers", "c")),
                     "-B", shQuote(consumer), shQuote(paste0("-DCMAKE_PREFIX_PATH=", prefixes))))
run_checked(cmake, c("--build", shQuote(consumer), "--parallel", "4"))
run_checked(file.path(consumer, "consumer"), shQuote(file.path(root, "examples", "lineal.json")))
cat("=== H08 RELEASE + SAN + CONSUMIDOR PASS ===\n")
