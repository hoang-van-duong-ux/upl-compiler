"""Run the specification's section 6 cases and record per-stage evidence."""
import argparse
import json
import os
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[2]
compiler = root / "build/bin" / ("upl.exe" if os.name == "nt" else "upl")


def case(name, body, **expect):
    return name, "begin\n" + body + "\nend\n", expect


def cases():
    regressions = [
        {"errors": [":14: semantic error: operator '>'", ":34: semantic error: undeclared variable 'b'",
                    ":34: semantic error: duplicate declaration of 'x'"], "parse_ok": True},
        {"assemble_only": True},
        {"errors": [":2:13: syntax error, unexpected ';'", ":5:13: syntax error, unexpected '*'"]},
        {"errors": [":3:9: lexical error: invalid identifier", ":5:16: lexical error: illegal character"]},
        {"errors": [":3:5: lexical error: unterminated comment"]},
        {"errors": [":4:14: syntax error, unexpected end of file"]},
    ]
    for i, expect in enumerate(regressions, 1):
        path, = (root / "examples").glob(f"ex{i}_*.upl")
        yield path.stem, path.read_text(encoding="utf-8"), expect
    yield case("types", "int x; bool b; print(x); print(b); print(1+2*3); print(3>=3); print(true==false);",
               output=["0", "false", "7", "true", "false"])
    yield case("branches", "if(false) then {print(1);} if(false) then {print(2);} else {print(3);}", output=["3"])
    yield case("for", "for(int i=0; 3>i; i=i+1) {print(i);}", output=["0", "1", "2"])
    yield case("for_optional", "bool b=true; for(;b;) {print(1); b=false;}", output=["1"])
    yield case("for_ever", "for(;;) {}", assemble_only=True, tac=["L0:", "goto L0"])
    yield case("do", "int i=0; do {i=i+1; print(i);} while(2>i);", output=["1", "2"])
    yield case("for_scope", "for(int i=0; false;) {} print(i);",
               errors=[":2: semantic error: undeclared variable 'i'"], count=1)
    yield case("do_scope", "do {bool b=false;} while(b);",
               errors=[":2: semantic error: undeclared variable 'b'"], count=1)
    yield case("multiple", "int a=true;\nint a;\nz=2;\nif(1) then {}\nprint(false+1);",
               errors=[":2: semantic error: 'a' expects int", ":3: semantic error: duplicate declaration of 'a'",
                       ":4: semantic error: undeclared variable 'z'", ":5: semantic error: condition expects bool",
                       ":6: semantic error: operator '+'"], count=5)
    yield case("assignment_compare", "bool b; b=2; print(1==false); print(b>0);",
               errors=[":2: semantic error: 'b' expects bool", ":2: semantic error: operator '=='",
                       ":2: semantic error: operator '>'"], count=3)


def verify(work, jar, record):
    source = record["name"] + ".upl"
    (work / source).write_text(record["source"], encoding="utf-8")
    expected = record["expected"]

    def run(stage, args, code=0):
        result = subprocess.run(args, cwd=work, capture_output=True, text=True, timeout=30)
        record["stages"][stage] = dict(exit=result.returncode, stdout=result.stdout, stderr=result.stderr)
        if result.returncode != code:
            raise ValueError(f"{stage}: expected exit {code}, got {result.returncode}")
        return result

    if expected.get("parse_ok"):
        run("parse", [compiler, source])
    for stage, artifact in [("tac", "program.tac"), ("jasmin", "UplMain.j")]:
        invalid = "errors" in expected
        result = run(stage, [compiler, "--" + stage, source], 1 if invalid else 0)
        if invalid:
            if result.stdout or any(msg not in result.stderr for msg in expected["errors"]):
                raise ValueError(f"{stage}: unexpected output or missing diagnostic")
            if "count" in expected and result.stderr.count("semantic error:") != expected["count"]:
                raise ValueError(f"{stage}: wrong number of diagnostics")
        else:
            (work / artifact).write_text(result.stdout, encoding="ascii")
            if stage == "tac" and "tac" in expected and result.stdout.splitlines() != expected["tac"]:
                raise ValueError("Unexpected TAC back edge")
    if "errors" in expected:
        if set(work.iterdir()) != {work / source}:
            raise ValueError("Unexpected compiler artifact")
        return
    run("assemble", ["java", "-jar", jar, "-d", ".", "UplMain.j"])
    if not (work / "UplMain.class").is_file():
        raise ValueError("Assembler produced no class")
    if "output" in expected:
        result = run("jvm", ["java", "-Xverify:all", "-cp", ".", "UplMain"])
        if result.stdout.splitlines() != expected["output"]:
            raise ValueError("JVM stdout differs from expected output")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jar", type=Path)
    parser.add_argument("--report", type=Path, default=root / "build/section6.json")
    args = parser.parse_args()
    jar = args.jar.resolve(strict=True)
    records = []
    for name, source, expected in cases():
        record = dict(name=name, source=source, expected=expected, stages={})
        records.append(record)
        with tempfile.TemporaryDirectory() as folder:
            try:
                verify(Path(folder), jar, record)
                record["status"] = "PASS"
            except (ValueError, OSError, subprocess.TimeoutExpired) as error:
                record.update(status="FAIL", reason=str(error))
        print(record["status"], name, record.get("reason", ""))
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(records, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return int(any(r["status"] != "PASS" for r in records))


if __name__ == "__main__":
    raise SystemExit(main())
