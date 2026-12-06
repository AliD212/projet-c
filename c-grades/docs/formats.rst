File formats
============

CSV
---

Columns are separated by a comma, decimals by a point. Lines end with ``\n``
(``\r\n`` is accepted when reading; empty lines are ignored).

.. code-block:: text

   student,CC1,CC2,Exam,Project,average
   coefficient,1,1.5,3,2.5,6
   21000001,12,8,14.5,16,
   21000003,15,,18,10,

* line 1: the optional ``student`` cell, the labels, the optional ``average``
  cell;
* line 2: the optional ``coefficient`` cell, the coefficients, the maximal
  weight ``C``;
* then one line per student: the number, the grades (an empty cell is an
  *absent* grade, which counts as 0 but stays empty when written back), and a
  last cell which is ignored when reading and receives the average when
  written by ``grades-average``.

The three optional cells are never interpreted. They are stored in the
:c:type:`Scale` (they may be empty) and written back identically. The number of
columns is deduced from the first line.

Numbers are accepted in decimal notation only (``12``, ``13.75``, ``+7``,
``.5``, ``1e1``), possibly surrounded by spaces; ``nan``, ``inf`` and
hexadecimal numbers are refused. Numbers are written with at most 15
significant digits and without useless zeros (``14.5``, not ``14.50``).

Errors detected
---------------

Each of them stops the reading, with a message that gives the line (and the
column and label when relevant):

========================================  ==================================
Error                                     Message (extract)
========================================  ==================================
missing or unreadable file                ``cannot open 'x': No such file``
empty file, header only                   ``the file is empty`` / ``the second
                                          line (coefficients) is missing``
fewer than 3 columns                      ``found 2 column(s), expected ...``
inconsistent number of columns            ``inconsistent number of columns
                                          (found 5, expected 6)``
non numeric value                         ``the grade 'x' is not a number``
coefficient negative or null              ``the coefficient must be strictly
                                          positive``
grade outside [0, 20]                     ``the grade '20.01' is outside [0, 20]``
maximal weight negative or null           ``the maximal weight must be strictly
                                          positive``
binary file given as CSV                  ``the file is not a text file``
out of memory, read error                 ``out of memory`` / ``read error``
========================================  ==================================

Binary
------

The binary format is written with ``fwrite`` and read with ``fread`` (as
requested). It stores the data, not the layout of the structures (which hold
pointers). All the integers are 32 bits unsigned, a *text* is its length
followed by its characters, a *double* is written as is.

.. code-block:: text

   cohort   := "GRD1"  scale  count(students)  student*
   scale    := count  max_weight(double)  coefficient(double)*count
               text(student cell) text(coefficient cell) text(average cell)
               text(label)*count
   student  := text(number)  count  grade(double)*count      absent = NaN

The reading checks the signature, the sizes (at most 100000 grades, 1 MiB per
text), the validity of the scale and of the grades, and that each student fits
the scale; an invalid file is refused without changing the destination.

The format is *not portable* between machines of different endianness. The
averages are not stored (they are computed from the grades): converting a CSV
file that contains averages gives a CSV file with an empty last column.
