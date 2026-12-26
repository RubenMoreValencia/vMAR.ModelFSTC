import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "bindings" / "python"))
from modelfstc import Model

with Model(sys.argv[1]) as model:
    assert (model.states, model.entities) == (1, 5)
    assert model.initial() == [10.0]
    assert abs(model.field([10], [0, 0, 0, 0, 3])[0] - 1) < 1e-12
    try:
        model.field([], [])
    except ValueError:
        pass
    else:
        raise AssertionError("Debe rechazar dimensiones incorrectas")
try:
    model.initial()
except RuntimeError:
    pass
else:
    raise AssertionError("Debe rechazar una sesion cerrada")
