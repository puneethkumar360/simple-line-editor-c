"""Compile and verify the actual C executable, using only the standard library."""
from pathlib import Path
import random
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class EditorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        cls.exe = Path(cls.temp.name) / "line_editor"
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
                        str(ROOT / "line_editor.c"), "-o", str(cls.exe)], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def run_editor(self, commands, *args):
        result = subprocess.run([str(self.exe), *map(str, args)], input=commands,
                                text=True, capture_output=True, timeout=10)
        self.assertEqual(result.returncode, 0, result.stderr)
        return result.stdout

    def test_empty_and_only_line(self):
        output = self.run_editor("p\nd 1\ni 1 only\nd 1\nc\np\nq\n")
        self.assertIn("Error: no line", output)
        self.assertIn("Lines: 0 | Words: 0", output)
        self.assertEqual(output.count("(empty document)"), 2)

    def test_random_edits_against_reference_list(self):
        rng, reference, commands = random.Random(311), [], []
        for index in range(500):
            if not reference or rng.random() < 0.6:
                position = rng.randrange(len(reference) + 1)
                text = f"entry_{index}"
                reference.insert(position, text)
                commands.append(f"i {position + 1} {text}")
            else:
                position = rng.randrange(len(reference))
                reference.pop(position)
                commands.append(f"d {position + 1}")
        output = self.run_editor("\n".join(commands + ["p", "q", ""]))
        lines = re.findall(r"(?:editor> )?(\d+): ([^\n]*)", output)
        self.assertEqual(lines, [(str(i + 1), value) for i, value in enumerate(reference)])

    def test_invalid_commands_preserve_document(self):
        output = self.run_editor("i 1 keep\ni 0 bad\ni -1 bad\ni nope\ni 9 bad\nd 2\n"
                                 "d 1 extra\ni 9999999999999999999999 x\ni 1x bad\nprint\np extra\np\nq\n")
        self.assertIn("1: keep", output)
        self.assertEqual(output.count("Deleted line"), 0)
        self.assertGreaterEqual(output.count("Error:"), 10)

    def test_persistence_and_startup(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "file with spaces.txt"
            output = self.run_editor(f"i 1 alpha\ni 2\ni 3 beta\nw {path}\nd 1\no {path}\np\nq\n")
            self.assertEqual(path.read_text(), "alpha\n\nbeta\n")
            self.assertIn("3: beta", output)
            self.assertIn("3: beta", self.run_editor("p\nq\n", path))

    def test_bad_load_is_transactional(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "too-long.txt"
            path.write_text("first\n" + "x" * 1001 + "\n")
            output = self.run_editor(f"i 1 keep\no {path}\no {path}.missing\np\nq\n")
            self.assertIn("document unchanged", output)
            self.assertIn("1: keep", output)
            self.assertNotIn("1: first", output)

    def test_capacity_and_long_input(self):
        commands = [f"i {i} x" for i in range(1, 1001)]
        output = self.run_editor("\n".join(commands + ["i 1001 overflow", "c", "q", ""]))
        self.assertIn("capacity exceeded", output)
        self.assertIn("Lines: 1000 | Words: 1000", output)
        output = self.run_editor("i 1 " + "x" * 1000 + "\ni 2 " + "z" * 1001 + "\n" +
                                 "x" * 2000 + "\nc\nq\n")
        self.assertIn("Lines: 1 | Words: 1", output)
        self.assertIn("input too long", output)

    def test_search_and_count(self):
        output = self.run_editor("i 1 Hello world\ni 2\ni 3 hello again\nf Hello\nf absent\nc\nq\n")
        self.assertIn("Matching lines: 1", output)
        self.assertIn("Matching lines: 0", output)
        self.assertIn("Lines: 3 | Words: 4", output)

    def test_crlf_and_no_final_newline(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "windows.txt"
            path.write_bytes(b"one\r\n\r\nthree")
            output = self.run_editor("p\nc\nq\n", path)
            self.assertIn("3: three", output)
            self.assertIn("Lines: 3 | Words: 2", output)


if __name__ == "__main__":
    unittest.main(verbosity=2)
