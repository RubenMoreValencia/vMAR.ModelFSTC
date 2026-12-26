from pathlib import Path
from tempfile import TemporaryDirectory
from modelfstc import Model
import sys

root = Path(sys.argv[1])
with Model(root / "examples/friberg_entrada.json") as model:
    assert model.states == 5
    model.set_input("Edrug", lambda t: 0.2 * (1 if 0 <= t < 1 else 0))
    coarse = model.integrate(0, 0.01, 200)
    fine = model.integrate(0, 0.005, 400)
    assert coarse[-1][1][4] < 6
    assert max(abs(a-b) for a,b in zip(coarse[-1][1], fine[-1][1])) < 0.02
    with TemporaryDirectory() as tmp:
        for kind in ("forrester", "causal"):
            for fmt in ("dot", "mmd"):
                path = Path(tmp) / f"{kind}.{fmt}"
                model.visual(path, kind, fmt, coarse[-1][1], coarse[-1][0])
                assert path.stat().st_size > 100
with Model(root / "cases/scientific/friberg_5.json") as model:
    with model.with_parameters(Gamma=0.85) as other:
        assert other.values()[other.entity_index("Gamma")] == 0.85
        assert model.values()[model.entity_index("Gamma")] == 0.5
