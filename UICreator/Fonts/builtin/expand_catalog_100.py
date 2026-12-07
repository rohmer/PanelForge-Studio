"""Reproduce the second, 100-family, original-OFL font catalog expansion.

Uses pinned official Google Fonts sources and preserves all preexisting entries
and binary/license bytes. Requires fontTools only when refreshing the catalog.
"""
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
import json
from pathlib import Path
import re
import sys
import time
from urllib.parse import quote
from urllib.request import Request, urlopen

sys.dont_write_bytecode = True
import expand_catalog as original

UPSTREAM_STATIC = {
    "manrope": ("googlefonts/manrope", "6f81ebecdf65e4463b798cc07b16a4f8d5216917", "fonts/ttf/manrope-regular.ttf"),
    "mulish": ("googlefonts/mulish", "5503f7a18ce79870148b9f9cb8e592ac44c044c3", "fonts/ttf/Mulish-Regular.ttf"),
    "spacegrotesk": ("floriankarsten/space-grotesk", "03507d024a01282884232081fc6011c09ff4e849", "fonts/ttf/static/SpaceGrotesk-Regular.ttf"),
    "outfit": ("googlefonts/Outfit-Fonts", "902773808eb372f70fb34e8946dd1ffe604efc79", "fonts/ttf/Outfit-Regular.ttf"),
}

FAMILIES = [
    ("abel", "Abel", "Sans serif"),
    ("abrilfatface", "Abril Fatface", "Display"),
    ("alata", "Alata", "Sans serif"),
    ("albertsans", "Albert Sans", "Sans serif"),
    ("alfaslabone", "Alfa Slab One", "Display"),
    ("allura", "Allura", "Handwriting"),
    ("amaticsc", "Amatic SC", "Display"),
    ("architectsdaughter", "Architects Daughter", "Handwriting"),
    ("asap", "Asap", "Sans serif"),
    ("atkinsonhyperlegible", "Atkinson Hyperlegible", "Sans serif"),
    ("b612mono", "B612 Mono", "Monospace"),
    ("barlowcondensed", "Barlow Condensed", "Sans serif"),
    ("bevietnampro", "Be Vietnam Pro", "Sans serif"),
    ("blackopsone", "Black Ops One", "Display"),
    ("bodonimoda", "Bodoni Moda", "Serif"),
    ("bungee", "Bungee", "Display"),
    ("caveat", "Caveat", "Handwriting"),
    ("charm", "Charm", "Handwriting"),
    ("cinzel", "Cinzel", "Display"),
    ("comfortaa", "Comfortaa", "Sans serif"),
    ("concertone", "Concert One", "Display"),
    ("cookie", "Cookie", "Handwriting"),
    ("courgette", "Courgette", "Handwriting"),
    ("cuprum", "Cuprum", "Sans serif"),
    ("cutivemono", "Cutive Mono", "Monospace"),
    ("didactgothic", "Didact Gothic", "Sans serif"),
    ("dmmono", "DM Mono", "Monospace"),
    ("dmserifdisplay", "DM Serif Display", "Serif"),
    ("dmseriftext", "DM Serif Text", "Serif"),
    ("domine", "Domine", "Serif"),
    ("ebgaramond", "EB Garamond", "Serif"),
    ("epilogue", "Epilogue", "Sans serif"),
    ("exo2", "Exo 2", "Sans serif"),
    ("fragmentmono", "Fragment Mono", "Monospace"),
    ("frankruhllibre", "Frank Ruhl Libre", "Serif"),
    ("fugazone", "Fugaz One", "Display"),
    ("gabarito", "Gabarito", "Sans serif"),
    ("gloock", "Gloock", "Serif"),
    ("gloriahallelujah", "Gloria Hallelujah", "Handwriting"),
    ("greatvibes", "Great Vibes", "Handwriting"),
    ("gruppo", "Gruppo", "Display"),
    ("handlee", "Handlee", "Handwriting"),
    ("hankengrotesk", "Hanken Grotesk", "Sans serif"),
    ("heebo", "Heebo", "Sans serif"),
    ("hind", "Hind", "Sans serif"),
    ("indieflower", "Indie Flower", "Handwriting"),
    ("jost", "Jost", "Sans serif"),
    ("kalam", "Kalam", "Handwriting"),
    ("kanit", "Kanit", "Sans serif"),
    ("kaushanscript", "Kaushan Script", "Handwriting"),
    ("lexend", "Lexend", "Sans serif"),
    ("librecaslondisplay", "Libre Caslon Display", "Serif"),
    ("librecaslontext", "Libre Caslon Text", "Serif"),
    ("lilitaone", "Lilita One", "Display"),
    ("literata", "Literata", "Serif"),
    ("lobster", "Lobster", "Handwriting"),
    ("manrope", "Manrope", "Sans serif"),
    ("marcellus", "Marcellus", "Serif"),
    ("marckscript", "Marck Script", "Handwriting"),
    ("martianmono", "Martian Mono", "Monospace"),
    ("mavenpro", "Maven Pro", "Sans serif"),
    ("mukta", "Mukta", "Sans serif"),
    ("mulish", "Mulish", "Sans serif"),
    ("onest", "Onest", "Sans serif"),
    ("outfit", "Outfit", "Sans serif"),
    ("overpass", "Overpass", "Sans serif"),
    ("parisienne", "Parisienne", "Handwriting"),
    ("passionone", "Passion One", "Display"),
    ("patrickhand", "Patrick Hand", "Handwriting"),
    ("patuaone", "Patua One", "Display"),
    ("paytoneone", "Paytone One", "Display"),
    ("plusjakartasans", "Plus Jakarta Sans", "Sans serif"),
    ("poiretone", "Poiret One", "Display"),
    ("prata", "Prata", "Serif"),
    ("ptmono", "PT Mono", "Monospace"),
    ("questrial", "Questrial", "Sans serif"),
    ("rajdhani", "Rajdhani", "Sans serif"),
    ("redhatdisplay", "Red Hat Display", "Sans serif"),
    ("redhatmono", "Red Hat Mono", "Monospace"),
    ("redhattext", "Red Hat Text", "Sans serif"),
    ("righteous", "Righteous", "Display"),
    ("russoone", "Russo One", "Display"),
    ("sacramento", "Sacramento", "Handwriting"),
    ("sarabun", "Sarabun", "Sans serif"),
    ("shadowsintolight", "Shadows Into Light", "Handwriting"),
    ("sharetechmono", "Share Tech Mono", "Monospace"),
    ("slabo27px", "Slabo 27px", "Serif"),
    ("sora", "Sora", "Sans serif"),
    ("spacegrotesk", "Space Grotesk", "Sans serif"),
    ("spacemono", "Space Mono", "Monospace"),
    ("spectral", "Spectral", "Serif"),
    ("staatliches", "Staatliches", "Display"),
    ("syne", "Syne", "Sans serif"),
    ("titilliumweb", "Titillium Web", "Sans serif"),
    ("unicaone", "Unica One", "Display"),
    ("urbanist", "Urbanist", "Sans serif"),
    ("varelaround", "Varela Round", "Sans serif"),
    ("vidaloka", "Vidaloka", "Serif"),
    ("vollkorn", "Vollkorn", "Serif"),
    ("zillaslab", "Zilla Slab", "Serif"),
]

POPULARITY_SOURCE = "https://fonts.google.com/metadata/fonts"
POPULARITY_SNAPSHOT = "2026-12-05"
POPULARITY_RANKS = {
    "Abel": 159,
    "Abril Fatface": 184,
    "Alata": 260,
    "Albert Sans": 169,
    "Alfa Slab One": 118,
    "Allura": 273,
    "Amatic SC": 256,
    "Architects Daughter": 340,
    "Asap": 171,
    "Atkinson Hyperlegible": 205,
    "B612 Mono": 714,
    "Barlow Condensed": 66,
    "Be Vietnam Pro": 158,
    "Black Ops One": 63,
    "Bodoni Moda": 145,
    "Bungee": 124,
    "Caveat": 102,
    "Charm": 568,
    "Cinzel": 131,
    "Comfortaa": 155,
    "Concert One": 389,
    "Cookie": 367,
    "Courgette": 301,
    "Cuprum": 489,
    "Cutive Mono": 450,
    "Didact Gothic": 317,
    "DM Mono": 145,
    "DM Serif Display": 105,
    "DM Serif Text": 235,
    "Domine": 152,
    "EB Garamond": 84,
    "Epilogue": 132,
    "Exo 2": 125,
    "Fragment Mono": 431,
    "Frank Ruhl Libre": 193,
    "Fugaz One": 269,
    "Gabarito": 326,
    "Gloock": 429,
    "Gloria Hallelujah": 338,
    "Great Vibes": 164,
    "Gruppo": 312,
    "Handlee": 416,
    "Hanken Grotesk": 134,
    "Heebo": 81,
    "Hind": 137,
    "Indie Flower": 210,
    "Jost": 53,
    "Kalam": 201,
    "Kanit": 37,
    "Kaushan Script": 279,
    "Lexend": 110,
    "Libre Caslon Display": 449,
    "Libre Caslon Text": 259,
    "Lilita One": 173,
    "Literata": 222,
    "Lobster": 147,
    "Manrope": 30,
    "Marcellus": 174,
    "Marck Script": 482,
    "Martian Mono": 569,
    "Maven Pro": 163,
    "Mukta": 126,
    "Mulish": 55,
    "Onest": 123,
    "Outfit": 34,
    "Overpass": 138,
    "Parisienne": 394,
    "Passion One": 294,
    "Patrick Hand": 206,
    "Patua One": 270,
    "Paytone One": 290,
    "Plus Jakarta Sans": 36,
    "Poiret One": 359,
    "Prata": 243,
    "PT Mono": 358,
    "Questrial": 165,
    "Rajdhani": 128,
    "Red Hat Display": 124,
    "Red Hat Mono": 610,
    "Red Hat Text": 208,
    "Righteous": 253,
    "Russo One": 232,
    "Sacramento": 283,
    "Sarabun": 207,
    "Shadows Into Light": 176,
    "Share Tech Mono": 271,
    "Slabo 27px": 146,
    "Sora": 93,
    "Space Grotesk": 62,
    "Space Mono": 153,
    "Spectral": 192,
    "Staatliches": 371,
    "Syne": 191,
    "Titillium Web": 71,
    "Unica One": 412,
    "Urbanist": 107,
    "Varela Round": 187,
    "Vidaloka": 414,
    "Vollkorn": 224,
    "Zilla Slab": 186
}


def download_upstream(repository, revision, relative):
    url = f"https://raw.githubusercontent.com/{repository}/{revision}/" + quote(relative, safe="/")
    cache = Path(__file__).resolve().parents[3] / "build/font-catalog/upstream" / repository / revision / relative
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


def prepare_static(family):
    folder, name, category = family
    repository, revision, filename = UPSTREAM_STATIC[folder]
    data, source_url = download_upstream(repository, revision, filename)
    license_data, license_url = download_upstream(repository, revision, "OFL.txt")
    metadata, metadata_url = original.download(f"ofl/{folder}/METADATA.pb")
    if revision.encode() not in metadata:
        raise ValueError(f"{name}: upstream revision differs from Google Fonts metadata")
    if data[:4] != b"\0\1\0\0" or b"SIL OPEN FONT LICENSE Version 1.1" not in license_data:
        raise ValueError(f"Unexpected TrueType format or OFL license for {name}")
    font = original.TTFont(original.BytesIO(data), lazy=False)
    if "fvar" in font or font["OS/2"].usWeightClass != 400 or font["post"].italicAngle or font["OS/2"].fsSelection & 1:
        raise ValueError(f"{name}: original static source is not Regular/400")
    records = {str(identity): sorted({record.toUnicode() for record in font["name"].names if record.nameID == identity})
               for identity in original.NAME_IDS}
    identity = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-") + "-regular"
    entry = {
        "id": identity, "name": name + " Regular", "family": name, "category": category,
        "sourceName": Path(filename).name, "sourceUrl": source_url,
        "upstream": f"https://github.com/{repository}", "revision": revision,
        "license": "OFL-1.1", "licenseUrl": license_url, "licenseFile": identity + "-OFL.txt",
        "file": identity + ".ttf", "bytes": len(data), "sha256": sha256(data).hexdigest(),
        "licenseSHA256": sha256(license_data).hexdigest(), "origin": "upstream", "nameRecords": records,
        "embeddingFlags": font["OS/2"].fsType, "glyphs": font["maxp"].numGlyphs, "style": "Regular",
        "googleFontsMetadataUrl": metadata_url, "googleFontsMetadataRevision": original.REVISION,
    }
    font.close()
    return entry, data, license_data


def prepare(family):
    entry, data, license_data = prepare_static(family) if family[0] in UPSTREAM_STATIC else original.prepare(family)
    font = original.TTFont(original.BytesIO(data), lazy=True)
    missing = [cp for cp in range(32, 127) if cp not in font.getBestCmap()]
    font.close()
    if missing:
        raise ValueError(f"Missing ASCII glyphs: {missing}")
    entry["expansion"] = "popular-100"
    return entry, data, license_data


def main():
    root = Path(__file__).resolve().parent
    catalog = json.loads((root / "catalog.json").read_text(encoding="utf-8"))
    retained = [entry for entry in catalog["fonts"] if entry.get("expansion") != "popular-100"]
    assert len(retained) == 52, "Preserve the complete preexisting 52-font catalog"
    # Check the old assets first. This importer never rewrites their entries,
    # source fonts or original license files.
    for entry in retained:
        assert sha256((root / entry["file"]).read_bytes()).hexdigest() == entry["sha256"]
        if entry.get("licenseFile"):
            assert sha256((root / entry["licenseFile"]).read_bytes()).hexdigest() == entry["licenseSHA256"]
    results = []
    with ThreadPoolExecutor(max_workers=8) as pool:
        for entry, data, license_data in pool.map(prepare, FAMILIES):
            entry["popularityRank"] = POPULARITY_RANKS[entry["family"]]
            results.append((entry, data, license_data))
            print(f"Verified {entry['name']}: {len(data)} bytes", flush=True)
    assert len(results) == 100 and len({entry["family"].casefold() for entry, _, _ in results}) == 100
    entries = sorted(retained + [result[0] for result in results], key=lambda entry: entry["id"])
    assert len(entries) == 152 and len({entry["id"] for entry in entries}) == 152
    assert len({entry["name"].casefold() for entry in entries}) == 152
    assert sum(entry["origin"] == "upstream" for entry in entries) == 148
    for entry, data, license_data in results:
        (root / entry["file"]).write_bytes(data)
        (root / entry["licenseFile"]).write_bytes(license_data)
    catalog["additionalExpansion"] = {
        "id": "popular-100", "count": 100, "sourceRevision": original.REVISION,
        "popularitySource": POPULARITY_SOURCE, "popularitySnapshot": POPULARITY_SNAPSHOT,
        "selection": "Popular distinct families across five categories, original Regular/default-400 TTFs with ASCII coverage",
    }
    original.write_catalog(root, catalog, entries)


if __name__ == "__main__":
    main()
