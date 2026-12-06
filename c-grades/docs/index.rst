c-grades
========

**c-grades** is a C library and a set of four command line applications that
compute the *weighted average of the best grades* of students from CSV files,
convert the data to a binary format, and draw histograms as SVG files. It is
the project of the course *Programmation impérative (novice)*
(L2 Informatique, La Rochelle Université, 2026-2027).

.. code-block:: console

   $ grades-average grades.csv average.csv
   $ grades-display grades.csv 21000001
   Student(21000001): CC1=12.00(0.50) Exam=14.50(3.00) Project=16.00(2.50) -> 14.92
   $ grades-convert grades.csv grades.dat
   $ grades-histogram grades.csv Exam 10 exam.svg

.. toctree::
   :maxdepth: 2
   :caption: Guide

   overview
   build
   applications
   formats
   algorithm

.. toctree::
   :maxdepth: 2
   :caption: Design

   architecture
   memory
   conventions
   testing
   difficulties

.. toctree::
   :maxdepth: 2
   :caption: Reference

   api
