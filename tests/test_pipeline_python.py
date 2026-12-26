import math
import sys
from modelfstc import Model

with Model(sys.argv[1]) as m:
    result = m.integrate_pipeline([0, 1, 2], "V", "U", 1., 0., 0.01)
    assert abs(result[1][1][0] - 10 * math.exp(-0.2)) < 1e-8
    exact = 10 * math.exp(-0.4) + 10 * math.exp(-0.2)
    assert abs(result[2][1][0] - exact) < 1e-5
