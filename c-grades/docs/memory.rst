Memory management
=================

Allocation functions
--------------------

Every allocation of the library goes through three function pointers declared
in ``grades.h`` (exercise 23 of the practical work applied to the whole
library): ``grades_malloc``, ``grades_realloc`` and ``grades_free``. They
default to ``malloc``, ``realloc`` and ``free``. ``grades_strdup`` is a
``strdup`` built on them.

This is used by the tests to count the blocks and to make the *n*-th
allocation fail (see :doc:`testing`).

Ownership rules
---------------

* ``create*`` / ``clone`` return an object that the caller destroys with
  ``destroy`` of the same module;
* ``get_*`` return pointers into the object (labels, student number, student of
  a cohort, scale of a cohort): the caller must not release them, and they are
  valid until the object is modified or destroyed;
* a cohort owns its scale and its students (everything is cloned when
  entering);
* ``to_string`` returns a buffer owned by the module.

Error paths without leak
------------------------

Functions that modify an existing object (``copy``, ``fill_full``, ``fread``,
``set_*``) first **build the new content aside**, and replace the old content
only when everything succeeded. If an allocation fails the destination is
unchanged and nothing leaks. The same pattern is used in all the modules:

.. code-block:: c

   Scale built;
   if (!build_fields(&built, ...)) {
     return NULL;              /* dest untouched, build_fields cleaned up */
   }
   release_fields(dest);       /* old content */
   *dest = built;              /* new content */

A partially built object is cleaned by a function that accepts every pointer
being ``NULL`` or valid (``release_fields``). The CSV reader keeps every
resource it allocates in one structure that is released at the end whatever
the way the reading stops, so there is no resource to track in each of the
error branches.

init and finish
---------------

Each module has ``module_init`` and ``module_finish`` (and ``grades_init`` /
``grades_finish`` call all of them). They can be nested: a static counter
counts the calls and only the first ``init`` and the last ``finish`` act.
``finish`` returns ``false`` when it is called without a matching ``init``.
They have a real job: the ``*_to_string`` buffers of a module are released
by its ``finish`` function. With ``-DGRADES_TRACE=ON`` the modules print a
trace of their ``init`` and ``finish`` on ``stderr``.

Checks
------

* every unit test that allocates counts the blocks and checks that none
  remains;
* the *failure injection* tests make each allocation fail in turn for every
  function that allocates (creation, copy, clone, fill, reading of the binary
  and CSV files, to_string);
* every test and every application test also runs under ``valgrind`` with
  ``--leak-check=full`` (errors and leaks make the test fail) when valgrind is
  available.
