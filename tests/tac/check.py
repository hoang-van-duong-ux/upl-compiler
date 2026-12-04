"""Run from any directory with Python 3 after building upl."""
import operator
import os
import subprocess
import tempfile
from pathlib import Path

here = Path(__file__).resolve().parent
root = here.parents[1]
sample = root / "samples/control"
exe = root / "build/bin" / ("upl.exe" if os.name == "nt" else "upl")


def compile_tac(path):
    return subprocess.run([str(exe), "--tac", str(path)], capture_output=True, text=True)


def execute(code):
    lines = code.splitlines()
    labels = {line[:-1]: i for i, line in enumerate(lines) if line.endswith(":")}
    ops = {"+": operator.add, "*": operator.mul, ">": operator.gt,
           ">=": operator.ge, "==": operator.eq}
    values = {"true": True, "false": False}
    output = []

    def read(token):
        return int(token) if token.isdecimal() else values[token]

    pc = 0
    for _ in range(1000):
        if pc == len(lines):
            return output
        fields = lines[pc].split()
        pc += 1
        if fields[0].endswith(":"):
            continue
        if fields[0] == "goto":
            pc = labels[fields[1]]
        elif fields[0] == "ifFalse":
            if not read(fields[1]):
                pc = labels[fields[3]]
        elif fields[0] == "print":
            output.append(str(read(fields[1])).lower())
        else:
            assert fields[1] == "="
            value = read(fields[2])
            if len(fields) == 5:
                value = ops[fields[3]](value, read(fields[4]))
            values[fields[0]] = value
    raise AssertionError("TAC execution exceeded the step limit")


result = compile_tac(sample / "control.upl")
assert result.returncode == 0, result.stderr
assert result.stdout == (sample / "control.tac").read_text()
assert execute(result.stdout) == (sample / "expected.txt").read_text().splitlines()
with tempfile.TemporaryDirectory() as directory:
    source = Path(directory) / "case.upl"
    for body, expected in [
        ("", ""),
        ("for (;;) {}", "L0:\ngoto L0\n"),
    ]:
        source.write_text(f"begin {body} end")
        result = compile_tac(source)
        assert result.returncode == 0 and result.stdout == expected, result
    source.write_text("begin bool b=true; for (;b;) { print(b); b=false; } end")
    result = compile_tac(source)
    assert result.returncode == 0 and execute(result.stdout) == ["true"]
for source in [root / "tests/semantic/errors.upl", *sorted((root / "examples").glob("ex[3-6]*.upl"))]:
    result = compile_tac(source)
    assert result.returncode == 1 and result.stderr and not result.stdout, source

print("Passed TAC export, execution, optional loop clauses and invalid inputs.")
