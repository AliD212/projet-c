/**
 * @file       grades/cohort.inc
 * @brief      Private definition of ::Cohort (not exported).
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */
#ifndef GRADES_COHORT_INC_
#define GRADES_COHORT_INC_

#include <stddef.h>

#include "grades/scale.h"
#include "grades/student.h"

/** Definition of ::Cohort. */
struct _Cohort {
  Scale* scale;       /**< the scale (owned) */
  size_t count;       /**< number of students */
  size_t capacity;    /**< number of students that fit in `students` */
  Student** students; /**< `count` students (owned) */
};

#endif  // GRADES_COHORT_INC_
