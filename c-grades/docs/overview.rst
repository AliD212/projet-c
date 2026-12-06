Overview
========

Problem
-------

A grading scale gives a *label* and a *coefficient* to each grade, and a
*maximal weight* ``C``. The average of a student is the weighted average of its
**best** grades: the grades are sorted, their coefficients are accumulated
while the total stays below ``C``, and the grade that crosses ``C`` is kept
with a reduced coefficient (see :doc:`algorithm`).

This generalises the library ``student`` of the final evaluation, where the
five grades, their coefficients (1, 2, 2, 5, 5) and the weight kept (10 out of
15) were written in the code. Here:

* the number of grades is variable;
* coefficients, grades and the maximal weight are decimal numbers;
* the data are read from and written to CSV files;
* the structures use dynamic allocation.

What is provided
----------------

========================  ====================================================
Part                      Content
========================  ====================================================
Library ``grades``        scale, student, cohort, histogram, CSV, SVG, text
                          buffer (shared and static library, headers, pkg-config
                          and CMake package files)
``grades-average``        computes the averages of a CSV file
``grades-display``        shows the grades kept for one student
``grades-convert``        converts between CSV and binary files
``grades-histogram``      draws histograms as SVG (one column, several columns
                          superimposed, or all the columns)
Tests                     unit tests, tests of the applications, memory checks
Documentation             this site (``make docs``)
========================  ====================================================

Layout of the repository
------------------------

.. code-block:: text

   src/                  CMakeLists.txt (entry point), Doxyfile
   src/grades/           the library (.c, .h, .inc) and the applications
   test/grades/          unit tests (test-*.c)
   test/apps/            tests of the applications (CMake scripts, references)
   test/data/            valid and invalid CSV files
   test/tools/           independent Python implementation used to cross-check
   cmake/                CMake modules (valgrind, cclint, coverage, ...)
   docs/                 this documentation (Sphinx)
