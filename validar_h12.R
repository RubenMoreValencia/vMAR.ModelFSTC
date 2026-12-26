# Validacion local. No ejecuta Git ni publica repositorios.
marcos <- sys.frames()
archivos <- unlist(lapply(marcos, function(m) if (!is.null(m$ofile)) as.character(m$ofile)[1L] else NULL),
                   use.names = FALSE)
candidatos <- c(if (length(archivos)) dirname(tail(archivos, 1L)) else character(),
                file.path(getwd(), "FSTC-H12_Candidato"), getwd())
validos <- candidatos[vapply(candidatos, function(p) {
  f <- file.path(p, "CMakeLists.txt")
  file.exists(f) && any(grepl("project\\(vmar_modelfstc", readLines(f, warn = FALSE)))
}, logical(1))]
if (!length(validos)) stop("No se encontro H12.")
proyecto <- normalizePath(validos[1L])
for (cmd in c("cmake", "ctest", "python3")) if (!nzchar(Sys.which(cmd))) stop("Falta ", cmd, " en PATH.")
evidencia <- file.path(proyecto, "evidence", "H12", paste0("R_", format(Sys.time(), "%Y%m%dT%H%M%S"), "_", Sys.getpid()))
dir.create(evidencia, recursive = TRUE, showWarnings = FALSE)
ejecutar <- function(cmd, args, nombre) {
  salida <- system2(cmd, args, stdout = TRUE, stderr = TRUE)
  cat(paste(salida, collapse = "\n"), "\n")
  writeLines(salida, file.path(evidencia, paste0(nombre, ".log")))
  estado <- attr(salida, "status")
  if (!is.null(estado) && estado != 0L) stop(cmd, " termino con codigo ", estado)
}
q <- function(x) shQuote(x)
vmar <- Sys.getenv("VMAR_PREFIX", "")
fuente <- Sys.getenv("VMAR_SOURCE", file.path(proyecto, "..", "..", "vMAR"))
eqfuente <- Sys.getenv("VMAR_EQUDIF_SOURCE", file.path(proyecto, "..", "..", "vMAR.EQUDIF"))
usar_eq <- Sys.getenv("MF_SKIP_EQUDIF", "") != "1" && file.exists(file.path(eqfuente, "CMakeLists.txt"))
if (!nzchar(vmar) && !file.exists(file.path(fuente, "CMakeLists.txt"))) stop("Configure VMAR_SOURCE o VMAR_PREFIX.")
if (!usar_eq) cat("EQUDIF opcional no habilitado.\n")
ejecutar("python3", c(q(file.path(proyecto, "scripts", "auditar_h12.py")),
  "--project", q(proyecto), "--verify-only"), "source_hash")
for (perfil in c("release", "san")) {
  flags <- if (perfil == "release") "-DCMAKE_BUILD_TYPE=Release" else
    c("-DCMAKE_BUILD_TYPE=Debug", q("-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer"),
      q("-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined"),
      q("-DCMAKE_SHARED_LINKER_FLAGS=-fsanitize=address,undefined"))
  if (nzchar(vmar)) {
    pv <- normalizePath(vmar, mustWork = TRUE)
  } else {
    pv <- file.path(proyecto, paste0("build-vmar-prefix-", perfil))
    bv <- file.path(proyecto, paste0("build-vmar-provider-", perfil))
    ejecutar("cmake", c("-S", q(normalizePath(fuente)), "-B", q(bv),
      paste0("-DCMAKE_INSTALL_PREFIX=", q(pv)), "-DCMAKE_POSITION_INDEPENDENT_CODE=ON",
      "-DVMAR_BUILD_TESTS=OFF", flags), paste0(perfil, "_vmar_config"))
    ejecutar("cmake", c("--build", q(bv)), paste0(perfil, "_vmar_build"))
    ejecutar("cmake", c("--install", q(bv)), paste0(perfil, "_vmar_install"))
  }
  prefijos <- pv
  if (usar_eq) {
    pe <- file.path(proyecto, paste0("build-equdif-prefix-", perfil))
    be <- file.path(proyecto, paste0("build-equdif-provider-", perfil))
    ejecutar("cmake", c("-S", q(normalizePath(eqfuente)), "-B", q(be),
      paste0("-DCMAKE_INSTALL_PREFIX=", q(pe)), "-DCMAKE_POSITION_INDEPENDENT_CODE=ON",
      "-DVMAR_EQUDIF_BUILD_SHARED=OFF", flags), paste0(perfil, "_equdif_config"))
    ejecutar("cmake", c("--build", q(be), "--target", "vmar_equdif"), paste0(perfil, "_equdif_build"))
    ejecutar("cmake", c("--install", q(be)), paste0(perfil, "_equdif_install"))
    prefijos <- paste(pv, pe, sep = ";")
  }
  build <- file.path(proyecto, paste0("build-h12-", perfil))
  extra <- if (perfil == "san") "-DMF_SANITIZE=ON" else "-DMF_SANITIZE=OFF"
  ejecutar("cmake", c("-S", q(proyecto), "-B", q(build),
    paste0("-DCMAKE_PREFIX_PATH=", q(prefijos)), "-DBUILD_SHARED_LIBS=ON", "-DMF_WITH_VMAR=ON",
    "-DMF_WITH_R=ON", "-DMF_WITH_PYTHON=ON", paste0("-DR_EXECUTABLE=", q(file.path(R.home("bin"), "R"))),
    paste0("-DRSCRIPT_EXECUTABLE=", q(file.path(R.home("bin"), "Rscript"))),
    paste0("-DMF_WITH_EQUDIF=", if (usar_eq) "ON" else "OFF"), extra, flags), paste0(perfil, "_config"))
  ejecutar("cmake", c("--build", q(build)), paste0(perfil, "_build"))
  ejecutar("ctest", c("--test-dir", q(build), "--output-on-failure"), paste0(perfil, "_ctest"))
  if (perfil == "release") {
    instalacion <- file.path(proyecto, "build-h12-install")
    ejecutar("cmake", c("--install", q(build), "--prefix", q(instalacion)), "release_install")
    consumidor <- file.path(proyecto, "build-h12-consumer")
    ejecutar("cmake", c("-S", q(file.path(proyecto, "consumers", "c")), "-B", q(consumidor),
      paste0("-DCMAKE_PREFIX_PATH=", q(paste(instalacion, prefijos, sep = ";")))), "consumer_config")
    ejecutar("cmake", c("--build", q(consumidor)), "consumer_build")
    ejecutar(file.path(consumidor, "consumer"), q(file.path(proyecto, "examples", "lineal.json")), "consumer_run")
  }
}
ejecutar("python3", c(q(file.path(proyecto, "scripts", "auditar_h12.py")),
  "--project", q(proyecto), "--evidence", q(evidencia),
  "--vmar-source", q(if (nzchar(vmar)) "" else normalizePath(fuente)),
  "--equdif-source", q(if (usar_eq) normalizePath(eqfuente) else ""),
  "--equdif", if (usar_eq) "true" else "false"), "closure")
cat("\n=== FSTC-H12 RELEASE + SAN PASS ===\nEQUDIF habilitado:", usar_eq, "\nEvidencia:", evidencia, "\n")
