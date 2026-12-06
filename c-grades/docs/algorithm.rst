Average of the best grades
==========================

Definition
----------

For a scale with coefficients :math:`c_1 \dots c_m` and maximal weight
:math:`C > 0`, and a student with grades :math:`g_1 \dots g_m`:

1. the grades are sorted by decreasing value, the lowest index first in case
   of a tie;
2. the coefficients are accumulated in this order while the total stays
   below :math:`C`; the first grade that would make it exceed :math:`C` is kept
   with the *remaining* weight, the next ones are discarded;
3. the average is :math:`\sum c'_i g_i / \sum c'_i` over the kept grades.

An absent grade counts as 0.

Example of the subject: coefficients 1, 1.5, 3, 2.5, :math:`C = 6`, grades 12,
8, 14.5, 16. Sorted: 16 (2.5), 14.5 (3), 12 (1), 8 (1.5). After 16 and 14.5
the total is 5.5; 12 is kept with the remaining 0.5; 8 is discarded.
Average: :math:`(2.5 \times 16 + 3 \times 14.5 + 0.5 \times 12) / 6 = 14.92`.

Implementation
--------------

``student_average`` (in ``student.c``) does **not sort** and **does not
allocate**. A small internal iterator (``Walk``) returns the kept grades one
after the other: the next grade is the best among those that come *after* the
previous one in the order "higher value, then lower index". This is a total
order, so no marker of "already used" grades is needed. The cost is
:math:`O(k m)` for :math:`k` kept grades out of :math:`m`, which is small for
a grading scale (a handful of columns) and removes any allocation failure
from the computation. The same iterator is used by ``student_get_weights``
(weight of each grade, ``0`` for a discarded one), on which the display of
``grades-display`` relies.

Border cases (all tested)
-------------------------

* :math:`C` larger than the sum of the coefficients: every grade is kept;
* :math:`C` smaller than the smallest coefficient: the best grade alone is
  kept with the weight :math:`C`, the average is that grade;
* :math:`C` equal to an exact sum of coefficients: the total reaches
  :math:`C` exactly and the next grades are discarded (no grade with a null
  weight);
* ties, absent grades, decimal coefficients (``0.1 + 0.2`` reaches ``0.3``
  despite the rounding error of the binary representation: a tolerance of
  :math:`10^{-9}` on the remaining weight is used);
* a single grade, a single student.

The result is checked by comparison with an independent implementation
(``test/tools/reference-average.py``, exact rational arithmetic) on every valid
file and on 150 random scales, and, in C, against an implementation based on
``qsort`` on 5000 random cases (``test-average-random.c``).
