"""Sesiones C de vMAR.ModelFSTC. La ruta de la biblioteca se configura explícitamente."""
import ctypes as C
import os


class Model:
    def __init__(self, path, library=None):
        library = library or os.environ.get("MODELFSTC_LIBRARY")
        if not library:
            raise ValueError("Configure MODELFSTC_LIBRARY con la biblioteca compartida")
        self._lib = C.CDLL(os.fspath(library))
        lib = self._lib
        ptr, size, doubles = C.c_void_p, C.c_size_t, C.POINTER(C.c_double)
        lib.mf_session_open.argtypes = [C.c_char_p, C.POINTER(ptr)]
        lib.mf_session_open.restype = C.c_int
        lib.mf_session_close.argtypes = [ptr]
        lib.mf_session_close.restype = None
        lib.mf_session_shape.argtypes = [ptr, C.POINTER(size), C.POINTER(size)]
        lib.mf_session_shape.restype = C.c_int
        lib.mf_session_initial.argtypes = [ptr, doubles, size]
        lib.mf_session_initial.restype = C.c_int
        lib.mf_session_field.argtypes = [ptr, doubles, size, doubles, size, doubles, size]
        lib.mf_session_field.restype = C.c_int
        lib.mf_status_name.argtypes = [C.c_int]
        lib.mf_status_name.restype = C.c_char_p
        self._ptr = ptr()
        self._check(lib.mf_session_open(os.fsencode(path), C.byref(self._ptr)))
        try:
            n, e = size(), size()
            self._check(lib.mf_session_shape(self._ptr, C.byref(n), C.byref(e)))
            self.states, self.entities = n.value, e.value
        except Exception:
            self.close()
            raise

    def _check(self, status):
        if status:
            raise RuntimeError(self._lib.mf_status_name(status).decode("ascii"))

    def _live(self):
        if not self._ptr:
            raise RuntimeError("Sesion cerrada")

    def initial(self):
        self._live()
        out = (C.c_double * self.states)()
        self._check(self._lib.mf_session_initial(self._ptr, out, self.states))
        return list(out)

    def field(self, state, external):
        self._live()
        if len(state) != self.states or len(external) != self.entities:
            raise ValueError("Dimensiones incorrectas")
        x = (C.c_double * self.states)(*state)
        u = (C.c_double * self.entities)(*external)
        out = (C.c_double * self.states)()
        self._check(self._lib.mf_session_field(self._ptr, x, self.states, u, self.entities, out, self.states))
        return list(out)

    def close(self):
        if getattr(self, "_ptr", None):
            self._lib.mf_session_close(self._ptr)
            self._ptr = C.c_void_p()

    def __enter__(self):
        self._live()
        return self

    def __exit__(self, *_):
        self.close()
