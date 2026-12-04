"""Usage: python tests/jvm/check.py path/to/jasmin-all.jar"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
compiler = root / "build/bin" / ("upl.exe" if os.name == "nt" else "upl")
jar = Path(sys.argv[1]).resolve(strict=True)


def check(body, expected):
    with tempfile.TemporaryDirectory() as directory:
        work = Path(directory)
        source = work / "case.upl"
        source.write_text(body, encoding="ascii")
        code = subprocess.check_output([str(compiler), "--jasmin", str(source)])
        assembly = work / "UplMain.j"
        assembly.write_bytes(code)
        subprocess.run(["java", "-jar", str(jar), "-d", directory, str(assembly)],
                       check=True, timeout=30)
        assert (work / "UplMain.class").is_file()
        output = subprocess.check_output(["java", "-Xverify:all", "-cp", directory, "UplMain"],
                                         text=True, timeout=15)
        assert output.splitlines() == expected, output


for sample_name, filename in [("control", "control.upl"), ("shadow_do", "shadow_do.upl")]:
    sample = root / "samples" / sample_name
    check((sample / filename).read_text(), (sample / "expected.txt").read_text().splitlines())
check("begin do { print(7); } while (false); end", ["7"])
check("begin end", [])
check("begin bool b; int n; print(b); print(n); print(4>=4); print(3>=4); "
      "print(4>4); print(false==false); print(2147483647+1); end",
      ["false", "0", "true", "false", "false", "true", "-2147483648"])
check("begin " + " ".join(f"int x{i}={i};" for i in range(260))
      + " print(x259+1); end", ["260"])
bad = subprocess.run([str(compiler), "--jasmin", str(root / "tests/semantic/errors.upl")],
                     capture_output=True)
assert bad.returncode == 1 and not bad.stdout and b"semantic error" in bad.stderr
print("Passed JVM verification/output for 6 programs and rejected invalid UPL.")
