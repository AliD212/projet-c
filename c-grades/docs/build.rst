Build, test, install
====================

Requirements
------------

A C11 compiler and CMake (3.5 or later) are required. Optional tools are
detected automatically: ``valgrind``, ``doxygen`` and ``sphinx-build`` (with
``breathe``), ``clang-format``, ``cclint``, ``cppcheck``, ``flawfinder``,
``lcov``, ``xmllint`` and ``python3`` (extra checks of the tests).

Commands
--------

The entry point of the build is ``src/CMakeLists.txt``:

.. code-block:: console

   $ mkdir -p build
   $ cd build
   $ cmake ../src
   $ make
   $ make test
   $ make docs
   $ make install

``make docs`` produces ``build/docs/html/index.html``. ``make install``
installs into ``~/.local`` by default (no privilege needed); give another
prefix with ``cmake ../src -DCMAKE_INSTALL_PREFIX=/usr/local``. The installation
contains:

* ``bin/``: the four applications;
* ``lib/``: ``libgrades.so`` and ``libgrades.a``;
* ``include/grades/``: the public headers (the ``.inc`` files are private);
* ``share/pkgconfig/grades.pc`` and ``cmake/GradesConfig.cmake``;
* ``share/doc/grades/``: the documentation, if it has been built.

Options
-------

========================  =======  ==========================================
Option                    Default  Effect
========================  =======  ==========================================
``USE_VALGRIND``          ON       (if valgrind is found) every test runs
                                   twice: normally and under valgrind
                                   (``test-name[valgrind]``)
``RUN_CPPCHECK``          OFF      runs cppcheck while compiling
``BUILD_COVERAGE``        OFF      compiles with coverage support
``BUILD_HTML_COVERAGE``   OFF      HTML coverage report
``GRADES_TRACE``          OFF      the library prints traces on stderr
                                   (init/finish of the modules, ...)
``GRADES_WERROR``         OFF      warnings are errors
``CMAKE_BUILD_TYPE``      (none)   ``Release`` disables ``assert``
========================  =======  ==========================================

Additional targets
------------------

========================  ====================================================
``make clang-format``     reformats the sources with the Google style
``make cclint``           checks the style with cclint
``make flawfinder``       security analysis
``make coverage``         coverage information (with ``BUILD_COVERAGE``)
``make html-coverage``    HTML coverage report
``make package``          binary package (CPack, zip)
``make package_source``   source package
========================  ====================================================

Using the library
-----------------

.. code-block:: console

   $ cc example.c $(pkg-config --cflags --libs grades)

or, with CMake, ``find_package(Grades)`` then ``GRADES_INCLUDE_DIRS`` and
``GRADES_LIBRARIES``.
