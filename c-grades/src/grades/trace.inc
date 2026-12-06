/**
 * @file       grades/trace.inc
 * @brief      Optional debug traces (internal, not exported).
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * When the library is configured with `-DGRADES_TRACE=ON`, the macro
 * ::GRADES_TRACE prints a message on the standard error stream. Otherwise it
 * expands to nothing, so the traces have no cost in a normal build.
 */
#ifndef GRADES_TRACE_INC_
#define GRADES_TRACE_INC_

#ifdef GRADES_TRACE_ENABLED
#include <stdio.h>
#define GRADES_TRACE(...) ((void)fprintf(stderr, __VA_ARGS__))
#else
#define GRADES_TRACE(...) ((void)0)
#endif

#endif  // GRADES_TRACE_INC_
