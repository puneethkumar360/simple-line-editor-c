# Line Editor commands

Line numbers start at 1. Commands are lowercase single letters.

| Command | Meaning | Example |
| --- | --- | --- |
| `i N TEXT` | Insert before N; N = count + 1 appends | `i 1 Hello world` |
| `d N` | Delete existing line N | `d 2` |
| `p` | Print the full document with line numbers | `p` |
| `w PATH` | Save all lines; overwrite destination | `w notes.txt` |
| `o PATH` | Load a file and replace current content | `o notes.txt` |
| `f TEXT` | Search for a case-sensitive substring | `f world` |
| `c` | Count lines and whitespace-separated words | `c` |
| `h` | Show command help | `h` |
| `q` | Exit without automatically saving | `q` |

To insert an empty line, use `i 1` (or any valid insert position). One separator after N is removed; further spaces are preserved. Paths may contain spaces; enter them without quotation marks. Leading spaces in paths/search text are skipped. Maximum: 1000 lines, 1000 bytes per line. A failed load preserves the current document. Successful open replaces it, and quit discards it; save beforehand. File input normalizes CRLF and accepts a final line without a newline. Saving adds a newline after every line.

## Example

```text
i 1 Portfolio Building
i 2 Learning C
i 2 Inserted in the middle
p
d 2
f Learning
c
w notes.txt
o notes.txt
p
q
```

Expected final content: line 1 `Portfolio Building`, line 2 `Learning C`; 2 lines and 4 words.

Build: `gcc -std=c11 -Wall -Wextra -Wpedantic -O2 line_editor.c -o line_editor`.
Run `./line_editor`, or `./line_editor notes.txt` to load at startup.
