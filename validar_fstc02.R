# Ejecutar desde la raíz del proyecto con source("validar_fstc02.R").
root <- normalizePath(getwd(), mustWork = TRUE)
stopifnot(file.exists(file.path(root, "CMakeLists.txt")))
vmar <- Sys.getenv("VMAR_SOURCE", unset = file.path(dirname(root), "vMAR"))
num <- Sys.getenv("NUMALG_SOURCE", unset = file.path(dirname(root), "vMAR.NumAlg"))
stopifnot(file.exists(file.path(vmar, "CMakeLists.txt")),
          file.exists(file.path(num, "CMakeLists.txt")))
base <- file.path(root, "build-fstc02-r")
dir.create(base, recursive = TRUE, showWarnings = FALSE)
base <- normalizePath(base)
prefix <- file.path(base, "prefix")
q <- function(x) shQuote(x)
run <- function(command, args) {
  status <- system2(command, args)
  if (!identical(as.integer(status), 0L))
    stop(command, " terminó con código ", status)
}
run("cmake", c("-S", q(normalizePath(vmar)), "-B", q(file.path(base, "vmar")),
               "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_POSITION_INDEPENDENT_CODE=ON",
               "-DBUILD_TESTING=OFF", paste0("-DCMAKE_INSTALL_PREFIX=", q(prefix))))
run("cmake", c("--build", q(file.path(base, "vmar")), "--config", "Release"))
run("cmake", c("--install", q(file.path(base, "vmar")), "--config", "Release"))
run("cmake", c("-S", q(normalizePath(num)), "-B", q(file.path(base, "num")),
               "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_TESTING=OFF",
               paste0("-DCMAKE_INSTALL_PREFIX=", q(prefix))))
run("cmake", c("--build", q(file.path(base, "num")), "--config", "Release"))
run("cmake", c("--install", q(file.path(base, "num")), "--config", "Release"))
for (profile in c("release", "san")) {
  build <- file.path(base, profile)
  san <- identical(profile, "san")
  run("cmake", c("-S", q(root), "-B", q(build),
                 paste0("-DCMAKE_PREFIX_PATH=", q(prefix)),
                 "-DCMAKE_BUILD_TYPE=Release", "-DMF_WITH_VMAR=ON",
                 "-DMF_WITH_NUMALG=ON", "-DMF_WITH_PYTHON=ON",
                 if (san) "-DMF_WITH_R=OFF" else "-DMF_WITH_R=ON",
                 if (san) "-DMF_SANITIZE=ON" else "-DMF_SANITIZE=OFF"))
  run("cmake", c("--build", q(build), "--config", "Release"))
  run("ctest", c("--test-dir", q(build), "-C", "Release", "--output-on-failure"))
}
cat("\n=== FSTC-02 RELEASE + SAN PASS ===\n")
