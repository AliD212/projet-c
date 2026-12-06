Approach, difficulties and limits
=================================

Approach
--------

1. Study of the practical work (structures, ``init``/``finish``, ``create`` /
   ``copy`` / ``clone``, ``to_string``, allocation functions, tests with
   ``assert``), of the subject and of the answers of the teacher, and of the
   ``c-arithmetic`` project (CMake, tests, valgrind, Sphinx/Doxygen).
2. Design of the data structures (see :doc:`architecture`), then of the
   algorithm of the average (see :doc:`algorithm`) with its border cases.
3. Library, then applications, then tests, then documentation.

Points that required a decision
-------------------------------

* **Entry point of CMake.** The subject runs ``cmake ../src`` from
  ``build/``, so ``src/CMakeLists.txt`` is the top level project and it adds
  ``test/`` and ``docs/`` located next to ``src/``. A tiny ``CMakeLists.txt`` at
  the root also allows ``cmake ..``.
* **Absent grades.** They count as 0 *and* remain empty in the output. A NaN
  inside the private array carries the information.
* **Student number as a string.** A number may start with zeros, and the
  CSV round trip must not change it.
* **Optional cells.** Kept in the scale and written back identically.
* **Binary format.** Stores the scale and the students (the format of a
  student alone is "number, count, grades"); the averages are derived data and
  are not stored.
* **No sort in the average.** See :doc:`algorithm`: no allocation, so no
  failure possible in the computation.
* **Default prefix of the installation.** ``~/.local``, so that ``make
  install`` works without privilege.
* **valgrind on by default** when it is installed. Use ``-DUSE_VALGRIND=OFF``
  to run the tests faster.

Difficulties
------------

* Decimal coefficients: ``0.1 + 0.2`` is not exactly ``0.3``. Without a
  tolerance a grade could get a coefficient of about :math:`10^{-17}` instead of
  being discarded. The remaining weight is compared with a tolerance.
* Strict reading of numbers: ``strtod`` accepts ``nan``, ``inf`` and
  hexadecimal numbers, so the format is checked first.
* Leaks on error paths: solved by building aside then replacing, and by
  checking every path with the failing allocator (a leak found this way is
  invisible to a normal run).
* Making ``make test`` reliable: the tests of the applications are written
  as CMake scripts (no dependency on a shell), and the tests of the
  preconditions use ``fork``.

Limits and what does not work
-----------------------------

* The binary format is not portable between machines with different byte
  order or ``double`` representation.
* The averages present in a CSV file given to ``grades-convert`` are not
  kept (the last column is empty after the conversion).
* The CSV format has no quoting: labels cannot contain commas.
* The numbers of a CSV file are written back with at most 15 significant
  digits and without the zeros that were useless in the original (``9.50``
  becomes ``9.5``): the *values* are preserved.
* ``student_average`` costs :math:`O(k m)`: it is meant for scales of a few
  columns, not for thousands.
* ``to_string`` buffers are shared by all the calls of a module (as in the
  practical work): two calls of the same function in one ``printf`` give the
  same text twice.
* The code is not thread-safe (``to_string`` buffers, ``init`` counters).
* ``test-preconditions`` uses ``fork`` and is only available on POSIX
  systems.
