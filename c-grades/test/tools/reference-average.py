#!/usr/bin/env python3
"""Independent reference implementation of the weighted average of the best
grades, used to cross-check the C implementation.

Usage: reference-average.py grades.csv   -> prints one "id average" per student
       reference-average.py --check grades.csv output.csv
"""
import csv
import sys
from fractions import Fraction


def read(path):
    with open(path, newline="") as stream:
        rows = [row for row in csv.reader(stream) if row]
    coefficients = [Fraction(c) for c in rows[1][1:-1]]
    max_weight = Fraction(rows[1][-1])
    students = []
    for row in rows[2:]:
        grades = [Fraction(g) if g.strip() else Fraction(0) for g in row[1:-1]]
        students.append((row[0], grades))
    return coefficients, max_weight, students


def average(coefficients, max_weight, grades):
    # Sort by decreasing grade, then by increasing index.
    order = sorted(range(len(grades)), key=lambda i: (-grades[i], i))
    remaining, total, weighted = max_weight, Fraction(0), Fraction(0)
    for i in order:
        weight = min(coefficients[i], remaining)
        if weight <= 0:
            break
        weighted += weight * grades[i]
        total += weight
        remaining -= weight
    return weighted / total


def main():
    check = sys.argv[1] == "--check"
    path = sys.argv[2] if check else sys.argv[1]
    coefficients, max_weight, students = read(path)
    expected = [(i, float(average(coefficients, max_weight, g))) for i, g in students]
    if not check:
        for identifier, value in expected:
            print(identifier, "%.2f" % value)
        return 0
    with open(sys.argv[3], newline="") as stream:
        rows = [row for row in csv.reader(stream) if row][2:]
    if len(rows) != len(expected):
        print("number of students differs")
        return 1
    for row, (identifier, value) in zip(rows, expected):
        if row[0] != identifier or abs(float(row[-1]) - value) > 0.00500001:
            print("mismatch for", identifier, row[-1], "expected", value)
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
