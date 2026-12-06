c-grades
========

A C library and four applications that compute the **weighted average of the
best grades** of students from CSV files, convert them to a binary format and
draw histograms as SVG files.

Project of *Programmation impérative (novice)*, L2 Informatique, La Rochelle
Université, 2026-2027.

.. code-block:: console

   $ grades-average grades.csv average.csv
   $ grades-display grades.csv 21000001
   Student(21000001): CC1=12.00(0.50) Exam=14.50(3.00) Project=16.00(2.50) -> 14.92
   $ grades-convert grades.csv grades.dat
   $ grades-convert grades.dat grades.csv
   $ grades-histogram grades.csv Exam 10 exam.svg

Quick start
-----------

.. code-block:: console

   $ mkdir -p build
   $ cd build
   $ cmake ../src
   $ make
   $ make test
   $ make docs        # open build/docs/html/index.html
   $ make install     # into ~/.local (or -DCMAKE_INSTALL_PREFIX=...)

Requirements: a C11 compiler and CMake 3.5+. Optional (detected
automatically): valgrind (every test also runs under valgrind), doxygen,
sphinx, breathe and sphinx_rtd_theme for ``make docs`` (``pip install -r
docs/requirements.txt``), xmllint and python3 (extra checks), clang-format,
cclint, cppcheck, flawfinder, lcov.

Layout
------

======================  ====================================================
``src/``                ``CMakeLists.txt`` (entry point of the build) and
                        ``Doxyfile``
``src/grades/``         library and applications (``.c``, ``.h``, ``.inc``)
``test/grades/``        unit tests
``test/apps/``          tests of the applications, reference files
``test/data/``          valid and invalid CSV files
``test/tools/``         independent Python implementation (cross-check)
``cmake/``              CMake modules
``docs/``               Sphinx documentation
======================  ====================================================

Documentation
-------------

``make docs`` builds the documentation site in ``build/docs/html``: overview,
architecture, data structures, memory management, algorithm, file formats,
applications, tests, difficulties and limits, and the API reference.

Useful options
--------------

``-DUSE_VALGRIND=OFF`` (faster tests), ``-DCMAKE_BUILD_TYPE=Release``,
``-DRUN_CPPCHECK=ON``, ``-DBUILD_COVERAGE=ON`` then ``make coverage`` /
``make html-coverage``, ``-DGRADES_TRACE=ON``. Other targets: ``make
clang-format``, ``make cclint``, ``make flawfinder``, ``make package``.

License
-------

BSD 3-Clause License, see ``LICENSE``.
