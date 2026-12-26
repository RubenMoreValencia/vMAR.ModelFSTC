"""Consumidor ctypes de vMAR.ModelFSTC. La integración requiere MF_WITH_VMAR."""
import ctypes as C
import json
import os
import tempfile
from pathlib import Path

D, Z, I, P = C.c_double, C.c_size_t, C.c_int, C.c_void_p
PD = C.POINTER(D)
PZ = C.POINTER(Z)

class ErrorInfo(C.Structure):
    _fields_ = [("status", I), ("line", Z), ("column", Z), ("offset", Z),
                ("entity_id", C.c_char * 128), ("field", C.c_char * 64),
                ("message", C.c_char * 256)]

class Entity(C.Structure):
    _fields_ = [("id", C.c_char_p), ("label", C.c_char_p), ("unit_id", C.c_char_p),
                ("source", C.c_char_p), ("kind", I)]

class Event(C.Structure):
    _fields_ = [("time", D), ("kind", I), ("id", C.c_char_p), ("value", D)]

class VisualOptions(C.Structure):
    _fields_ = [(x, I) for x in ("show_values", "show_units", "show_signs",
                                 "show_legend", "compact")]

External = C.CFUNCTYPE(I, D, PD, Z, P)

class Model:
    def __init__(self, path, library=None):
        self.path = Path(path).resolve()
        self.library = library or os.environ.get("MODELFSTC_LIBRARY")
        if not self.library:
            raise ValueError("Configure MODELFSTC_LIBRARY")
        self._lib = C.CDLL(os.fspath(self.library))
        self._ptr = P()
        self._inputs = {}
        self._temporary = None
        L = self._lib
        signatures = {
            "mf_session_open_ex": ([C.c_char_p, C.POINTER(P), C.POINTER(ErrorInfo)], I),
            "mf_session_close": ([P], None),
            "mf_session_shape": ([P, PZ, PZ], I),
            "mf_session_initial": ([P, PD, Z], I),
            "mf_session_field": ([P, PD, Z, PD, Z, PD, Z], I),
            "mf_session_entity_index": ([P, C.c_char_p, PZ], I),
            "mf_session_compiled": ([P], P),
            "mf_compiled_entity_at": ([P, Z], C.POINTER(Entity)),
            "mf_dynamic_values": ([P, PD, Z, PD, Z, PD, Z], I),
            "mf_status_name": ([I], C.c_char_p),
            "mf_causal_graph_create": ([P, PD, Z, D, D, C.POINTER(P)], I),
            "mf_causal_graph_destroy": ([P], None),
            "mf_visual_write_path": ([P, P, I, C.POINTER(VisualOptions), PD, Z, C.c_char_p], I),
        }
        for name, (args, result) in signatures.items():
            fn = getattr(L, name)
            fn.argtypes, fn.restype = args, result
        error = ErrorInfo()
        status = L.mf_session_open_ex(os.fsencode(self.path), C.byref(self._ptr), C.byref(error))
        if status:
            text = error.message.decode("utf-8", "replace")
            entity = error.entity_id.decode("utf-8", "replace")
            raise ValueError(f"{self._status(status)}: {text}; entidad={entity}; "
                             f"línea={error.line}, columna={error.column}")
        try:
            n, e = Z(), Z()
            self._check(L.mf_session_shape(self._ptr, C.byref(n), C.byref(e)))
            self.states, self.entities = n.value, e.value
            self._compiled = L.mf_session_compiled(self._ptr)
            self._kinds = {}
            for i in range(self.entities):
                spec = L.mf_compiled_entity_at(self._compiled, i).contents
                self._kinds[spec.id.decode("utf-8")] = spec.kind
        except Exception:
            self.close()
            raise

    def _status(self, status):
        return self._lib.mf_status_name(status).decode("ascii")

    def _check(self, status):
        if status:
            raise RuntimeError(self._status(status))

    def _live(self):
        if not self._ptr:
            raise RuntimeError("Sesión cerrada")

    def entity_index(self, name):
        self._live()
        index = Z()
        self._check(self._lib.mf_session_entity_index(self._ptr, name.encode(), C.byref(index)))
        return index.value

    def set_input(self, name, value):
        self._live()
        if self._kinds.get(name) != 4:
            raise ValueError(f"{name} no es una entrada")
        self._inputs[name] = float(value) if not callable(value) else value
        return self

    def _external(self, time, overrides=None):
        inputs = dict(self._inputs)
        if overrides:
            inputs.update(overrides)
        out = (D * self.entities)()
        for name, value in inputs.items():
            if self._kinds.get(name) != 4:
                raise ValueError(f"{name} no es una entrada")
            out[self.entity_index(name)] = value(time) if callable(value) else value
        return out

    def initial(self):
        self._live()
        out = (D * self.states)()
        self._check(self._lib.mf_session_initial(self._ptr, out, self.states))
        return list(out)

    def field(self, state, external):
        self._live()
        if len(state) != self.states or len(external) != self.entities:
            raise ValueError("Dimensiones incorrectas")
        x, u = (D * self.states)(*state), (D * self.entities)(*external)
        out = (D * self.states)()
        self._check(self._lib.mf_session_field(self._ptr, x, self.states, u, self.entities, out, self.states))
        return list(out)

    def values(self, state=None, time=0., inputs=None):
        self._live()
        state = self.initial() if state is None else state
        if len(state) != self.states:
            raise ValueError("Dimensión de estado incorrecta")
        x = (D * self.states)(*state)
        u = self._external(time, inputs)
        out = (D * self.entities)()
        self._check(self._lib.mf_dynamic_values(self._compiled, x, self.states, u,
                                                  self.entities, out, self.entities))
        return list(out)

    def integrate(self, t0, dt, steps, method="rk4", initial=None, inputs=None):
        self._live()
        L = self._lib
        if not hasattr(L, "mf_vmar_integrate"):
            raise RuntimeError("Recompile con MF_WITH_VMAR=ON")
        if not isinstance(steps, int) or steps < 0:
            raise ValueError("steps debe ser entero no negativo")
        method_id = {"euler": 1, "rk4": 2}[method.lower()]
        L.mf_vmar_context_create.argtypes = [P, External, P, C.POINTER(P)]
        L.mf_vmar_context_create.restype = I
        L.mf_vmar_context_destroy.argtypes = [P]
        L.mf_vmar_context_destroy.restype = None
        L.mf_vmar_integrate.argtypes = [P, I, D, D, Z, PD, Z, PD, Z, PZ]
        L.mf_vmar_integrate.restype = I
        errors = []
        @External
        def external(t, values, count, _):
            try:
                u = self._external(t, inputs)
                for i in range(count):
                    values[i] = u[i]
                return 0
            except Exception as exc:
                errors.append(exc)
                return 1
        ctx = P()
        self._check(L.mf_vmar_context_create(self._compiled, external, None, C.byref(ctx)))
        try:
            state = self.initial() if initial is None else initial
            if len(state) != self.states:
                raise ValueError("Dimensión de estado incorrecta")
            x = (D * self.states)(*state)
            out = (D * ((steps + 1) * self.states))()
            written = Z()
            status = L.mf_vmar_integrate(ctx, method_id, t0, dt, steps, x, self.states,
                                         out, len(out), C.byref(written))
            if errors:
                raise RuntimeError("Falló la entrada temporal") from errors[0]
            self._check(status)
            return [(t0 + j * dt, list(out[j*self.states:(j+1)*self.states]))
                    for j in range(written.value)]
        finally:
            L.mf_vmar_context_destroy(ctx)

    def integrate_pipeline(self, times, source, input_id, tau, past, max_step,
                           method="rk4", initial=None):
        """Retardo fijo de un canal. Requiere vMAR. La historia se interpola linealmente."""
        self._live()
        L = self._lib
        if not hasattr(L, "mf_vmar_pipeline"):
            raise RuntimeError("Recompile con MF_WITH_VMAR=ON")
        times = list(times)
        if not times:
            raise ValueError("Se requiere al menos un tiempo")
        method_id = {"euler": 1, "rk4": 2}[method.lower()]
        L.mf_vmar_pipeline.argtypes = [P, I, C.c_char_p, C.c_char_p, D, D, D,
            External, P, PD, Z, PD, Z, PD, Z, PZ]
        L.mf_vmar_pipeline.restype = I
        state = self.initial() if initial is None else initial
        if len(state) != self.states:
            raise ValueError("Dimensión de estado incorrecta")
        errors = []
        @External
        def external(t, values, count, _):
            try:
                u = self._external(t)
                for i in range(count):
                    values[i] = u[i]
                return 0
            except Exception as exc:
                errors.append(exc)
                return 1
        ts = (D * len(times))(*times)
        x = (D * self.states)(*state)
        out = (D * (len(times) * self.states))()
        written = Z()
        status = L.mf_vmar_pipeline(self._compiled, method_id, source.encode(),
            input_id.encode(), tau, past, max_step, external, None, ts, len(times),
            x, self.states, out, len(out), C.byref(written))
        if errors:
            raise RuntimeError("Falló la entrada temporal") from errors[0]
        self._check(status)
        return [(times[j], list(out[j*self.states:(j+1)*self.states]))
                for j in range(written.value)]

    def integrate_events(self, times, events, method="rk4", initial=None):
        """Eventos ordenados con claves time, kind, id, value.
        kind admite stock_set, stock_add e input_set. Las muestras son posteriores
        a los eventos del mismo instante. Requiere integración vMAR.
        """
        self._live()
        L = self._lib
        if not hasattr(L, "mf_vmar_integrate_events"):
            raise RuntimeError("Recompile con MF_WITH_VMAR=ON")
        times, events = list(times), list(events)
        if not times:
            raise ValueError("Se requiere al menos un tiempo")
        kinds = {"stock_set": 0, "stock_add": 1, "input_set": 2}
        ev = (Event * len(events))(*(Event(float(e["time"]), kinds[e["kind"]],
                  e["id"].encode("utf-8"), float(e["value"])) for e in events))
        state = self.initial() if initial is None else initial
        if len(state) != self.states:
            raise ValueError("Dimensión de estado incorrecta")
        method_id = {"euler": 1, "rk4": 2}[method.lower()]
        L.mf_vmar_integrate_events.argtypes = [P, I, External, P, PD, Z, PD, Z,
                                              C.POINTER(Event), Z, PD, Z, PZ]
        L.mf_vmar_integrate_events.restype = I
        errors = []
        @External
        def external(t, values, count, _):
            try:
                u = self._external(t)
                for i in range(count):
                    values[i] = u[i]
                return 0
            except Exception as exc:
                errors.append(exc)
                return 1
        ts = (D * len(times))(*times)
        x = (D * self.states)(*state)
        out = (D * (len(times) * self.states))()
        written = Z()
        status = L.mf_vmar_integrate_events(self._compiled, method_id, external, None,
                  ts, len(times), x, self.states, ev, len(events), out, len(out),
                  C.byref(written))
        if errors:
            raise RuntimeError("Falló la entrada temporal") from errors[0]
        self._check(status)
        return [(times[j], list(out[j*self.states:(j+1)*self.states]))
                for j in range(written.value)]

    def visual(self, path, kind="forrester", format="dot", state=None, time=0.,
               inputs=None, show_values=True, compact=False, legend=True):
        self._live()
        fmt = {"dot": 0, "mmd": 1, "mermaid": 1}[format.lower()]
        if kind not in ("forrester", "causal"):
            raise ValueError("Tipo de diagrama desconocido")
        values = self.values(state, time, inputs)
        vec = (D * self.entities)(*values)
        opts = VisualOptions(int(show_values), 1, 1, int(legend), int(compact))
        graph = P()
        if kind == "causal":
            self._check(self._lib.mf_causal_graph_create(self._compiled, vec, self.entities,
                                                         1e-5, 1e-8, C.byref(graph)))
        try:
            self._check(self._lib.mf_visual_write_path(self._compiled, graph, fmt, C.byref(opts),
                                                       vec if show_values else None,
                                                       self.entities if show_values else 0,
                                                       os.fsencode(path)))
        finally:
            if graph:
                self._lib.mf_causal_graph_destroy(graph)
        return Path(path)

    def forrester_dot(self, path, **kwargs):
        return self.visual(path, "forrester", "dot", **kwargs)

    def causal_mmd(self, path, **kwargs):
        return self.visual(path, "causal", "mmd", **kwargs)

    def with_parameters(self, **parameters):
        """Crea otra sesión con constantes modificadas; conserva la sesión original."""
        self._live()
        data = json.loads(self.path.read_text(encoding="utf-8"))
        entities = {e["id"]: e for e in data["entities"]}
        for name, value in parameters.items():
            if name not in entities or entities[name]["kind"] != "constant":
                raise ValueError(f"{name} no es una constante")
            entities[name]["initial"] = float(value)
        tmp = tempfile.TemporaryDirectory(prefix="modelfstc_")
        path = Path(tmp.name) / "model.json"
        path.write_text(json.dumps(data, allow_nan=False), encoding="utf-8")
        try:
            model = Model(path, self.library)
        except Exception:
            tmp.cleanup()
            raise
        model._temporary = tmp
        model._inputs = self._inputs.copy()
        return model

    def close(self):
        if self._ptr:
            self._lib.mf_session_close(self._ptr)
            self._ptr = P()
        if self._temporary:
            self._temporary.cleanup()
            self._temporary = None

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()

    def export_viewer(self, path, trajectories, inputs=None):
        """Exporta escenarios {nombre: [(tiempo, estado), ...]} con entradas por escenario.
        Las trayectorias deben pertenecer a esta sesión y usar sus parámetros.
        """
        self._live()
        if not trajectories:
            raise ValueError("Se requiere al menos un escenario")
        class Series(C.Structure):
            _fields_ = [("name", C.c_char_p), ("times", PD), ("values", PD),
                        ("rows", Z), ("entities", Z)]
        buffers, records = [], []
        for name, trajectory in trajectories.items():
            rows = list(trajectory)
            if not rows:
                raise ValueError("La trayectoria está vacía")
            times = (D * len(rows))(*(float(t) for t, _ in rows))
            flat = []
            for t, state in rows:
                flat.extend(self.values(state=state, time=t,
                    inputs=(inputs or {}).get(name)))
            values = (D * len(flat))(*flat)
            label = str(name).encode("utf8")
            if b"\0" in label:
                raise ValueError("Nombre con NUL")
            buffers.append((label, times, values))
            records.append(Series(label, times, values, len(rows), self.entities))
        arr = (Series * len(records))(*records)
        fn = self._lib.mf_viewer_write_path
        fn.argtypes, fn.restype = [P, C.POINTER(Series), Z, C.c_char_p], I
        self._check(fn(self._compiled, arr, len(records), os.fsencode(path)))
        return Path(path)
