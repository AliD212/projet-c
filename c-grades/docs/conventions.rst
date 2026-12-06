Conventions
===========

The conventions of the subject are applied everywhere.

========================  ====================================================
Rule                      Application
========================  ====================================================
Language                  code, comments, messages and documentation are in
                          English
Files                     lowercase, words separated by ``-``
                          (``text-buffer.c``), ``.c`` / ``.h`` / ``.inc``
Types                     ``Scale``, ``TextBuffer``; structures ``_Scale``
Macros                    ``GRADES_MAX_COLUMNS``, ``STUDENT_ABSENT``
Variables, functions      ``snake_case``, prefixed by the module
                          (``student_get_grade``)
Include guards            ``GRADES_SCALE_H_`` (path from ``src``)
Order of includes         own header; C standard headers; other libraries;
                          headers of the project; ``.inc`` files; one blank
                          line between the groups
Indentation               Google style (``make clang-format``, the
                          ``.clang-format`` file keeps the groups of includes)
Encapsulation             fields of the structures in ``.inc`` files
Documentation             Doxygen comments on every public function,
                          Sphinx site
Tests                     unit tests, valgrind, tests of the applications
========================  ====================================================

``make cclint`` checks the style (no warning), ``make flawfinder`` analyses the
code (no hit of level 3 or more) and ``-DRUN_CPPCHECK=ON`` runs cppcheck during
the build (no warning).

Two points where we went beyond the practical work, because they bring a real
benefit: ``bool``/``stdbool.h`` for the tests of success, and ``const`` on the
parameters that are only read.
