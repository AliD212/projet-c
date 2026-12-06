Applications
============

All the applications write their errors on the standard error stream, with a
message of the form ``program: file: line N, column K (label): reason``, and
return a non-zero status: ``1`` for an error in the data or the files, ``2``
for a wrong command line. When the input is wrong nothing is written to the
output.

grades-average
--------------

.. code-block:: console

   $ grades-average grades.csv average.csv

Reads the scale and the students of ``grades.csv`` and writes
``average.csv``: the same file whose last column contains the average of each
student (two decimals). ``-`` stands for the standard input or output.
The whole input is read before the output is opened, so the output can be the
input file.

grades-display
--------------

.. code-block:: console

   $ grades-display grades.csv 21000001
   Student(21000001): CC1=12.00(0.50) Exam=14.50(3.00) Project=16.00(2.50) -> 14.92

Shows the grades kept in the average, in the order of the columns, each with
its label and the coefficient actually kept (``0.50`` here: the coefficient of
CC1 is reduced so that the total is exactly ``C``), then the average.

grades-convert
--------------

.. code-block:: console

   $ grades-convert grades.csv grades.dat
   $ grades-convert grades.dat grades.csv

The format of the output is given by the extension of the second argument
(``.csv`` or ``.dat``). The input is read in the other format, unless its own
extension is ``.csv`` or ``.dat``. The conversion preserves the *data* (scale,
students, absent grades), not the bytes of the original file (see
:doc:`formats`).

grades-histogram
----------------

.. code-block:: console

   $ grades-histogram grades.csv Exam 10 exam.svg

Draws the histogram of the column ``Exam`` on ``[0, 20]`` with 10 classes of
equal width (1 to 1000 classes). Extensions:

* ``Exam,Project``: the histograms are superimposed with one colour per
  column and a legend;
* ``'*'``: every column in the same file.

An absent grade counts as 0, so that every student is counted once.
The SVG file is valid XML (checked with ``xmllint`` by the tests); it contains
one ``<rect>`` per class (the height is proportional to the frequency; with
several columns there are also the ``<rect>`` of the legend), a graduated
horizontal axis (bounds of the classes), a graduated vertical axis
(frequencies), the title and the total number of students.
