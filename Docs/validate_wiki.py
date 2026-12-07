"""Validate the checked-in GitHub Wiki publication payload without network I/O."""

from __future__ import annotations

import re
import sys
import json
from collections import Counter, deque
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit


ROOT = Path(__file__).resolve().parent / "Wiki"
REQUIRED = {
    "Home", "Getting-Started", "Editor-Workspace", "Screens-and-Layout",
    "Widgets", "Widget-Properties", "Advanced-Widgets", "Advanced-Slider",
    "Time-Picker", "Symbols-and-Symbol-Buttons", "Fonts-and-Images",
    "Themes-and-Components", "Accessibility-and-Translations",
    "Events-and-Actions", "Variables-and-Bindings", "Persistent-Settings",
    "Advanced-Keyboard", "Language-Models", "Simulation-and-Debugging",
    "Importing-Designs", "Exporting-Projects", "Runtime-Libraries",
    "Performance-and-Memory", "Project-Files-and-Recovery",
    "Building-and-Testing", "Keyboard-Shortcuts", "Troubleshooting",
    "_Sidebar", "_Footer",
}
WIDGETS = json.loads((ROOT.parent / "widget-catalog.json").read_text(encoding="utf-8"))
COMPONENTS = json.loads((ROOT.parent / "widget-examples/bootstrap-catalog.json").read_text(encoding="utf-8"))
REFERENCE_PAGES = {item["page"] for item in WIDGETS + COMPONENTS}
REQUIRED.update(REFERENCE_PAGES | {"Bootstrap-Components", "Widget-Gallery"})
LINK = re.compile(r"(!?)\[([^\]\n]*)\]\(([^)\n]+)\)")
HEADING = re.compile(r"^(#{1,6})\s+(.+?)(?:\s+#+)?\s*$")
FENCE = re.compile(r"^\s{0,3}(`{3,}|~{3,})")


class HtmlLinks(HTMLParser):
    """Collect links/images used by the compact visual catalog tables."""
    def __init__(self) -> None:
        super().__init__()
        self.links: list[tuple[str, str, str]] = []

    def handle_starttag(self, tag, attributes):
        values = dict(attributes)
        if tag == "img" and values.get("src"):
            self.links.append(("!", values.get("alt", ""), values["src"]))
        elif tag == "a" and values.get("href"):
            self.links.append(("", "", values["href"]))


def inspect(text: str) -> tuple[list[tuple[int, str]], set[str], int, bool]:
    """Skip fenced code and derive GitHub-style anchors for our plain headings."""
    prose: list[tuple[int, str]] = []
    anchors: set[str] = set()
    seen: Counter[str] = Counter()
    fence = ""
    titles = 0
    for number, line in enumerate(text.splitlines(), 1):
        marker = FENCE.match(line)
        if marker:
            value = marker.group(1)
            if not fence:
                fence = value
            elif value[0] == fence[0] and len(value) >= len(fence):
                fence = ""
            continue
        if fence:
            continue
        prose.append((number, line))
        heading = HEADING.match(line)
        if heading:
            titles += len(heading.group(1)) == 1
            slug = re.sub(r"[^\w\- ]", "", heading.group(2).lower()).replace(" ", "-")
            suffix = f"-{seen[slug]}" if seen[slug] else ""
            seen[slug] += 1
            anchors.add(slug + suffix)
    return prose, anchors, titles, bool(fence)


def validate() -> int:
    pages = {page.stem: page for page in sorted(ROOT.glob("*.md"))}
    errors: list[str] = []
    parsed = {}
    for name in sorted(REQUIRED - pages.keys()):
        errors.append(f"Missing required page: {name}.md")
    for name, path in pages.items():
        content = path.read_text(encoding="utf-8")
        parsed[name] = inspect(content)
        _, _, titles, unclosed = parsed[name]
        if not name.startswith("_") and titles != 1:
            errors.append(f"{path.name}: expected one H1 title, found {titles}")
        if unclosed:
            errors.append(f"{path.name}: unclosed code fence")
        if not content.endswith("\n"):
            errors.append(f"{path.name}: missing final newline")

    edges: dict[str, set[str]] = {name: set() for name in pages}
    local_links = 0
    images: set[Path] = set()
    for name, (lines, _, _, _) in parsed.items():
        for number, line in lines:
            html_links = HtmlLinks()
            html_links.feed(line)
            links = [match.groups() for match in LINK.finditer(line)] + html_links.links
            for is_image, label, destination in links:
                destination = destination.strip().strip("<>")
                target = urlsplit(destination)
                if target.scheme or target.netloc:
                    continue
                local_links += 1
                path_text = unquote(target.path)
                fragment = unquote(target.fragment)
                location = f"{pages[name].name}:{number}"
                if is_image:
                    asset = (ROOT / path_text).resolve()
                    if not asset.is_relative_to(ROOT.resolve()):
                        errors.append(f"{location}: image escapes wiki: {destination}")
                    elif not asset.is_file():
                        errors.append(f"{location}: missing image: {destination}")
                    elif asset.suffix.lower() != ".png" or not asset.read_bytes().startswith(b"\x89PNG\r\n\x1a\n"):
                        errors.append(f"{location}: expected PNG screenshot: {destination}")
                    else:
                        images.add(asset)
                    if not label.strip():
                        errors.append(f"{location}: image needs alt text")
                    continue
                page_name = path_text.removesuffix(".md") if path_text else name
                if path_text.endswith(".md"):
                    errors.append(f"{location}: use extensionless wiki links: {destination}")
                if page_name not in pages:
                    errors.append(f"{location}: missing page: {destination}")
                    continue
                edges[name].add(page_name)
                if fragment and fragment not in parsed[page_name][1]:
                    errors.append(f"{location}: missing heading: {destination}")

    content_pages = {name for name in pages if not name.startswith("_")}
    for name in sorted(content_pages - REFERENCE_PAGES - {"Home"} - edges.get("_Sidebar", set())):
        errors.append(f"Sidebar does not link to {name}")
    for entries, index, prefix in [(WIDGETS, "Widgets", ""), (COMPONENTS, "Bootstrap-Components", "bootstrap-")]:
        for item in entries:
            name = item["page"]
            if name not in edges.get(index, set()):
                errors.append(f"{index} does not link to reference page {name}")
            page = pages.get(name)
            if page:
                source = page.read_text(encoding="utf-8")
                expected = "images/widgets/" + prefix + item["slug"] + ".png"
                if expected not in source:
                    errors.append(f"{name} needs its own widget image: {expected}")
                if not re.search(r"^```(?:c|cpp)\s*$", source, re.M):
                    errors.append(f"{name} needs a C or C++ code example")
    visited: set[str] = set()
    pending = deque(["Home"])
    while pending:
        name = pending.popleft()
        if name in visited:
            continue
        visited.add(name)
        pending.extend(edges.get(name, set()) - visited)
    for name in sorted(content_pages - visited):
        errors.append(f"Not reachable from Home: {name}")

    if errors:
        print("Wiki validation failed:", file=sys.stderr)
        for error in errors:
            print(f"  {error}", file=sys.stderr)
        return 1
    print(f"Wiki validation passed: {len(content_pages)} content pages, "
          f"2 navigation files, {local_links} local links, {len(images)} images, "
          f"{len(REFERENCE_PAGES)} widget/component references.")
    print("External URLs and executable examples require separate review.")
    return 0


if __name__ == "__main__":
    raise SystemExit(validate())
