/**
 * @file       grades/scale.inc
 * @brief      Private definition of ::Scale (not exported).
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */
#ifndef GRADES_SCALE_INC_
#define GRADES_SCALE_INC_

#include <stddef.h>

/** Definition of ::Scale. */
struct _Scale {
  size_t count;            /**< number of grades */
  char** labels;           /**< `count` labels */
  double* coefficients;    /**< `count` coefficients, all strictly positive */
  double max_weight;       /**< maximal weight, strictly positive */
  char* student_label;     /**< optional CSV cell of the student column */
  char* coefficient_label; /**< optional CSV cell of the coefficient row */
  char* average_label;     /**< optional CSV cell of the average column */
};

#endif  // GRADES_SCALE_INC_
