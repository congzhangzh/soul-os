#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["markdown-it-py==3.0.0"]
# ///
"""Everything we wrote about Soul OS as one book, one file:  docs/make-book.py EDITION [OUT]

Makes OUT/soul-os-book-EDITION.html, with its pictures inside, and the same as .pdf when Chromium or Chrome is there (CHROME=... names another one).
The texts stay where they are: this only puts them in order. EDITION is the release's tag; links to files that are not in the book lead to that tag on GitHub.
"""
import base64, html, os, posixpath, re, shutil, subprocess, sys
from pathlib import Path
from markdown_it import MarkdownIt

ROOT = Path(__file__).resolve().parent.parent
HOME = "https://github.com/congzhangzh/soul-os"
DAYS = ["2027-01-02", "2027-01-02-desktop", "2027-01-02-account", "2027-01-02-screen"]      # oldest first, as one reads; a new batch goes at the end
# the chapters keep their own numbers, because the texts name them; the parts put them in order
FIRST = ["hurd-book/README.md", "hurd-book/01-past.md"]
PARTS = [
    ("User experience", "What a person does, sees and feels.", ["hurd-book/02-use.md", "hurd-book/04-start.md"] + [f"batches/{d}/story.md" for d in DAYS]),
    ("Architecture and design", "What the system is made of, and why it is made so.", ["hurd-book/03-how-it-works.md"]),
    ("Technology", "What other people's software needs, and where the time goes.", ["hurd-book/05-compatibility.md", "hurd-book/06-speed.md"]),
    ("Engineering", "What was wrong, what was changed, and how we know.", [f"batches/{d}/technology-report.md" for d in DAYS]),
]
LAST = ["hurd-book/07-future.md", "hurd-book/sources.md"]; SOURCES = LAST[-1]
CSS = """
@page { size: A4; margin: 20mm 18mm } html { color-scheme: light } * { box-sizing: border-box }
body { font: 11pt/1.55 "DejaVu Serif", Georgia, serif; color: #1f1f24; background: #fff; max-width: 52rem; margin: 0 auto; padding: 1.5rem }
h1, h2, h3, h4, th, nav, .cover { font-family: Cantarell, "DejaVu Sans", Helvetica, Arial, sans-serif; line-height: 1.25 }
.cover { min-height: 60vh; display: flex; flex-direction: column; justify-content: center } .cover h1 { font-size: 3rem; margin: 0 } .cover p { font-size: 1.1rem; max-width: 34rem }
.part { break-before: page; margin-top: 4rem } .part > h1 { font-size: 2.1rem; margin-bottom: .3rem } section.text { break-before: page; margin-top: 3rem } .part + section.text { break-before: auto }
h2 { font-size: 1.6rem } h3 { font-size: 1.2rem; margin-top: 1.8rem } h4 { font-size: 1rem } h2, h3, h4 { break-after: avoid }
table { border-collapse: collapse; width: 100%; font-size: .82em; margin: 1rem 0 } th, td { border: 1px solid #c8c8ce; padding: .35rem .5rem; text-align: left; vertical-align: top; overflow-wrap: anywhere } th { background: #f1f1f4 } tr { break-inside: avoid }
pre { background: #f5f5f7; padding: .7rem .9rem; font-size: .76em; line-height: 1.4; white-space: pre-wrap; overflow-wrap: anywhere; break-inside: avoid } code { font-family: "DejaVu Sans Mono", Menlo, monospace; font-size: .88em } pre code { font-size: 1em }
img { max-width: 100%; max-height: 20cm; display: block; margin: 1rem auto; border: 1px solid #c8c8ce } a { color: #1a4f8b; text-decoration: none; overflow-wrap: anywhere } li, p { overflow-wrap: anywhere } nav { break-before: page } nav ol { list-style: none; padding-left: 1.2rem } nav > ol { padding: 0 } nav b { display: block; margin-top: .9rem }
"""


def anchor(path, part=""):
    return re.sub(r"[^a-z0-9]+", "-", path.lower().removesuffix(".md")).strip("-") + (f"--{part}" if part else "")


def slug(text):      # as GitHub names a heading
    return re.sub(r"[^\w\- ]", "", text.lower()).replace(" ", "-")


def main():
    edition = sys.argv[1] if len(sys.argv) > 1 else sys.exit(__doc__)
    out = Path(sys.argv[2] if len(sys.argv) > 2 else "."); out.mkdir(parents=True, exist_ok=True)
    md = MarkdownIt("commonmark", {"html": False}).enable("table")
    book = FIRST + [f for _, _, files in PARTS for f in files] + LAST; titles = {}; bad = []
    missing = sorted(str(p.relative_to(ROOT / "docs")) for p in (ROOT / "docs").rglob("*.md") if p.parent.name != "batches" and str(p.relative_to(ROOT / "docs")) not in book)
    if missing:
        sys.exit(f"not in the book yet, name them in PARTS or DAYS: {', '.join(missing)}")

    def link(src, url):
        if re.match(r"[a-z]+:", url):
            return url
        path, _, part = url.partition("#"); full = posixpath.normpath(posixpath.join("docs", posixpath.dirname(src), path)) if path else f"docs/{src}"
        inside = full.removeprefix("docs/")
        if full.startswith("docs/") and inside in book:
            return "#" + anchor(inside, part)
        if inside == "batches/README.md":
            return "#contents"
        if not (ROOT / full).exists():
            bad.append(f"{src}: {url}")
        return f"{HOME}/blob/{edition}/{full}" if (ROOT / full).is_file() else f"{HOME}/tree/{edition}/{full}"

    def render(src):
        tokens = md.parse((ROOT / "docs" / src).read_text(encoding="utf-8"))
        for i, t in enumerate(tokens):
            if t.type in ("heading_open", "heading_close"):
                t.tag = f"h{min(int(t.tag[1]) + 1, 6)}"
            if t.type == "heading_open":
                words = tokens[i + 1].content; t.attrSet("id", anchor(src, slug(words)))
                titles.setdefault(src, re.sub(r"[*`_]", "", words))
            if t.type == "list_item_open" and src == SOURCES and t.info:
                t.attrSet("id", f"source-{t.info}")
            for c in t.children or []:
                if c.type == "link_open":
                    c.attrSet("href", link(src, c.attrGet("href")))
                elif c.type == "image":
                    f = (ROOT / "docs" / src).parent / c.attrGet("src"); kind = f.suffix[1:].replace("jpg", "jpeg")
                    c.attrSet("src", f"data:image/{kind};base64,{base64.b64encode(f.read_bytes()).decode()}")
                elif c.type == "text" and src != SOURCES:      # [27] leads to the source of that number
                    c.type = "html_inline"; c.content = re.sub(r"\[(\d{1,3})\]", r'<a href="#source-\1">[\1]</a>', html.escape(c.content, quote=False))
        text = md.renderer.render(tokens, md.options, {})
        if src == SOURCES:      # its addresses stand there as plain words
            text = re.sub(r"(https?://[^\s<]*[^\s<.,;)])", r'<a href="\1">\1</a>', text)
        return f'<section class="text" id="{anchor(src)}">{text}</section>'

    def line(f):
        return f'<li><a href="#{anchor(f)}">{html.escape(titles[f])}</a></li>'

    body = [render(f) for f in FIRST]; contents = [f'<li><b>To begin with</b><ol>{"".join(map(line, FIRST))}</ol></li>']
    for n, (name, about, files) in enumerate(PARTS, 1):
        texts = [render(f) for f in files]
        body.append(f'<div class="part" id="part-{n}"><h1>Part {n}. {name}</h1><p>{about}</p></div>' + "".join(texts))
        contents.append(f'<li><b><a href="#part-{n}">Part {n}. {name}</a></b><ol>{"".join(map(line, files))}</ol></li>')
    body += [render(f) for f in LAST]; contents.append(f'<li><b>To end with</b><ol>{"".join(map(line, LAST))}</ol></li>')
    if bad:
        sys.exit("links that lead nowhere:\n" + "\n".join(bad))
    page = f"""<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Soul OS: the book</title><style>{CSS}</style></head><body>
<div class="cover"><h1>Soul OS</h1><p>A desktop on GNU Hurd: what it is like to use, what it is made of, how it works, and how it is built and tested.</p>
<p>Edition {html.escape(edition)}. Each text says at its top how complete it is. The chapters keep their numbers, because the texts name them; the parts put them in order. The texts, and everything they describe: <a href="{HOME}/tree/{html.escape(edition)}">{HOME.removeprefix("https://")}</a></p></div>
<nav id="contents"><h1>Contents</h1><ol>{"".join(contents)}</ol></nav>
{"".join(body)}</body></html>
"""
    ids = set(re.findall(r' id="([^"]+)"', page)); lost = sorted({a for a in re.findall(r'href="#([^"]+)"', page) if html.unescape(a) not in {html.unescape(i) for i in ids}})
    if lost:
        sys.exit(f"links inside the book that lead nowhere: {', '.join(lost)}")
    target = out / f"soul-os-book-{edition}.html"; target.write_text(page, encoding="utf-8"); print(target, target.stat().st_size)
    chrome = os.environ.get("CHROME") or next(filter(None, map(shutil.which, ("chromium", "google-chrome", "chromium-browser"))), None)
    if chrome:
        pdf = target.with_suffix(".pdf")
        subprocess.run([chrome, "--headless", "--disable-gpu", "--no-pdf-header-footer", f"--print-to-pdf={pdf.resolve()}", target.resolve().as_uri()], check=True, capture_output=True, timeout=180, env={**os.environ, "TZ": "UTC"})
        print(pdf, pdf.stat().st_size)
    else:
        print("no Chromium here: only the HTML file is made")


main()
