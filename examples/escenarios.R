# Cargar el modulo y bindings/r/modelfstc.R antes de ejecutar.
# Definir base como la ruta absoluta de la carpeta examples.
escenarios <- read.csv(file.path(base, "escenarios.csv"))
modelo <- mf_open(file.path(base, "lineal.json"))
tryCatch({
  for (i in seq_len(nrow(escenarios))) {
    d <- mf_field(modelo, escenarios$V[i], c(0, 0, 0, 0, escenarios$U[i]))
    print(data.frame(escenario = escenarios$escenario[i], derivada = d))
  }
}, finally = mf_close(modelo))
