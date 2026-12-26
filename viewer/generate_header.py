"""Regenera el recurso C incluido. Solo requiere Python estándar."""
import json
from pathlib import Path
root = Path(__file__).resolve().parent
source = (root / "template.html").read_text(encoding="utf8")
before, after = source.split("__DATA__")
def array(name, text):
    return "static const char *const " + name + "[] = {\n" + "".join(
        "    " + json.dumps(line, ensure_ascii=False) + ",\n"
        for line in text.splitlines(keepends=True)) + "    NULL\n};\n"
(root.parent / "src" / "viewer_template.h").write_text(
    "/* Generado desde viewer/template.html */\n" + array("viewer_before", before)
    + array("viewer_after", after), encoding="utf8")
