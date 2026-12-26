# Ejecutar con source desde RStudio. Localiza el proyecto desde el script.
marcos <- sys.frames()
archivos <- unlist(lapply(marcos, function(marco) {
  if (!is.null(marco$ofile)) as.character(marco$ofile)[1L] else NULL
}), use.names = FALSE)
candidatos <- c(
  if (length(archivos)) dirname(tail(archivos, 1L)) else character(),
  file.path(getwd(), "FSTC-H06_Candidato"), getwd()
)
es_proyecto <- function(ruta) {
  archivo <- file.path(ruta, "CMakeLists.txt")
  file.exists(archivo) && any(grepl("project\\(vmar_modelfstc", readLines(archivo, warn = FALSE)))
}
validos <- candidatos[vapply(candidatos, es_proyecto, logical(1))]
if (!length(validos)) stop("No se encontró el proyecto FSTC-H06.")
proyecto <- normalizePath(validos[1L], mustWork = TRUE)
if (!nzchar(Sys.which("cmake")) || !nzchar(Sys.which("ctest")))
  stop("cmake y ctest deben estar disponibles en PATH de RStudio.")
evidencia <- file.path(proyecto, "evidence", "H06",
                       paste0("R_", format(Sys.time(), "%Y%m%dT%H%M%S"), "_", Sys.getpid()))
dir.create(evidencia, recursive = TRUE, showWarnings = FALSE)
ejecutar <- function(comando, args, nombre) {
  salida <- system2(comando, args, stdout = TRUE, stderr = TRUE)
  cat(paste(salida, collapse = "\n"), "\n")
  writeLines(salida, file.path(evidencia, paste0(nombre, ".log")))
  estado <- attr(salida, "status")
  if (!is.null(estado) && estado != 0L) stop(comando, " terminó con código ", estado)
}
for (perfil in c("release", "san")) {
  build <- file.path(proyecto, paste0("build-h06-", perfil))
  opciones <- if (perfil == "release") "-DCMAKE_BUILD_TYPE=Release" else
    c("-DCMAKE_BUILD_TYPE=Debug", "-DMF_SANITIZE=ON")
  ejecutar("cmake", c("-S", shQuote(proyecto), "-B", shQuote(build), opciones),
           paste0(perfil, "_config"))
  ejecutar("cmake", c("--build", shQuote(build)), paste0(perfil, "_build"))
  ejecutar("ctest", c("--test-dir", shQuote(build), "--output-on-failure"),
           paste0(perfil, "_ctest"))
}
cat("\n=== FSTC-H06 RELEASE + SAN PASS ===\nEvidencia:", evidencia, "\n")
