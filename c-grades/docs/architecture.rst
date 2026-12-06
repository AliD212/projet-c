Architecture
============

Modules
-------

.. code-block:: text

   grades.h ── allocators, limits, init/finish, binary helpers
      │
      ├─ text-buffer ── growable string (lines of CSV, *_to_string)
      │
      ├─ scale ───────── labels, coefficients, maximal weight, CSV cells
      │     │
      │     └─ student ── number, grades (absent allowed), average
      │            │
      │            └─ cohort ── a scale + students, binary I/O
      │                   │
      │                   └─ csv ── reading/writing scale and cohort
      │
      └─ histogram ─────── classes and frequencies
            │
            └─ svg ─────── drawing of one or several histograms

   grades-average / grades-display / grades-convert / grades-histogram
      use app-utils (opening files, messages) and the modules above.

Each module is a pair ``name.h`` (public API, documented with Doxygen) and
``name.c``; the definition of its structure is in a private ``name.inc``.

Data structures
---------------

The structures follow the way ``fraction`` was written in the practical
work: the header only contains ``typedef struct _Name Name;``, the fields are
defined in a ``.inc`` file that only the ``.c`` file of the module includes.
A user of the library cannot reach the fields, so the invariants of each type
always hold:

``Scale``
   ``count`` (at least 1), ``labels`` (``char *`` array), ``coefficients``
   (``double`` array, all finite and strictly positive), ``max_weight``
   (finite, strictly positive) and the three optional CSV cells.

``Student``
   ``id`` (a string: a student number keeps its leading zeros), ``count`` and
   ``grades`` (``double`` array). An *absent* grade is stored as NaN: the
   array stays a flat array and the information "absent" survives a binary or
   CSV round trip, which a stored ``0`` could not do. NaN never leaks out of
   the module: ``student_get_grade`` returns ``0`` for an absent grade,
   ``student_is_present`` tells them apart.

``Cohort``
   a ``Scale`` and a growing array of ``Student *``. The cohort *owns* what it
   contains (the scale given to ``cohort_create`` and the students given to
   ``cohort_add`` are cloned), so there is no sharing and no dangling pointer.
   Every student of a cohort is compatible with its scale.

``Histogram``
   ``min``, ``max``, ``classes``, ``total`` and the array of frequencies.
   Classes are ``[lower, upper)``, the last one is closed.

``TextBuffer``
   a string, its length and its capacity; it doubles when full.

Why a student does not know its labels
--------------------------------------

The labels and the coefficients are the same for all the students of a
cohort: storing them in each student would duplicate them and let them
diverge. The functions that need them take the ``Scale`` as an argument
(``student_get_grade_by_label``, ``student_average``, ...), and
``student_is_compatible`` checks that a student fits a scale.

Function families
-----------------

The families of functions of the practical work are kept, for every type:

``init`` / ``finish``
   see :doc:`memory`.
``create``, ``create_full``, ``fill_full``
   ``fill_full`` fills an existing object, ``create_full`` allocates then
   fills it.
``destroy``
   releases an object (``NULL`` is accepted).
``copy`` / ``clone``
   ``copy(dest, src)`` copies into an existing object, ``clone(src)`` allocates
   a copy.
``get_*`` / ``set_*``
   accessors and modifiers (by index, and by label for the grades).
``to_string``
   see below.
``fwrite`` / ``fread``
   binary I/O, returning the object or ``NULL``.

``to_string`` returns a pointer to a buffer owned by the module (as
``fraction_to_string`` did), so that ``printf("%s", student_to_string(s))``
needs neither allocation nor release. As the size of the result is not
bounded, the buffer is a ``TextBuffer`` that grows; it is released by the
``finish`` function of the module. The result is valid until the next call.

Errors
------

* a *precondition* (valid index, valid value, non-null pointer, compatible
  student and scale, ...) is checked with ``assert``. It is a bug of the caller
  if it fails (disabled by ``-DNDEBUG`` as usual);
* a *runtime error* (allocation, input/output, format of a file) is
  reported by a return value: ``NULL`` for functions returning a pointer,
  ``false`` for functions returning ``bool``. This is documented in the
  header of each function. Reading functions never trust the data: they
  check them and return ``NULL`` (so a corrupted file cannot abort the program).

The CSV reader gives more than ``NULL``: it writes a message (line, column,
label, reason) in a buffer given by the caller, which the applications print on
``stderr``.
