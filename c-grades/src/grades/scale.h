/**
 * @file       grades/scale.h
 * @brief      Grading scale: labels, coefficients and maximal weight.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * A ::Scale describes how the grades of a student are combined:
 *
 * - a variable number of grades, each with a *label* and a *coefficient*
 *   (a strictly positive decimal number);
 * - the *maximal weight* `C` (a strictly positive decimal number): the sum of
 *   the coefficients of the best grades that are taken into account in the
 *   average (see ::student_average).
 *
 * A scale also remembers the three optional cells of the CSV format (the
 * cells labelled `student`, `coefficient` and `average` in the examples of the
 * subject). Their content is never interpreted, it is only kept so that a CSV
 * file can be written back identically.
 *
 * The fields of the structure are private (see `scale.inc`): a scale is
 * always valid and can only be modified through the functions below.
 */
#ifndef GRADES_SCALE_H_
#define GRADES_SCALE_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/** A grading scale. Use only the `scale_*` functions to manipulate it. */
typedef struct _Scale Scale;

/**
 * Initialises the module (calls can be nested, only the first one has an
 * effect).
 *
 * @return `true` if everything went well
 */
extern bool scale_init(void);

/**
 * Finalises the module: the memory used by ::scale_to_string is released when
 * this function has been called as many times as ::scale_init.
 *
 * @return `true` if everything went well, `false` if there was no matching
 *         call to ::scale_init
 */
extern bool scale_finish(void);

/**
 * Tells if a text can be used as a label in a scale.
 *
 * A label cannot contain a comma or an end of line, because it has to be
 * written in a CSV file.
 *
 * @param label the text to check (not `NULL`)
 *
 * @return `true` if the text is a valid label
 */
extern bool scale_is_valid_label(const char* label);

/**
 * Fills an existing scale (previous content is released).
 *
 * The three optional CSV cells are set to `student`, `coefficient` and
 * `average`.
 *
 * @param scale        the scale to fill (not `NULL`)
 * @param count        the number of grades (between 1 and
 *                     ::GRADES_MAX_COLUMNS)
 * @param labels       the `count` labels (see ::scale_is_valid_label)
 * @param coefficients the `count` coefficients (finite, strictly positive)
 * @param max_weight   the maximal weight (finite, strictly positive)
 *
 * @return the scale, or `NULL` if the allocation failed (the scale is then
 *         left unchanged)
 */
extern Scale* scale_fill_full(Scale* scale, size_t count,
                              const char* const labels[],
                              const double coefficients[], double max_weight);

/**
 * Creates a scale (parameters as in ::scale_fill_full).
 *
 * @param count        the number of grades
 * @param labels       the `count` labels
 * @param coefficients the `count` coefficients
 * @param max_weight   the maximal weight
 *
 * @return the scale (to release with ::scale_destroy), or `NULL` if the
 *         allocation failed
 */
extern Scale* scale_create_full(size_t count, const char* const labels[],
                                const double coefficients[], double max_weight);

/**
 * Creates the scale of the final evaluation: five grades `presence`, `cc1`,
 * `cc2`, `exam` and `project` of coefficients 1, 2, 2, 5 and 5, and a maximal
 * weight of 10.
 *
 * @return the scale (to release with ::scale_destroy), or `NULL` if the
 *         allocation failed
 */
extern Scale* scale_create_default(void);

/**
 * Destroys a scale and releases its memory.
 *
 * @param scale the scale to destroy (may be `NULL`)
 */
extern void scale_destroy(Scale* scale);

/**
 * Copies a scale into another one (previous content of `dest` is released).
 *
 * @param dest the destination (not `NULL`)
 * @param src  the source (not `NULL`)
 *
 * @return `dest`, or `NULL` if the allocation failed (`dest` is then left
 *         unchanged)
 */
extern Scale* scale_copy(Scale* dest, const Scale* src);

/**
 * Clones a scale: allocates a new scale and copies `src` into it.
 *
 * @param src the scale to clone (not `NULL`)
 *
 * @return the clone (to release with ::scale_destroy), or `NULL` if the
 *         allocation failed
 */
extern Scale* scale_clone(const Scale* src);

/**
 * Compares two scales (labels, coefficients, maximal weight and optional
 * cells).
 *
 * @param a the first scale (not `NULL`)
 * @param b the second scale (not `NULL`)
 *
 * @return `true` if the scales are identical
 */
extern bool scale_equals(const Scale* a, const Scale* b);

/**
 * Gives the number of grades of a scale.
 *
 * @param scale the scale (not `NULL`)
 *
 * @return the number of grades
 */
extern size_t scale_get_count(const Scale* scale);

/**
 * Gives the label of a grade.
 *
 * @param scale the scale (not `NULL`)
 * @param index the index of the grade (lower than ::scale_get_count)
 *
 * @return the label (owned by the scale)
 */
extern const char* scale_get_label(const Scale* scale, size_t index);

/**
 * Gives the coefficient of a grade.
 *
 * @param scale the scale (not `NULL`)
 * @param index the index of the grade (lower than ::scale_get_count)
 *
 * @return the coefficient
 */
extern double scale_get_coefficient(const Scale* scale, size_t index);

/**
 * Gives the maximal weight of the best grades taken into account.
 *
 * @param scale the scale (not `NULL`)
 *
 * @return the maximal weight
 */
extern double scale_get_max_weight(const Scale* scale);

/**
 * Gives the sum of all the coefficients.
 *
 * @param scale the scale (not `NULL`)
 *
 * @return the sum of the coefficients
 */
extern double scale_get_total_weight(const Scale* scale);

/**
 * Gives the content of the optional CSV cell of the student column.
 *
 * @param scale the scale (not `NULL`)
 *
 * @return the text (owned by the scale)
 */
extern const char* scale_get_student_label(const Scale* scale);

/**
 * Gives the content of the optional CSV cell of the coefficient row.
 *
 * @param scale the scale (not `NULL`)
 *
 * @return the text (owned by the scale)
 */
extern const char* scale_get_coefficient_label(const Scale* scale);

/**
 * Gives the content of the optional CSV cell of the average column.
 *
 * @param scale the scale (not `NULL`)
 *
 * @return the text (owned by the scale)
 */
extern const char* scale_get_average_label(const Scale* scale);

/**
 * Looks for a label (the first grade having this label is returned).
 *
 * @param scale the scale (not `NULL`)
 * @param label the label to look for (not `NULL`)
 * @param index where to store the index of the grade (may be `NULL`)
 *
 * @return `true` if the label exists
 */
extern bool scale_find_label(const Scale* scale, const char* label,
                             size_t* index);

/**
 * Changes the label of a grade.
 *
 * @param scale the scale (not `NULL`)
 * @param index the index of the grade (lower than ::scale_get_count)
 * @param label the new label (see ::scale_is_valid_label)
 *
 * @return the scale, or `NULL` if the allocation failed (the scale is then
 *         left unchanged)
 */
extern Scale* scale_set_label(Scale* scale, size_t index, const char* label);

/**
 * Changes the coefficient of a grade.
 *
 * @param scale       the scale (not `NULL`)
 * @param index       the index of the grade (lower than ::scale_get_count)
 * @param coefficient the new coefficient (finite, strictly positive)
 *
 * @return the scale
 */
extern Scale* scale_set_coefficient(Scale* scale, size_t index,
                                    double coefficient);

/**
 * Changes the maximal weight.
 *
 * @param scale      the scale (not `NULL`)
 * @param max_weight the new maximal weight (finite, strictly positive)
 *
 * @return the scale
 */
extern Scale* scale_set_max_weight(Scale* scale, double max_weight);

/**
 * Changes the optional CSV cell of the student column.
 *
 * @param scale the scale (not `NULL`)
 * @param label the new text (see ::scale_is_valid_label)
 *
 * @return the scale, or `NULL` if the allocation failed
 */
extern Scale* scale_set_student_label(Scale* scale, const char* label);

/**
 * Changes the optional CSV cell of the coefficient row.
 *
 * @param scale the scale (not `NULL`)
 * @param label the new text (see ::scale_is_valid_label)
 *
 * @return the scale, or `NULL` if the allocation failed
 */
extern Scale* scale_set_coefficient_label(Scale* scale, const char* label);

/**
 * Changes the optional CSV cell of the average column.
 *
 * @param scale the scale (not `NULL`)
 * @param label the new text (see ::scale_is_valid_label)
 *
 * @return the scale, or `NULL` if the allocation failed
 */
extern Scale* scale_set_average_label(Scale* scale, const char* label);

/**
 * Converts a scale into a string, for example
 * `Scale(max weight 6): CC1*1 CC2*1.5 Exam*3 Project*2.5`.
 *
 * The string is stored in a buffer owned by the module: it can be used
 * directly in `printf("%s\n", scale_to_string(scale))` and must not be
 * released. It is valid until the next call to this function.
 *
 * @param scale the scale (not `NULL`)
 *
 * @return the string, or `NULL` if the allocation failed
 */
extern const char* scale_to_string(const Scale* scale);

/**
 * Writes a scale in a stream in binary mode (with `fwrite`).
 *
 * @param scale  the scale (not `NULL`)
 * @param stream the stream opened for writing in binary mode (not `NULL`)
 *
 * @return the scale on success, `NULL` otherwise
 */
extern const Scale* scale_fwrite(const Scale* scale, FILE* stream);

/**
 * Reads a scale written by ::scale_fwrite (with `fread`). The content is
 * checked: an invalid scale is refused.
 *
 * @param scale  the scale to fill (not `NULL`)
 * @param stream the stream opened for reading in binary mode (not `NULL`)
 *
 * @return `scale` on success, `NULL` otherwise (`scale` is then left
 *         unchanged)
 */
extern Scale* scale_fread(Scale* scale, FILE* stream);

#endif  // GRADES_SCALE_H_
