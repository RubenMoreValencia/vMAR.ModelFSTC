# Integración real con vMAR local o prefijo instalado. No ejecuta Git.
marcos <- sys.frames()
archivos <- unlist(lapply(marcos, function(marco) {
  if (!is.null(marco$ofile)) as.character(marco$ofile)[1L] else NULL
}), use.names = FALSE)
candidatos <- c(
  if (length(archivos)) dirname(tail(archivos, 1L)) else character(),
  file.path(getwd(), "FSTC-H09_Candidato"), getwd()
)
es_proyecto <- function(ruta) {
  archivo <- file.path(ruta, "CMakeLists.txt")
  file.exists(archivo) && any(grepl("project\\(vmar_modelfstc", readLines(archivo, warn = FALSE)))
}
validos <- candidatos[vapply(candidatos, es_proyecto, logical(1))]
if (!length(validos)) stop("No se encontró el proyecto H09.")
proyecto <- normalizePath(validos[1L], mustWork = TRUE)
if (!nzchar(Sys.which("cmake")) || !nzchar(Sys.which("ctest"))) stop("Faltan cmake o ctest en PATH.")
evidencia <- file.path(proyecto, "evidence", "H09",
                       paste0("R_", format(Sys.time(), "%Y%m%dT%H%M%S"), "_", Sys.getpid()))
dir.create(evidencia, recursive = TRUE, showWarnings = FALSE)
ejecutar <- function(comando, args, nombre) {
  salida <- system2(comando, args, stdout = TRUE, stderr = TRUE)
  cat(paste(salida, collapse = "\n"), "\n")
  writeLines(salida, file.path(evidencia, paste0(nombre, ".log")))
  estado <- attr(salida, "status")
  if (!is.null(estado) && estado != 0L) stop(comando, " terminó con código ", estado)
}
prefijo <- Sys.getenv("VMAR_PREFIX", "")
fuente <- Sys.getenv("VMAR_SOURCE", file.path(proyecto, "..", "..", "vMAR"))
if (!nzchar(prefijo) && !file.exists(file.path(fuente, "CMakeLists.txt")))
  stop("Configure VMAR_PREFIX o VMAR_SOURCE con su proveedor local.")
for (perfil in c("release", "san")) {
  if (nzchar(prefijo)) {
    destino <- normalizePath(prefijo, mustWork = TRUE)
  } else {
    destino <- file.path(proyecto, paste0("build-vmar-prefix-", perfil))
    build_proveedor <- file.path(proyecto, paste0("build-vmar-provider-", perfil))
    opciones <- c("-DCMAKE_BUILD_TYPE=Release", "-DVMAR_BUILD_TESTS=OFF")
    if (perfil == "san") opciones <- c(opciones, "-DCMAKE_BUILD_TYPE=Debug",
      shQuote("-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer"),
      shQuote("-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined"))
    ejecutar("cmake", c("-S", shQuote(normalizePath(fuente)), "-B", shQuote(build_proveedor),
      paste0("-DCMAKE_INSTALL_PREFIX=", shQuote(destino)), opciones), paste0(perfil, "_vmar_config"))
    ejecutar("cmake", c("--build", shQuote(build_proveedor)), paste0(perfil, "_vmar_build"))
    ejecutar("cmake", c("--install", shQuote(build_proveedor)), paste0(perfil, "_vmar_install"))
  }
  build <- file.path(proyecto, paste0("build-h09-", perfil))
  opciones <- if (perfil == "release") "-DCMAKE_BUILD_TYPE=Release" else
    c("-DCMAKE_BUILD_TYPE=Debug", "-DMF_SANITIZE=ON")
  ejecutar("cmake", c("-S", shQuote(proyecto), "-B", shQuote(build), "-DMF_WITH_VMAR=ON",
    paste0("-DCMAKE_PREFIX_PATH=", shQuote(destino)), opciones), paste0(perfil, "_config"))
  ejecutar("cmake", c("--build", shQuote(build)), paste0(perfil, "_build"))
  ejecutar("ctest", c("--test-dir", shQuote(build), "--output-on-failure"), paste0(perfil, "_ctest"))
}
cat("\n=== FSTC-H09 RELEASE + SAN PASS ===\nEvidencia:", evidencia, "\n")
