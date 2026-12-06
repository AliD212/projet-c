/**
 * @file       grades/cohort.h
 * @brief      A cohort of students sharing the same scale.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * A ::Cohort (a *promotion*) is a set of students associated with a
 * ::Scale. The cohort owns its scale and its students: the scale given to
 * ::cohort_create and the students given to ::cohort_add are cloned.
 * Every student of a cohort is compatible with its scale.
 *
 * The fields of the structure are private (see `cohort.inc`).
 */
#ifndef GRADES_COHORT_H_
#define GRADES_COHORT_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "grades/scale.h"
#include "grades/student.h"

/** A cohort. Use only the `cohort_*` functions to manipulate it. */
typedef struct _Cohort Cohort;

/**
 * Initialises the module, and the modules it depends on (calls can be nested,
 * only the first one has an effect).
 *
 * @return `true` if everything went well
 */
extern bool cohort_init(void);

/**
 * Finalises the module: the memory used by ::cohort_to_string is released
 * when this function has been called as many times as ::cohort_init.
 *
 * @return `true` if everything went well, `false` if there was no matching
 *         call to ::cohort_init
 */
extern bool cohort_finish(void);

/**
 * Creates an empty cohort.
 *
 * @param scale the scale of the cohort (not `NULL`), it is cloned
 *
 * @return the cohort (to release with ::cohort_destroy), or `NULL` if the
 *         allocation failed
 */
extern Cohort* cohort_create(const Scale* scale);

/**
 * Creates an empty cohort whose scale is the one created by
 * ::scale_create_default.
 *
 * @return the cohort (to release with ::cohort_destroy), or `NULL` if the
 *         allocation failed
 */
extern Cohort* cohort_create_default(void);

/**
 * Destroys a cohort: its scale and its students are destroyed too.
 *
 * @param cohort the cohort to destroy (may be `NULL`)
 */
extern void cohort_destroy(Cohort* cohort);

/**
 * Copies a cohort into another one (previous content of `dest` is released).
 *
 * @param dest the destination (not `NULL`)
 * @param src  the source (not `NULL`)
 *
 * @return `dest`, or `NULL` if the allocation failed (`dest` is then left
 *         unchanged)
 */
extern Cohort* cohort_copy(Cohort* dest, const Cohort* src);

/**
 * Clones a cohort: allocates a new cohort and copies `src` into it.
 *
 * @param src the cohort to clone (not `NULL`)
 *
 * @return the clone (to release with ::cohort_destroy), or `NULL` if the
 *         allocation failed
 */
extern Cohort* cohort_clone(const Cohort* src);

/**
 * Compares two cohorts (scale and students, in the same order).
 *
 * @param a the first cohort (not `NULL`)
 * @param b the second cohort (not `NULL`)
 *
 * @return `true` if the cohorts are identical
 */
extern bool cohort_equals(const Cohort* a, const Cohort* b);

/**
 * Gives the scale of a cohort.
 *
 * @param cohort the cohort (not `NULL`)
 *
 * @return the scale (owned by the cohort)
 */
extern const Scale* cohort_get_scale(const Cohort* cohort);

/**
 * Replaces the scale of a cohort by a copy of another scale having the same
 * number of grades.
 *
 * @param cohort the cohort (not `NULL`)
 * @param scale  the new scale (not `NULL`, same number of grades)
 *
 * @return the cohort, or `NULL` if the allocation failed (the cohort is then
 *         left unchanged)
 */
extern Cohort* cohort_set_scale(Cohort* cohort, const Scale* scale);

/**
 * Gives the number of students of a cohort.
 *
 * @param cohort the cohort (not `NULL`)
 *
 * @return the number of students
 */
extern size_t cohort_get_count(const Cohort* cohort);

/**
 * Gives a student of a cohort by its index (students are stored in the order
 * of their addition). The student can be modified.
 *
 * @param cohort the cohort (not `NULL`)
 * @param index  the index of the student (lower than ::cohort_get_count)
 *
 * @return the student (owned by the cohort)
 */
extern Student* cohort_get_student(const Cohort* cohort, size_t index);

/**
 * Looks for a student by its number (the first one is returned).
 *
 * @param cohort the cohort (not `NULL`)
 * @param id     the student number (not `NULL`)
 *
 * @return the student (owned by the cohort), or `NULL` if there is none
 */
extern Student* cohort_find(const Cohort* cohort, const char* id);

/**
 * Adds a clone of a student at the end of a cohort.
 *
 * @param cohort  the cohort (not `NULL`)
 * @param student the student to add (not `NULL`, compatible with the scale of
 *                the cohort)
 *
 * @return the student stored in the cohort, or `NULL` if the allocation
 *         failed (the cohort is then left unchanged)
 */
extern Student* cohort_add(Cohort* cohort, const Student* student);

/**
 * Computes the average of a student of the cohort (see ::student_average).
 *
 * @param cohort the cohort (not `NULL`)
 * @param index  the index of the student (lower than ::cohort_get_count)
 *
 * @return the average
 */
extern double cohort_get_average(const Cohort* cohort, size_t index);

/**
 * Converts a cohort into a string: the scale on the first line, then one
 * line for each student.
 *
 * The string is stored in a buffer owned by the module: it can be used
 * directly in `printf("%s\n", cohort_to_string(cohort))` and must not be
 * released. It is valid until the next call to this function.
 *
 * @param cohort the cohort (not `NULL`)
 *
 * @return the string, or `NULL` if the allocation failed
 */
extern const char* cohort_to_string(const Cohort* cohort);

/**
 * Writes a cohort in a stream in binary mode (with `fwrite`): a signature,
 * the scale, the number of students, then the students.
 *
 * @param cohort the cohort (not `NULL`)
 * @param stream the stream opened for writing in binary mode (not `NULL`)
 *
 * @return the cohort on success, `NULL` otherwise
 */
extern const Cohort* cohort_fwrite(const Cohort* cohort, FILE* stream);

/**
 * Reads a cohort written by ::cohort_fwrite (with `fread`). The content is
 * checked: the signature, the scale and the compatibility of the students.
 *
 * @param cohort the cohort to fill (not `NULL`)
 * @param stream the stream opened for reading in binary mode (not `NULL`)
 *
 * @return `cohort` on success, `NULL` otherwise (`cohort` is then left
 *         unchanged)
 */
extern Cohort* cohort_fread(Cohort* cohort, FILE* stream);

#endif  // GRADES_COHORT_H_
