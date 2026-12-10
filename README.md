# Simple Line Editor in C

Author / single-member team: Puneeth Kumar V

## Implemented features

- Insert, delete, and display numbered lines.
- Save a text file, open one during a session, or load one on startup.
- Bonus: case-sensitive search; line and word counts.
- Invalid commands, invalid positions, overlong lines, capacity limits, and file errors are handled.

## Compile and run

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 line_editor.c -o line_editor
./line_editor
./line_editor existing.txt
```

See `HELP.md` for all commands. Text is stored as an array of pointers to separately allocated strings. This makes display and indexing simple; insert and delete shift pointers. Limits: 1000 lines, 1000 bytes per line. Input is ordinary text without embedded NUL bytes. CRLF is normalized on input, and saved lines end with a newline. Unsaved edits are discarded by open or quit; save first. Saving overwrites the destination and is not transactional.

## Design and complexity

Let L be the line count and K the inserted line length. Insert takes O(L + K); delete O(L); display O(total text size). The document uses O(total text size + MAX_LINES) storage. Search scans the text using the C library substring routine; its worst case depends on text and pattern length.

`DESIGN_GUIDE.md` explains the data structure and core pseudocode. It is a typed guide prepared with code assistance, not a photograph of a prior handwritten design. The activity separately requires your own paper design and handwritten core logic; write and photograph that yourself. Review and understand the code before submission.

## Verification

From this folder, run `python3 tests/test_editor.py`. The tests compile the C source, compare randomized editing operations against a Python reference list, and check persistence, boundary positions, capacity limits, and malformed input.

## Repository

https://github.com/puneethkumar360/simple-line-editor-c

## Live GitHub terminal demonstration

[Successful build, 8 tests, and actual terminal demo](https://github.com/puneethkumar360/simple-line-editor-c/actions/runs/48518165718/job/149053591462).

The GitHub Actions workflow compiles the C11 source with warnings treated as errors, executes the verification suite, and runs `./line_editor < examples/demo.commands`. The demonstration inserts, displays and deletes lines, searches, counts, saves and reloads a file, and handles an invalid deletion.

![Actual successful terminal demonstration](evidence/Activity_7_GitHub_Terminal_Demo.png)

The screenshot is from the live GitHub Actions job. It proves program execution; it does not replace the required handwritten design photo.
