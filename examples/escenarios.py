import csv
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "bindings" / "python"))
from modelfstc import Model

base = Path(__file__).resolve().parent
with Model(base / "lineal.json") as model, (base / "escenarios.csv").open(newline="") as f:
    for row in csv.DictReader(f):
        dx = model.field([float(row["V"])], [0, 0, 0, 0, float(row["U"])])
        print(row["escenario"], dx[0])
