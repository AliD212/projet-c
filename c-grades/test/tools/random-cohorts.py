#!/usr/bin/env python3
"""Generates random cohorts (many ties, absent grades, decimal coefficients and
maximal weights), runs grades-average on them and compares the result with the
independent Python implementation of reference-average.py.

Usage: random-cohorts.py grades-average reference-average.py workdir
"""
import os
import random
import subprocess
import sys


def main():
    program, reference, workdir = sys.argv[1:4]
    os.makedirs(workdir, exist_ok=True)
    rng = random.Random(20261211)
    for case in range(150):
        count = rng.randint(1, 9)
        coefficients = [rng.randint(1, 12) / 4 for _ in range(count)]
        max_weight = rng.randint(1, 60) / 4
        lines = ["student," + ",".join("G%d" % i for i in range(count)) + ",average",
                 "coefficient," + ",".join(repr(c) for c in coefficients) + "," + repr(max_weight)]
        for student in range(rng.randint(1, 8)):
            grades = ["" if rng.random() < 0.2 else repr(rng.randint(0, 8) * 2.5)
                      for _ in range(count)]
            lines.append("%d,%s," % (student + 1, ",".join(grades)))
        source = os.path.join(workdir, "case%d.csv" % case)
        output = os.path.join(workdir, "case%d-out.csv" % case)
        with open(source, "w") as stream:
            stream.write("\n".join(lines) + "\n")
        subprocess.run([program, source, output], check=True)
        result = subprocess.run([sys.executable, reference, "--check", source, output],
                                capture_output=True, text=True)
        if result.returncode != 0:
            print("case", case, "failed:\n" + result.stdout + result.stderr)
            print(open(source).read())
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
