"""Ejecutar desde la raíz con MODELFSTC_LIBRARY y PYTHONPATH configurados."""
from modelfstc import Model

with Model("examples/lineal.json") as model:
    model.set_input("U", 0)
    events = [
        {"time": 0.5, "kind": "input_set", "id": "U", "value": 2},
        {"time": 1.0, "kind": "stock_add", "id": "V", "value": 3},
    ]
    for time, state in model.integrate_events([i / 10 for i in range(21)], events):
        print(f"t={time:.1f}  V={state[0]:.6f}")
