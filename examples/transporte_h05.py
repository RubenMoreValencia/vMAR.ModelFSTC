"""Ejecutar con vMAR habilitado y bindings Python configurados."""
from modelfstc import Model
with Model("examples/lineal.json") as model:
    for time, state in model.integrate_pipeline(
            [i / 10 for i in range(31)], "V", "U", 1., 0., 0.02):
        print(f"t={time:.1f} V={state[0]:.6f}")
