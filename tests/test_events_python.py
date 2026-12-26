import math
import sys
from modelfstc import Model

with Model(sys.argv[1]) as m:
    m.set_input("U", 0)
    times = [i / 10 for i in range(11)]
    events = [{"time": 0.5, "kind": "input_set", "id": "U", "value": 2},
              {"time": 1., "kind": "stock_add", "id": "V", "value": 3}]
    result = m.integrate_events(times, events)
    expected = 10 * math.exp(-0.2) + 10 * (1 - math.exp(-0.1)) + 3
    assert abs(result[-1][1][0] - expected) < 1e-8
    try:
        m.integrate_events(times, list(reversed(events)))
    except RuntimeError:
        pass
    else:
        raise AssertionError("Se aceptaron eventos desordenados")
