# Cargar antes el módulo modelfstc_r con dyn.load().
mf_open <- function(path) .Call("mf_r_open", normalizePath(path, mustWork = TRUE), PACKAGE = "modelfstc_r")
mf_close <- function(model) invisible(.Call("mf_r_close", model, PACKAGE = "modelfstc_r"))
mf_shape <- function(model) .Call("mf_r_shape", model, PACKAGE = "modelfstc_r")
mf_initial <- function(model) .Call("mf_r_initial", model, PACKAGE = "modelfstc_r")
mf_field <- function(model, state, external) {
  .Call("mf_r_field", model, as.double(state), as.double(external), PACKAGE = "modelfstc_r")
}
