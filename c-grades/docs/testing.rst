Tests
=====

``make test`` runs about 110 tests; with valgrind installed each one runs a
second time under valgrind (about 220 results).

Unit tests (``test/grades``)
----------------------------

Written with ``assert`` as in the practical work (``#undef NDEBUG`` at the
beginning of each file so that the checks stay active).

=============================  ================================================
File                           What it checks
=============================  ================================================
``test-init-finish``           nested init / finish of every module
``test-allocator``             replacement of the allocation functions
``test-text-buffer``           growth, lines (LF, CRLF, no end of line, NUL)
``test-scale``                 creation, accessors, modifiers, copy, clone,
                               equality
``test-scale-io``              ``to_string``, binary round trip, truncated and
                               invalid binary data
``test-student``               absent grades, by index and by label,
                               compatibility
``test-student-io``            copy, clone, ``to_string``, binary I/O
``test-average``               averages computed by hand: example of the
                               subject, :math:`C` above the total, below the
                               smallest coefficient, equal to an exact sum,
                               ties, absent grades, decimals, one grade, the
                               scale of the final evaluation
``test-average-random``        5000 random cases against a ``qsort``
                               implementation
``test-cohort``                add, find, average, copy, clone, binary I/O
``test-histogram``             classes, bounds, maximum in the last class,
                               values outside, copy
``test-csv-read``              valid files (optional cells, CRLF, leading
                               zeros, one grade, 12 grades, ...)
``test-csv-errors``            each invalid file and its message
``test-csv-write``             exact output, identity of the written files,
                               round trip
``test-svg``                   structure of the document, one ``<rect>`` per
                               class, proportional heights, escaping, axes
``test-preconditions``         every ``assert`` really stops the program
                               (child processes; skipped in ``Release``)
``test-*-alloc-failure``       every allocation failing in turn (scale,
                               student, cohort, histogram, CSV)
=============================  ================================================

Tests of the applications (``test/apps``)
-----------------------------------------

Run by ``run-app-test.cmake``: status, ``stderr`` (regular expression),
``stdout`` and produced files are compared with the reference files of
``test/apps/expected``; the SVG files are checked with ``xmllint`` (valid
XML).

* ``grades-average``: example of the subject, standard input/output, every
  valid file (compared with a reference file **and** with the independent
  Python implementation), in-place use, 20 invalid files (one for each error of
  the subject and some more), missing file, unreadable file, unwritable output,
  usage errors; 150 random cohorts;
* ``grades-display``: several students (ties, absent grades, ``C`` below the
  smallest coefficient, decimals), unknown student, invalid and missing file;
* ``grades-convert``: CSV → binary → CSV round trip for 9 files (identity),
  binary → binary, invalid CSV, invalid binary file, wrong extension;
* ``grades-histogram``: 1 class, 4, 10, 1000 classes, superimposed columns, all
  the columns, standard output, invalid number of classes, unknown column.

Test data (``test/data``)
-------------------------

``valid/`` holds the border cases requested by the subject (one student,
:math:`C` above the total / below the smallest coefficient / equal to an exact
sum, absent grades, ties, decimal coefficients) and others (CRLF, no end of
line, optional cells empty, one grade, 12 grades, extreme grades).
``invalid/`` holds one file per error (see :doc:`formats`).

How the expected results were obtained
--------------------------------------

The reference files were produced by the applications **after** the results had
been checked: by hand for the examples of the subject, and by the independent
implementation ``test/tools/reference-average.py`` (Python,
:py:class:`fractions.Fraction`) for all the averages. The tests keep running
this cross-check, so the reference files are not the only evidence.
