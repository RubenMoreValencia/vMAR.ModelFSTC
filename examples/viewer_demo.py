"""Ejemplo con vMAR habilitado. Configure MODELFSTC_LIBRARY y PYTHONPATH."""
import sys
from pathlib import Path
from modelfstc import Model

root = Path(__file__).resolve().parents[1]
with Model(root / "examples" / "lineal.json") as model:
    scenarios = {"Entrada 2": {"U": 2.0}, "Entrada 3": {"U": 3.0}}
    trajectories = {
        name: model.integrate(0., 0.1, 100, inputs=inputs)
        for name, inputs in scenarios.items()
    }
    target = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("visor.html")
    model.export_viewer(target, trajectories, inputs=scenarios)
    print(target.resolve())
