/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include <stdlib.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "grades/cohort.h"
#include "grades/grades.h"
#include "grades/histogram.h"
#include "grades/scale.h"
#include "grades/student.h"

int main(void) {
  /* nested calls: only the matching number of finish calls succeed */
  assert(grades_init());
  assert(grades_init());
  assert(grades_init());
  { /* some code */
  }
  assert(grades_finish());
  assert(grades_finish());
  assert(grades_finish());
  assert(!grades_finish());

  /* every module has its own counter */
  assert(scale_init());
  assert(scale_init());
  assert(scale_finish());
  assert(scale_finish());
  assert(!scale_finish());

  assert(student_init());
  assert(student_finish());
  assert(!student_finish());

  assert(histogram_init());
  assert(histogram_finish());
  assert(!histogram_finish());

  assert(cohort_init());
  assert(cohort_finish());
  assert(!cohort_finish());

  /* cohort_init also initialises scale and student: one more finish is
     needed on each of them to finalise them */
  assert(cohort_init());
  assert(scale_finish());
  assert(student_finish());
  assert(!scale_finish());
  assert(!student_finish());
  return EXIT_SUCCESS;
}
