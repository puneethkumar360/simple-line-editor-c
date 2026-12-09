# Typed design guide - review, then write your own paper design

Author: Puneeth Kumar V. This guide does not establish that a paper design was made before coding. The paper design and handwritten core logic remain separate activity requirements.

## Representation

`Document` contains `char *lines[1000]` and a line count. Each occupied pointer owns a string allocated on the heap. Array indexes start at 0; commands use line numbers starting at 1.

Invariants: 0 <= count <= 1000; occupied entries own valid null-terminated strings; lines beyond count are never read; each line has at most 1000 bytes.

Compared with a linked list, this design offers direct line indexing and a simple display loop. Insert and delete shift pointers, taking O(L) time. A linked list avoids shifting once a node is located but locating a numbered line still takes O(L), and nodes need extra links. The fixed pointer capacity is acceptable for a small teaching editor and makes capacity checks explicit.

## Core logic to understand and handwrite

```text
INSERT(position, text):
    reject position outside [1, count+1], full document, or long text
    allocate a copy of text; stop safely if allocation fails
    for index from count down to position:
        lines[index] = lines[index-1]
    lines[position-1] = copy
    count = count + 1

DELETE(position):
    reject position outside [1, count]
    free lines[position-1]
    for index from position to count-1:
        lines[index-1] = lines[index]
    count = count - 1

DISPLAY:
    if count is zero: print empty-document message
    otherwise for index from 0 to count-1:
        print index+1 and lines[index]
```

## File flow and error handling

Save iterates over lines and checks write/close errors. Load builds a temporary document first. Only a successful read and close replace the current document; failure frees the temporary document. Every owned string is freed on deletion, replacement, or exit.

## Small test plan for your paper

1. Display an empty document, then delete line 1: safe error.
2. Insert first, middle, and last lines; confirm shifting.
3. Delete the only line; count returns to zero.
4. Try negative, zero, nonnumeric, and excessive positions.
5. Save, reopen, and compare; also try a missing file.
6. Search existing/missing text; count words across blank lines.
