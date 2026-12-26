import json
import sys
import tempfile
from pathlib import Path
from modelfstc import Model

with Model(sys.argv[1]) as model, tempfile.TemporaryDirectory() as directory:
    x = model.initial()
    path = Path(directory) / "viewer.html"
    model.export_viewer(path, {"Base": [(0., x), (1., x)], "Otro": [(0., x)]})
    text = path.read_text(encoding="utf8")
    data = json.loads(text.split("const data=", 1)[1].split(";\n", 1)[0])
    assert len(data["entities"]) == model.entities
    assert len(data["series"]) == 2
    assert data["series"][0]["values"][0] == model.values(x)
    try:
        model.export_viewer(path, {"Invalido": [(1., x), (0., x)]})
    except RuntimeError:
        pass
    else:
        raise AssertionError("Se aceptó tiempo decreciente")
