#!/usr/bin/env python3
"""Clean-room extraction of VST resource metadata: Init patch defaults (Script.xml) and
text table entries (TextCodeTable.dat) for DRAFT_NOTES #17-#22. No binary code is copied."""
from __future__ import annotations
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import s8_capture_lib as L  # noqa: E402

VST2_DIR = Path(r"C:\Program Files\Roland VS\SYSTEM-8\Script")
VST3_DIR = Path(r"C:\Program Files\Roland\SYSTEM-8\Script")
WANT = ("LFO", "OSC1", "OSC2", "MIX", "PIT", "FLT", "AMP", "EFX", "CTRL", "EXTEND",
        "PAT_NAME2", "PAT_NAME3")


def script_defaults(path):
    root = ET.parse(path).getroot()
    out = {}
    for st in root.findall("structType"):
        ty = st.findtext("type")
        if ty in WANT:
            vals = []
            for v in st.findall("value"):
                nm = (v.findtext("name") or "").strip()
                if nm.startswith("_reserve") or nm == "_reserve_":
                    continue
                vals.append({"name": nm, "range": v.findtext("range"), "default": v.findtext("default"),
                             "type": v.findtext("type")})
            out[ty] = vals
    return out


def text_table(path):
    raw = path.read_bytes()
    txt = raw.decode("latin-1", errors="replace")
    items = [x.strip() for x in re.split(r"[\r\n\x00]+", txt) if x.strip()]
    urls = [x for x in items if x.lower().startswith("http") or "www." in x.lower()]
    return {"bytes": len(raw), "entries": len(items), "urlCount": len(urls),
            "messages": [x for x in items if not (x.lower().startswith("http") or "www." in x.lower())][:80],
            "urls": urls[:10]}


def main():
    res = {"vst2": {"script": script_defaults(VST2_DIR / "Script.xml")},
           "vst3": {"script": script_defaults(VST3_DIR / "Script.xml")}}
    for tag, d in (("vst2", VST2_DIR), ("vst3", VST3_DIR)):
        p = d / "TextCodeTable.dat"
        if p.exists():
            res[tag]["textTable"] = text_table(p)
    out = L.CAP / "_state" / "cleanroom_metadata.json"
    out.write_text(json.dumps(res, ensure_ascii=False, indent=1), encoding="utf-8")
    print("written", out, "sizes vst2", res["vst2"]["textTable"]["bytes"], "vst3", res["vst3"]["textTable"]["bytes"])
    for ty, vals in res["vst2"]["script"].items():
        print("==", ty)
        for v in vals:
            print(f"  {v['name']:26s} range={v['range']:10s} default={v['default']}")


if __name__ == "__main__":
    main()
