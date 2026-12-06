/**
 * @file       grades/histogram.inc
 * @brief      Private definition of ::Histogram (not exported).
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */
#ifndef GRADES_HISTOGRAM_INC_
#define GRADES_HISTOGRAM_INC_

#include <stddef.h>

/** Definition of ::Histogram. */
struct _Histogram {
  double min;          /**< lower bound of the interval */
  double max;          /**< upper bound of the interval, greater than min */
  size_t classes;      /**< number of classes, at least 1 */
  size_t total;        /**< number of counted values */
  size_t* frequencies; /**< `classes` frequencies */
};

#endif  // GRADES_HISTOGRAM_INC_
