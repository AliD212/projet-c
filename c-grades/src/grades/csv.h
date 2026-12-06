/**
 * @file       grades/csv.h
 * @brief      Reading and writing scales and cohorts in the CSV format.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * The format is the one of the subject: columns are separated by a comma,
 * decimals by a point, lines end with a line feed (a carriage return before
 * it is accepted when reading).
 *
 * - line 1: the optional `student` cell, the labels of the grades, the
 *   optional `average` cell;
 * - line 2: the optional `coefficient` cell, the coefficients, the maximal
 *   weight;
 * - next lines: the student number, the grades (an empty cell is an absent
 *   grade), and a last cell which is empty when reading and which receives
 *   the average when writing.
 *
 * The optional cells are never interpreted, they are only reproduced. Empty
 * lines are ignored.
 *
 * Reading functions detect the following errors and return `NULL`: a write
 * to `error` (when it is not `NULL`) describes the first one, with its line
 * number: missing or short header, inconsistent number of columns, value that
 * is not a number, coefficient or maximal weight that is negative or null,
 * grade outside `[0, 20]`, read error, allocation failure.
 */
#ifndef GRADES_CSV_H_
#define GRADES_CSV_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "grades/cohort.h"
#include "grades/scale.h"

/**
 * Reads a scale: the two first lines of the CSV format.
 *
 * @param stream     the stream opened for reading (not `NULL`)
 * @param error      where to write the message describing the error (may be
 *                   `NULL`)
 * @param error_size the size of the `error` array
 *
 * @return the scale (to release with ::scale_destroy), or `NULL` on failure
 */
extern Scale* csv_read_scale(FILE* stream, char* error, size_t error_size);

/**
 * Writes a scale: the two first lines of the CSV format.
 *
 * @param scale  the scale (not `NULL`)
 * @param stream the stream opened for writing (not `NULL`)
 *
 * @return the scale on success, `NULL` on a write error
 */
extern const Scale* csv_write_scale(const Scale* scale, FILE* stream);

/**
 * Reads a cohort: the scale then the students.
 *
 * @param stream     the stream opened for reading (not `NULL`)
 * @param error      where to write the message describing the error (may be
 *                   `NULL`)
 * @param error_size the size of the `error` array
 *
 * @return the cohort (to release with ::cohort_destroy), or `NULL` on failure
 */
extern Cohort* csv_read_cohort(FILE* stream, char* error, size_t error_size);

/**
 * Writes a cohort: the scale then the students.
 *
 * @param cohort        the cohort (not `NULL`)
 * @param stream        the stream opened for writing (not `NULL`)
 * @param with_averages if `true` the last cell of each student receives its
 *                      average (with two decimals), otherwise it is left
 *                      empty
 *
 * @return the cohort on success, `NULL` on a write error
 */
extern const Cohort* csv_write_cohort(const Cohort* cohort, FILE* stream,
                                      bool with_averages);

#endif  // GRADES_CSV_H_
