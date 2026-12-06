/**
 * @file       grades/student.h
 * @brief      A student: a number and a variable number of grades.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * A ::Student has an identifier (the student number, kept as a text so that
 * no leading zero is ever lost) and a variable number of grades. A grade is
 * a decimal number between 0 and 20, or *absent* (an empty cell in a CSV
 * file). An absent grade counts as `0` in every computation, but it is
 * remembered as absent so that a CSV file can be written back identically.
 *
 * A student does not know the labels nor the coefficients of its grades: they
 * are given by a ::Scale. The functions that need them take a scale as
 * argument; ::student_is_compatible checks that a student fits a scale.
 *
 * The fields of the structure are private (see `student.inc`).
 */
#ifndef GRADES_STUDENT_H_
#define GRADES_STUDENT_H_

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "grades/scale.h"

/** A student. Use only the `student_*` functions to manipulate it. */
typedef struct _Student Student;

/** Value to give to ::student_create_full for an absent grade. */
#define STUDENT_ABSENT NAN

/**
 * Initialises the module (calls can be nested, only the first one has an
 * effect).
 *
 * @return `true` if everything went well
 */
extern bool student_init(void);

/**
 * Finalises the module: the memory used by ::student_to_string is released
 * when this function has been called as many times as ::student_init.
 *
 * @return `true` if everything went well, `false` if there was no matching
 *         call to ::student_init
 */
extern bool student_finish(void);

/**
 * Tells if a value is a valid grade (finite and between 0 and 20).
 *
 * @param grade the value to check
 *
 * @return `true` if the value is a valid grade
 */
extern bool student_is_valid_grade(double grade);

/**
 * Fills an existing student (previous content is released).
 *
 * @param student the student to fill (not `NULL`)
 * @param id      the student number (not `NULL`)
 * @param count   the number of grades (at most ::GRADES_MAX_COLUMNS)
 * @param grades  the `count` grades, each one valid or ::STUDENT_ABSENT (not
 *                `NULL` if `count` is not zero)
 *
 * @return the student, or `NULL` if the allocation failed (the student is
 *         then left unchanged)
 */
extern Student* student_fill_full(Student* student, const char* id,
                                  size_t count, const double grades[]);

/**
 * Creates a student (parameters as in ::student_fill_full).
 *
 * @param id     the student number
 * @param count  the number of grades
 * @param grades the `count` grades
 *
 * @return the student (to release with ::student_destroy), or `NULL` if the
 *         allocation failed
 */
extern Student* student_create_full(const char* id, size_t count,
                                    const double grades[]);

/**
 * Creates a student whose grades are all absent.
 *
 * @param id    the student number
 * @param count the number of grades
 *
 * @return the student (to release with ::student_destroy), or `NULL` if the
 *         allocation failed
 */
extern Student* student_create(const char* id, size_t count);

/**
 * Destroys a student and releases its memory.
 *
 * @param student the student to destroy (may be `NULL`)
 */
extern void student_destroy(Student* student);

/**
 * Copies a student into another one (previous content of `dest` is
 * released).
 *
 * @param dest the destination (not `NULL`)
 * @param src  the source (not `NULL`)
 *
 * @return `dest`, or `NULL` if the allocation failed (`dest` is then left
 *         unchanged)
 */
extern Student* student_copy(Student* dest, const Student* src);

/**
 * Clones a student: allocates a new student and copies `src` into it.
 *
 * @param src the student to clone (not `NULL`)
 *
 * @return the clone (to release with ::student_destroy), or `NULL` if the
 *         allocation failed
 */
extern Student* student_clone(const Student* src);

/**
 * Compares two students (number, count and grades, absent grades being equal
 * to absent grades only).
 *
 * @param a the first student (not `NULL`)
 * @param b the second student (not `NULL`)
 *
 * @return `true` if the students are identical
 */
extern bool student_equals(const Student* a, const Student* b);

/**
 * Gives the student number.
 *
 * @param student the student (not `NULL`)
 *
 * @return the number (owned by the student)
 */
extern const char* student_get_id(const Student* student);

/**
 * Gives the number of grades.
 *
 * @param student the student (not `NULL`)
 *
 * @return the number of grades
 */
extern size_t student_get_count(const Student* student);

/**
 * Gives a grade by its index.
 *
 * @param student the student (not `NULL`)
 * @param index   the index of the grade (lower than ::student_get_count)
 *
 * @return the grade, `0` if it is absent
 */
extern double student_get_grade(const Student* student, size_t index);

/**
 * Tells if a grade is present (not absent).
 *
 * @param student the student (not `NULL`)
 * @param index   the index of the grade (lower than ::student_get_count)
 *
 * @return `true` if the grade is present
 */
extern bool student_is_present(const Student* student, size_t index);

/**
 * Gives a grade by its label.
 *
 * @param student the student (not `NULL`)
 * @param scale   the scale giving the labels (compatible with the student)
 * @param label   the label of the grade (not `NULL`)
 * @param grade   where to store the grade, `0` if it is absent (may be
 *                `NULL`)
 *
 * @return `true` if the label exists in the scale
 */
extern bool student_get_grade_by_label(const Student* student,
                                       const Scale* scale, const char* label,
                                       double* grade);

/**
 * Changes the student number.
 *
 * @param student the student (not `NULL`)
 * @param id      the new number (not `NULL`)
 *
 * @return the student, or `NULL` if the allocation failed (the student is
 *         then left unchanged)
 */
extern Student* student_set_id(Student* student, const char* id);

/**
 * Changes a grade by its index.
 *
 * @param student the student (not `NULL`)
 * @param index   the index of the grade (lower than ::student_get_count)
 * @param grade   the new grade (see ::student_is_valid_grade)
 *
 * @return the student
 */
extern Student* student_set_grade(Student* student, size_t index, double grade);

/**
 * Makes a grade absent.
 *
 * @param student the student (not `NULL`)
 * @param index   the index of the grade (lower than ::student_get_count)
 *
 * @return the student
 */
extern Student* student_clear_grade(Student* student, size_t index);

/**
 * Changes a grade by its label.
 *
 * @param student the student (not `NULL`)
 * @param scale   the scale giving the labels (compatible with the student)
 * @param label   the label of the grade (not `NULL`)
 * @param grade   the new grade (see ::student_is_valid_grade)
 *
 * @return the student, or `NULL` if the label does not exist in the scale
 */
extern Student* student_set_grade_by_label(Student* student, const Scale* scale,
                                           const char* label, double grade);

/**
 * Tells if a student can be used with a scale: same number of grades, and
 * every grade is absent or valid.
 *
 * @param student the student (not `NULL`)
 * @param scale   the scale (not `NULL`)
 *
 * @return `true` if the student is compatible with the scale
 */
extern bool student_is_compatible(const Student* student, const Scale* scale);

/**
 * Computes the weighted average of the best grades of a student.
 *
 * The grades are sorted by decreasing value (the grade with the lowest index
 * comes first in case of a tie). The coefficients are accumulated in this
 * order while the sum stays below the maximal weight `C` of the scale: the
 * first grade whose coefficient would exceed `C` is kept with a reduced
 * coefficient (the remaining weight, so that the sum is exactly `C`), the next
 * ones are discarded. The average is the weighted average of the kept grades.
 * An absent grade counts as `0`.
 *
 * No memory is allocated.
 *
 * @param student the student (not `NULL`)
 * @param scale   the scale (compatible with the student)
 *
 * @return the average, between 0 and 20
 */
extern double student_average(const Student* student, const Scale* scale);

/**
 * Computes the weight that each grade of a student has in its average.
 *
 * @param student the student (not `NULL`)
 * @param scale   the scale (compatible with the student)
 * @param weights an array of ::scale_get_count elements where the weights are
 *                stored: the coefficient actually kept for each grade (the
 *                coefficient of the scale, a reduced one for the last kept
 *                grade, or `0` for a discarded grade)
 *
 * @return `weights`
 */
extern double* student_get_weights(const Student* student, const Scale* scale,
                                   double weights[]);

/**
 * Converts a student into a string, for example
 * `Student(21000003): [15, -, 18, 10]` (an absent grade is written `-`).
 *
 * The string is stored in a buffer owned by the module: it can be used
 * directly in `printf("%s\n", student_to_string(student))` and must not be
 * released. It is valid until the next call to this function.
 *
 * @param student the student (not `NULL`)
 *
 * @return the string, or `NULL` if the allocation failed
 */
extern const char* student_to_string(const Student* student);

/**
 * Converts a student into the string displayed by the application
 * `grades-display`: only the grades kept in the average are written, each
 * one with its label and its kept coefficient, then the average. For example
 * `Student(21000001): CC1=12.00(0.50) Exam=14.50(3.00) -> 14.92`.
 *
 * The string is stored in a buffer owned by the module (as for
 * ::student_to_string).
 *
 * @param student the student (not `NULL`)
 * @param scale   the scale (compatible with the student)
 *
 * @return the string, or `NULL` if the allocation failed
 */
extern const char* student_to_string_kept(const Student* student,
                                          const Scale* scale);

/**
 * Writes a student in a stream in binary mode (with `fwrite`): the student
 * number, then the number of grades, then the grades.
 *
 * @param student the student (not `NULL`)
 * @param stream  the stream opened for writing in binary mode (not `NULL`)
 *
 * @return the student on success, `NULL` otherwise
 */
extern const Student* student_fwrite(const Student* student, FILE* stream);

/**
 * Reads a student written by ::student_fwrite (with `fread`). The content is
 * checked: a student with an invalid grade is refused.
 *
 * @param student the student to fill (not `NULL`)
 * @param stream  the stream opened for reading in binary mode (not `NULL`)
 *
 * @return `student` on success, `NULL` otherwise (`student` is then left
 *         unchanged)
 */
extern Student* student_fread(Student* student, FILE* stream);

#endif  // GRADES_STUDENT_H_
