# Treyonic
v.1.0

<img src="demoImages/img.png">

[![Language](https://img.shields.io/badge/language-C%2B%2B17-blue.svg)](https://isocpp.org/)
[![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20macOS%20%7C%20Windows-lightgrey.svg)]()
[![Header-only](https://img.shields.io/badge/header--only-yes-brightgreen.svg)]()
[![Dependencies](https://img.shields.io/badge/dependencies-none-success.svg)]()
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](./LICENSE)
[![ANSI](https://img.shields.io/badge/terminal-ANSI%20%2F%20VT100-orange.svg)]()

A tiny, header‑free C++ class that renders a paragraph inside a fixed terminal rectangle using **bionic reading** — the leading ~40% of every word is bolded to guide the eye. Validate‑before‑render, ANSI‑precise cursor placement, Linux / macOS / Windows.

---

## What it does

- Splits a paragraph into words and bolds the leading ~40% of each word (bionic reading).
- Lays the words out inside a rectangle given by `startRow`, `startCol`, `terminalRows`, `terminalCols` — words are never broken, and nothing is allowed to cross the right or bottom edge.
- Runs a **full dry‑run of the layout before printing anything**, so an over‑long paragraph fails cleanly instead of dumping half its output and then erroring.
- Positions every word with an explicit cursor move (`\033[row;colH`) so the rectangle is exact and independent of the terminal's own auto‑wrap.
- Ports to **Linux, macOS, and Windows** out of the box — the terminal‑size probe and ANSI emission are the only platform‑specific parts, and both are handled behind `#if defined(...)`.

---

## Bionic rule

For a word of length `n`:

```
boldCount = ceil(n * 0.4)     // clamped to [1, n]
```

| n | bold chars | result |
|---|---|---|
| 1 | 1 | **a** |
| 2 | 1 | **a**b |
| 3 | 2 | **ab**c |
| 4 | 2 | **ab**cd |
| 5 | 2 | **ab**cde |
| 6 | 3 | **abc**def |
| 7 | 3 | **abc**defg |
| 8 | 4 | **abcd**efgh |
| 10 | 4 | **abcd**efghij |

The bolded prefix is wrapped in `\033[1m … \033[0m`; the remainder is emitted plain.

---

## Usage

```cpp
#include "treyonic.hpp"

int main() {
    std::string text =
        "This is a sample paragraph to demonstrate the Treyonic rendering functionality.";

    treyonic t(
        1,      // startRow
        1,      // startCol
        text,   // paragraph
        10,     // givenRows   (minimum 10)
        20,     // givenCols   (minimum 20)
        true    // forceGivenDimensions
    );

    return t.render();
}
```

### Constructor parameters

| Parameter | Meaning |
|---|---|
| `row`, `col` | Top‑left corner of the render rectangle (1‑based, ANSI cursor coordinates). |
| `peragraph` | The text to render. |
| `givenRows`, `givenCols` | Fallback / forced rectangle size. Must be ≥ 10 × 20. |
| `forceGivenDimensions` | `true` → always use `givenRows`/`givenCols`, ignoring the live terminal size. `false` → use the live terminal size, falling back to the given dimensions if the probe fails. |

### `render()`

Returns `0` on success, `-1` on failure (uninitialized, paragraph too long for the rectangle, etc.). All errors go to `stderr` with a `[Treyonic]` prefix.

---

## Platform support

| Platform | Terminal size probe | ANSI output |
|---|---|---|
| Linux | `ioctl(TIOCGWINSZ)` | ✔ |
| macOS | `ioctl(TIOCGWINSZ)` | ✔ |
| Windows 10+ | `GetConsoleScreenBufferInfo` | ✔ (VT processing enabled in Windows Terminal / modern conhost) |
| Other | falls back to `givenRows` / `givenCols` | ✔ if the terminal understands ANSI |

Anything else (`#else`) compiles with a warning and uses the given dimensions. If you want full coverage on legacy Windows consoles you'd add `SetConsoleMode(..., ENABLE_VIRTUAL_TERMINAL_PROCESSING)` in the constructor — the rendering logic itself is unchanged.

Build:

```sh
g++     -std=c++17 -Wall -Wextra -O2 treyonic.cpp -o treyonic     # Linux / macOS
clang++ -std=c++17 -Wall -Wextra -O2 treyonic.cpp -o treyonic
cl      /std:c++17 /W4 /O2 treyonic.cpp                            # MSVC
```

---

## Design notes

### Two‑pass validation

`render()` walks the word list twice:

1. **Pass 1 — layout only.** Simulates wrapping and column/row arithmetic using the *visible* length of each word. If anything would exceed `terminalCols` or `terminalRows`, it aborts with an error **before printing a single byte**.
2. **Pass 2 — render.** Applies `transformize` (which injects ANSI escapes) and then prints each word at an explicit cursor position.

This is why the error message appears *before* any output — overflow is detected by simulation, not by letting the cursor run off the bottom.

### Visible length matters

`transformize` adds exactly 8 bytes of escape overhead (`\033[1m` + `\033[0m`) per word. If column math used `word.length()` **after** transformize, every word would be counted as 8 columns too wide and wrapping would be wrong. The current code sidesteps this by:

- doing all layout math in **Pass 1** on the raw (pre‑transform) word, and
- doing all printing in **Pass 2** at explicit cursor positions, so the terminal's own wrap never affects geometry.

If you later change `transformize` to emit *multiple* bold sequences (e.g. per‑letter bolding), revisit Pass 1's `visibleLen = word.length()` — it will no longer equal the on‑screen width. Add an ANSI‑stripping helper at that point.

### Why explicit cursor moves

`std::cout << word << " "` relies on the terminal's auto‑wrap, which behaves differently across emulators (some wrap on the last column, some on the next character). Positioning each word with `\033[row;colH` removes that ambiguity and makes the rectangle exact on every terminal.

### Consecutive spaces

The word splitter skips empty tokens (`if (j > i)`) so runs of spaces in the input don't produce phantom zero‑width words that throw off column math.

---

## Known limitations

- **Bold is a boolean SGR attribute.** `\033[1m` is idempotent — stacking it does not produce “more bold”. The 40% rule uses it once, which is what real bionic reading does.
- **ASCII‑centric width.** Wide characters (CJK, emoji) count as 1 byte in `word.length()` but occupy 2 terminal cells. For full correctness you'd need `wcwidth`. The current code is correct for ASCII and Latin‑1.
- **Trailing space after the last word.** Harmless in practice, but if you're diffing terminal output byte‑for‑byte, trim it.
- **No reflow on resize.** One‑shot renderer: construct, call `render()`, exit.

---

## License

MIT — do whatever you want.