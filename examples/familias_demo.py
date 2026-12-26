"""Ejecutar con MODELFSTC_LIBRARY y PYTHONPATH configurados."""
from pathlib import Path
from math import exp
from modelfstc import Model

root = Path(__file__).resolve().parents[1]
with Model(root / "examples" / "familias_h02.json") as m:
    trajectory = m.integrate(0., 0.1, 10)
    print("Estados", m.states, "Entidades", m.entities)
    print("Inventarios finales", trajectory[-1][1])
    assert m.states == 4
    assert all(abs(x - 100 * exp(-.1)) < 1e-5 for x in trajectory[-1][1])
    m.export_viewer(root / "visor_h02.html", {"Familias": trajectory})
