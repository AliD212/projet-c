/**
 * @file       grades/student.inc
 * @brief      Private definition of ::Student (not exported).
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */
#ifndef GRADES_STUDENT_INC_
#define GRADES_STUDENT_INC_

#include <stddef.h>

/** Definition of ::Student. */
struct _Student {
  char* id;       /**< the student number */
  size_t count;   /**< number of grades */
  double* grades; /**< `count` grades, NaN meaning that the grade is absent */
};

#endif  // GRADES_STUDENT_INC_
