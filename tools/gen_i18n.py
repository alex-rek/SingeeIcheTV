"""Builds i18n/<lang>.json (Russian source string -> translation) for the interface.

Texts that SmartTube (GPL-3.0, github.com/yuliskov/SmartTube) also has come from its translations: our Russian string is
matched to the same string in its values-ru/strings.xml and the other languages are read by the resource name.
The rest of the English texts are in tools/en_manual.py; a language without a text falls back to English, then Russian.
Run from the repository root:  python tools/gen_i18n.py
"""
import glob, json, os, re, sys
import xml.etree.ElementTree as ET
sys.path.insert(0, os.path.dirname(__file__))
from en_manual import EN

RES = "reference/SmartTube/common/src/main/res/"
FOLDERS = {"en": "values", "uk": "values-uk", "be": "values-be", "de": "values-de", "fr": "values-fr", "es": "values-es",
           "it": "values-it", "pt": "values-pt-rBR", "pl": "values-pl", "tr": "values-tr", "ar": "values-ar", "hi": "values-hi",
           "id": "values-in", "ja": "values-ja", "ko": "values-ko", "zh": "values-zh"}

def load(path):
    out = {}
    for e in ET.parse(path).getroot():
        if e.tag == "string":
            out[e.get("name")] = "".join(e.itertext()).strip()
    return out

def norm(s):
    return re.sub(r"[\s.…:!?]+$", "", s.strip()).lower().replace("ё", "е")

ru = load(RES + "values-ru/strings.xml")
by_text = {}
for name, text in ru.items():
    by_text.setdefault(norm(text), name)

ours = set()
for f in glob.glob("qml/*.qml") + glob.glob("src/*.cpp"):
    for m in re.finditer(r'"((?:[^"\\\n]|\\.)*[А-Яа-яЁё](?:[^"\\\n]|\\.)*)"', open(f, encoding="utf-8").read()):
        s = m.group(1).replace("\\n", "\n")
        if re.match(r"^[kgoatc]:", s): continue
        s = re.sub(r"<[^>]*>●</font> ", "", s)
        if True:
            ours.add(s)

os.makedirs("i18n", exist_ok=True)
for lang, folder in FOLDERS.items():
    table = load(RES + folder + "/strings.xml")
    out = {}
    for s in sorted(ours):
        if s != s.strip():
            if lang == "en" and s in EN: out[s] = EN[s]
            continue                                  # texts with edge spaces (suffixes, prefixes) are ours only
        name = by_text.get(norm(s))
        t = table.get(name, "") if name else ""
        if t and "%" not in t and "\\" not in t and not t.startswith("<"):
            out[s] = t
        elif lang == "en" and s in EN:
            out[s] = EN[s]
    if lang == "en":
        for k, v in EN.items(): out.setdefault(k, v)
    json.dump(out, open(f"i18n/{lang}.json", "w", encoding="utf-8"), ensure_ascii=False, indent=0, sort_keys=True)
    print(lang, len(out))
