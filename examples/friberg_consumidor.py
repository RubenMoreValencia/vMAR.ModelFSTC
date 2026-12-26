"""Ejemplo de consumidor. Requiere biblioteca compilada con MF_WITH_VMAR=ON."""
from pathlib import Path
from modelfstc import Model

root = Path(__file__).resolve().parents[1]
out = Path("salida_friberg")
out.mkdir(exist_ok=True)
with Model(root / "examples/friberg_entrada.json") as model:
    # Señal sintética, evaluada en los instantes internos del integrador.
    model.set_input("Edrug", lambda t: 0.4 if 0 <= t < 2 else 0.0)
    for gamma in (0.5, 0.85):
        with model.with_parameters(Gamma=gamma) as scenario:
            trajectory = scenario.integrate(0.0, 0.01, 4000, method="rk4")
            time, state = trajectory[1300]
            for kind in ("forrester", "causal"):
                for fmt in ("dot", "mmd"):
                    scenario.visual(out / f"{gamma}_{kind}.{fmt}", kind, fmt,
                                    state=state, time=time)
            print("Gamma", gamma, "Circ día 13", state[4])
