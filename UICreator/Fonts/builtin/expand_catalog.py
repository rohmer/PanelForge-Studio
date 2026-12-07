"""Reproduce the 40-family catalog expansion from pinned Google Fonts sources.

Requires fontTools for the import audit, not for running or building the editor.
Original upstream font bytes and their full licenses are preserved.
"""
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import re
import time
from urllib.parse import quote
from urllib.request import Request, urlopen

from fontTools.ttLib import TTFont

REVISION = "4662aa00aa3cbe69de11428b65ead922c2ab9683"
BASE = f"https://raw.githubusercontent.com/google/fonts/{REVISION}/"
# Last original static Regular versions before these families became variable
# fonts whose default instance is Thin, Light, or ExtraLight. Keep these exact
# revisions rather than changing a font's axes or rewriting its binary.
STATIC_REVISIONS = {
    "nunito": "c7e2740188205a85323c7385547f6f59b4f2245a",
    "nunitosans": "67c396223bad0bfb69801c5c28e410f50fe35274",
    "raleway": "799331018b4fe67a33f1d001d09304b612864568",
    "rubik": "7cc3227eef0c572c251388ac884c527d72cab374",
    "quicksand": "d1613dfaf6eeee176319bca34ea2d51307659a1f",
    "librefranklin": "7e31066d2b8e8cf07c8cc563fab5d4dec9f43d5a",
    "merriweather": "e9263a54d43d89ddcf351c5ae8ab2179f1aebc89",
    "sourcecodepro": "85c7f10bdbca85b4bcbc2c2b3761ec60513d7a57",
    "firacode": "a5b584e16d11b7895a12dcd87055ae3923476803",
    "bitter": "4bd3c05add902033e8d9e7f0c6258bf67e9a4814",
    "josefinsans": "b7a64d53572d023925d0877c9101957e124f205f",
}
FAMILIES = [
    ("poppins", "Poppins", "Sans serif"),
    ("nunito", "Nunito", "Sans serif"),
    ("nunitosans", "Nunito Sans", "Sans serif"),
    ("raleway", "Raleway", "Sans serif"),
    ("oswald", "Oswald", "Sans serif"),
    ("rubik", "Rubik", "Sans serif"),
    ("worksans", "Work Sans", "Sans serif"),
    ("dmsans", "DM Sans", "Sans serif"),
    ("anton", "Anton", "Display"),
    ("quicksand", "Quicksand", "Sans serif"),
    ("bebasneue", "Bebas Neue", "Display"),
    ("ptsans", "PT Sans", "Sans serif"),
    ("ptserif", "PT Serif", "Serif"),
    ("playfairdisplay", "Playfair Display", "Serif"),
    ("librebaskerville", "Libre Baskerville", "Serif"),
    ("librefranklin", "Libre Franklin", "Sans serif"),
    ("lora", "Lora", "Serif"),
    ("merriweather", "Merriweather", "Serif"),
    ("robotocondensed", "Roboto Condensed", "Sans serif"),
    ("arvo", "Arvo", "Serif"),
    ("sourceserif4", "Source Serif 4", "Serif"),
    ("sourcecodepro", "Source Code Pro", "Monospace"),
    ("firasans", "Fira Sans", "Sans serif"),
    ("firacode", "Fira Code", "Monospace"),
    ("ibmplexsans", "IBM Plex Sans", "Sans serif"),
    ("ibmplexserif", "IBM Plex Serif", "Serif"),
    ("ibmplexmono", "IBM Plex Mono", "Monospace"),
    ("inconsolata", "Inconsolata", "Monospace"),
    ("notoserif", "Noto Serif", "Serif"),
    ("notosansmono", "Noto Sans Mono", "Monospace"),
    ("alegreya", "Alegreya", "Serif"),
    ("alegreyasans", "Alegreya Sans", "Sans serif"),
    ("crimsonpro", "Crimson Pro", "Serif"),
    ("bitter", "Bitter", "Serif"),
    ("karla", "Karla", "Sans serif"),
    ("barlow", "Barlow", "Sans serif"),
    ("cabin", "Cabin", "Sans serif"),
    ("josefinsans", "Josefin Sans", "Sans serif"),
    ("dancingscript", "Dancing Script", "Handwriting"),
    ("pacifico", "Pacifico", "Handwriting"),
]
EXISTING_CATEGORIES = {
    "badh-regular": "Display", "caliper-regular": "Display",
    "microgramma-d-medium-extended": "Display", "ocr-a-extended": "Monospace",
    "inter-regular": "Sans serif", "jetbrains-mono-regular": "Monospace",
    "lato-regular": "Sans serif", "montserrat-regular": "Sans serif",
    "noto-sans-regular": "Sans serif", "open-sans-regular": "Sans serif",
    "roboto-regular": "Sans serif", "source-sans-3-regular": "Sans serif",
}
NAME_IDS = (0, 1, 2, 4, 5, 6, 13, 14, 16, 17)


def download(relative, revision=REVISION):
    url = f"https://raw.githubusercontent.com/google/fonts/{revision}/" + quote(relative, safe="/")
    cache = Path(__file__).resolve().parents[3] / "build/font-catalog" / revision / relative
    if cache.is_file():
        return cache.read_bytes(), url
    for attempt in range(4):
        try:
            with urlopen(Request(url, headers={"User-Agent": "PanelForge-Studio-font-catalog"}), timeout=45) as response:
                data = response.read()
            cache.parent.mkdir(parents=True, exist_ok=True)
            cache.write_bytes(data)
            return data, url
        except Exception:
            if attempt == 3:
                raise
            time.sleep(1 + attempt)


def regular_revision(folder, name):
    """Use the pinned original Regular source before a variable-only update."""
    filename = name.replace(" ", "") + "-Regular.ttf"
    if folder not in STATIC_REVISIONS:
        raise ValueError(f"No pinned original static Regular source for {name}")
    return STATIC_REVISIONS[folder], filename


def prepare(family):
    folder, name, category = family
    metadata, _ = download(f"ofl/{folder}/METADATA.pb")
    blocks = re.findall(r"\bfonts\s*\{(.*?)\n\}", metadata.decode("utf-8"), re.S)
    candidates = []
    for block in blocks:
        if re.search(r'\bstyle:\s*"normal"', block) and re.search(r"\bweight:\s*400\b", block):
            match = re.search(r'\bfilename:\s*"([^"\n]+\.ttf)"', block)
            if match:
                candidates.append(match.group(1))
    if not candidates:
        raise ValueError(f"No regular 400 TrueType source for {name}")
    filename = sorted(candidates, key=lambda value: ("[" in value, "Regular" not in value, value))[0]
    data, source_url = download(f"ofl/{folder}/{filename}")
    license_data, license_url = download(f"ofl/{folder}/OFL.txt")
    if data[:4] != b"\0\1\0\0" or b"SIL OPEN FONT LICENSE Version 1.1" not in license_data:
        raise ValueError(f"Unexpected TrueType format or license for {name}")
    font = TTFont(BytesIO(data), lazy=False)
    axes = {axis.axisTag: {"minimum": axis.minValue, "default": axis.defaultValue, "maximum": axis.maxValue}
            for axis in font["fvar"].axes} if "fvar" in font else {}
    revision=REVISION
    if axes.get("wght", {}).get("default", 400) != 400 or font["OS/2"].usWeightClass != 400:
        font.close()
        revision,filename=regular_revision(folder,name)
        data,source_url=download(f"ofl/{folder}/{filename}",revision)
        license_data,license_url=download(f"ofl/{folder}/OFL.txt",revision)
        font=TTFont(BytesIO(data),lazy=False)
        axes={axis.axisTag:{"minimum":axis.minValue,"default":axis.defaultValue,"maximum":axis.maxValue}
              for axis in font["fvar"].axes} if "fvar" in font else {}
        if axes.get("wght",{}).get("default",400)!=400 or font["OS/2"].usWeightClass!=400:
            raise ValueError(f"{name}: original static source is not Regular/400")
    if font["post"].italicAngle or font["OS/2"].fsSelection & 1:
        raise ValueError(f"{name}: source is italic")
    records = {str(identity): sorted({record.toUnicode() for record in font["name"].names if record.nameID == identity})
               for identity in NAME_IDS}
    identity = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-") + "-regular"
    entry = {
        "id": identity, "name": name + " Regular", "family": name, "category": category,
        "sourceName": filename, "sourceUrl": source_url, "upstream": "https://github.com/google/fonts",
        "revision": revision, "license": "OFL-1.1", "licenseUrl": license_url,
        "licenseFile": identity + "-OFL.txt", "file": identity + ".ttf", "bytes": len(data),
        "sha256": sha256(data).hexdigest(), "licenseSHA256": sha256(license_data).hexdigest(),
        "origin": "upstream", "nameRecords": records, "embeddingFlags": font["OS/2"].fsType,
        "glyphs": font["maxp"].numGlyphs, "style": "Regular", "expansion": "popular-40",
    }
    if axes:
        entry["variableAxes"] = axes
    font.close()
    return entry, data, license_data


def main():
    root = Path(__file__).resolve().parent
    catalog = json.loads((root / "catalog.json").read_text(encoding="utf-8"))
    originals = [entry for entry in catalog["fonts"] if entry.get("expansion") not in ("popular-40", "popular-100")]
    later_additions = [entry for entry in catalog["fonts"] if entry.get("expansion") == "popular-100"]
    assert len(originals) == 12, "Preserve the original catalog before expanding"
    assert len(later_additions) in (0, 100), "Preserve the complete later expansion"
    results = []
    with ThreadPoolExecutor(max_workers=6) as pool:
        futures = [(family, pool.submit(prepare, family)) for family in FAMILIES]
        for family, future in futures:
            result = future.result()
            results.append(result)
            print(f"Verified {result[0]['name']}: {result[0]['bytes']} bytes", flush=True)
    for entry in originals:
        entry["category"] = EXISTING_CATEGORIES[entry["id"]]
    for entry, font, license_data in results:
        (root / entry["file"]).write_bytes(font)
        (root / entry["licenseFile"]).write_bytes(license_data)
    entries = sorted(originals + [result[0] for result in results] + later_additions, key=lambda entry: entry["id"])
    assert len(entries) == 52 + len(later_additions) and len({entry["id"] for entry in entries}) == len(entries)
    catalog["expansionRevision"] = REVISION
    write_catalog(root, catalog, entries)


def write_catalog(root, catalog, entries):
    """Regenerate shared metadata/notices without changing any source font bytes."""
    upstream_count = sum(entry["origin"] == "upstream" for entry in entries)
    catalog.update({"source": f"Four preserved user-provided TTF files and {upstream_count} original upstream open-source regular faces",
                    "fonts": entries})
    (root / "catalog.json").write_text(json.dumps(catalog, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    definitions = ["// Stable project IDs; rasterization occurs only after selection."]
    for entry in entries:
        definitions.append("{" + ", ".join(json.dumps(entry[key], ensure_ascii=False) for key in ("id", "name", "file", "category")) + "},")
    (root.parent / "BuiltinFontData.inc").write_text("\n".join(definitions) + "\n", encoding="utf-8")
    notices = ["# Bundled font notices", "", "The original four user-provided fonts retain their embedded notices.",
               f"The {upstream_count} open-source regular faces are original upstream files, redistributed", "under SIL Open Font License 1.1. Full licenses are included beside each TTF.", ""]
    for entry in entries:
        notices.extend([entry["name"], "-" * len(entry["name"]), f"Original filename: {entry['sourceName']}", ""])
        if entry["origin"] == "upstream":
            notices.extend([f"Upstream: {entry['upstream']}", f"Source: {entry['sourceUrl']}", f"Revision/version: {entry['revision']}",
                            f"License: {entry['license']} (full text: {entry['licenseFile']})", ""])
        for identity, heading in (("0", "Copyright:"), ("13", "Embedded license text:"), ("14", "Embedded license URL:")):
            if entry["nameRecords"][identity]:
                notices.extend([heading, *("\n".join(line.rstrip() for line in value.replace("\r\n", "\n").replace("\r", "\n").split("\n")) for value in entry["nameRecords"][identity]), ""])
        if not entry["nameRecords"]["13"] and not entry["nameRecords"]["14"]:
            notices.extend(["No license text or license URL is embedded in this user-provided font.", ""])
    (root / "NOTICES.txt").write_text("\n".join(notices), encoding="utf-8")
    print(f"Catalog ready: {len(entries)} choices, {sum(entry['bytes'] for entry in entries)} source-font bytes")


if __name__ == "__main__":
    main()
