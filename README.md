# Tanka

A lightweight, native Markdown notebook for **Haiku OS**, built with C++ and the Haiku API, powered by **SQLite FTS5** for instant full-text search.

## Features

* **Native Haiku Interface:** Built using `BWindow`, `BSplitView`, `BToolBar`, custom vector icons (`HVIF`), and full dark/light system theme integration.
* **Notebook Organization:** Group notes into color-coded notebooks with quick context-menu actions (rename, delete, export) and drag-and-drop note moving.
* **Note Management:** Pin important notes to the top, duplicate notes, move between notebooks, and export individual notes to `.md`.
* **Instant Full-Text Search:** Powered by SQLite FTS5 to search across note titles and content in real time.
* **Rich Markdown Editor & Live Preview:**
  * Split view, editor-only, and preview-only modes (`Alt+1` / `Alt+2` / `Alt+3`) plus collapsible sidebars (`Alt+[` / `Alt+]`).
  * Real-time syntax highlighting and smart auto-closing for code blocks (` ``` `), bold, italic, strikethrough, highlights (`==text==`), links, and lists.
  * Live preview supporting headings (`H1`–`H3`), tables, task lists (`- [ ]` / `- [x]`), blockquotes, code blocks, footnotes, and local image previews (`PNG`/`JPG`).
  * Multi-level Undo/Redo (`Alt+Z` / `Alt+Shift+Z`), toggleable line numbers, and a live line/word/character status bar.
* **Editor Customization:** Dedicated settings window for custom font family, font size, line numbers, and editor background color.
* **Export, Import & Backup:**
  * Export individual notes, notebooks, or the entire database into structured `.md` folders.
  * Export and import complete `.tka` backup archives while preserving notebook assignments.
  * Open or drag-and-drop `.md`, `.txt`, `.tka`, and image files directly from Tracker.
* **Localization:** Built with the Haiku Locale Kit (`English` and `Polski` included).

## Requirements

* **Haiku OS** (`x86_64` or `x86`)
* `gcc` / Haiku `makefile-engine`
* `sqlite3` development libraries (`libsqlite3`)

## Building from Source

```sh
git clone https://github.com/mieszko-kowalsky/Tanka.git
cd Tanka
make -j\$(nproc)
```

To run the compiled binary directly:

```sh
./objects.*/Tanka
```

## Building a Haiku Package (`.hpkg`)

The repository includes an automated packaging script that compiles the binary, embeds the vector icon, builds localization catalogs, and generates an installable `.hpkg` file:

```sh
./build_package.sh
pkgman install ~/tanka-1.0.0-1-x86_64.hpkg
```

## Data Storage

* **Notes Database:** `~/config/settings/Tanka/tanka.db`
* **Application Settings:** `~/config/settings/Tanka/settings.msg`

## Author & License

Created by **Mieszko Kowalsky** (<mieszko.kowalsky@gmail.com>).  
This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.
