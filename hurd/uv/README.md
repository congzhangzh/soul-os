# uv on the Hurd

`./build.sh /build/uv` in the Hurd builds [uv](https://github.com/astral-sh/uv) 0.14.0, a tool for Python's packages and environments. The reasons for the patches are in
[chapter 5 of the book](../../docs/hurd-book/05-compatibility.md).

**Seen on the Hurd:** `uv venv`, `uv pip install` with ready and with self-compiled packages, `uv init`, `uv add`, `uv run`, `uvx`.

**Not there:**
- `uv python install`: nobody offers ready Pythons for the Hurd. uv uses Debian's.
- Ready packages with compiled parts: PyPI has none for the Hurd, so they are compiled at the installation, and need a compiler.

uv's own tests have not been run there. The program that was tried was built with the same patches and settings, step by step. Of this script, the patching was tried by itself; its two downloads
(git, `cargo vendor`) were not tried on the Hurd.
