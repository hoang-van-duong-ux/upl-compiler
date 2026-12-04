# Run with Python 3 after building upl from the project root.
from pathlib import Path
import os
import subprocess

root = Path(__file__).resolve().parents[2]
upl = root / "build/bin" / ("upl.exe" if os.name == "nt" else "upl")

def run(name, *options):
    return subprocess.run([str(upl), *options, str(root / name)],
                          capture_output=True, text=True, check=False)

valid = run("tests/semantic/valid.upl", "--check")
assert valid.returncode == 0 and not valid.stderr, valid.stderr
bad = run("tests/semantic/errors.upl", "--check")
expected = [
    (2, "'a' expects int, got bool"), (3, "first declared on line 2"),
    (4, "undeclared variable 'z'"), (5, "condition expects bool"),
    (5, "undeclared variable 'missing'"), (6, "operator '+'"),
    (7, "'b' expects bool"), (8, "operator '=='"),
    (9, "undeclared variable 'x'"), (10, "undeclared variable 'i'"),
    (11, "undeclared variable 'ok'"), (12, "undeclared variable 'self'"),
    (13, "condition expects bool"), (14, "condition expects bool"),
    (15, "undeclared variable 't'"), (16, "undeclared variable 'p'"),
    (16, "undeclared variable 'q'"), (17, "operator '>='"),
]
lines = bad.stderr.splitlines()
assert bad.returncode == 1 and len(lines) == len(expected), bad.stderr
for line, (number, message) in zip(lines, expected):
    assert f":{number}: semantic error:" in line and message in line, line

for path in sorted((root / "examples").glob("*.upl")):
    result = run(path, "--check")
    assert result.returncode == (0 if path.name.startswith("ex2_") else 1), path
    if path.name.startswith("ex1_"):
        assert "semantic error:" in result.stderr
        assert run(path).returncode == 0
    else:
        assert "semantic error:" not in result.stderr, path
print("Passed semantic fixtures and all six BTL01 regression examples.")
