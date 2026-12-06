/**
 * @file       grades/histogram.h
 * @brief      Histogram of a series of values.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * A ::Histogram splits an interval `[min, max]` into a number of classes of
 * equal width and counts the values of each class. The classes are
 * half-open (`[lower, upper)`), except the last one which is closed: the
 * value `max` belongs to the last class.
 *
 * The fields of the structure are private (see `histogram.inc`).
 */
#ifndef GRADES_HISTOGRAM_H_
#define GRADES_HISTOGRAM_H_

#include <stdbool.h>
#include <stddef.h>

/** A histogram. Use only the `histogram_*` functions to manipulate it. */
typedef struct _Histogram Histogram;

/**
 * Initialises the module (calls can be nested, only the first one has an
 * effect).
 *
 * @return `true` if everything went well
 */
extern bool histogram_init(void);

/**
 * Finalises the module: the memory used by ::histogram_to_string is released
 * when this function has been called as many times as ::histogram_init.
 *
 * @return `true` if everything went well, `false` if there was no matching
 *         call to ::histogram_init
 */
extern bool histogram_finish(void);

/**
 * Fills an existing histogram with an empty histogram (previous content is
 * released).
 *
 * @param histogram the histogram to fill (not `NULL`)
 * @param min       the lower bound of the interval (finite)
 * @param max       the upper bound of the interval (finite, greater than
 *                  `min`)
 * @param classes   the number of classes (at least 1)
 *
 * @return the histogram, or `NULL` if the allocation failed (the histogram is
 *         then left unchanged)
 */
extern Histogram* histogram_fill_full(Histogram* histogram, double min,
                                      double max, size_t classes);

/**
 * Creates an empty histogram (parameters as in ::histogram_fill_full).
 *
 * @param min     the lower bound of the interval
 * @param max     the upper bound of the interval
 * @param classes the number of classes
 *
 * @return the histogram (to release with ::histogram_destroy), or `NULL` if
 *         the allocation failed
 */
extern Histogram* histogram_create(double min, double max, size_t classes);

/**
 * Creates the histogram of a series of values. The values that are not in
 * `[min, max]` are ignored (see ::histogram_add).
 *
 * @param values  the values (not `NULL` if `count` is not zero)
 * @param count   the number of values
 * @param min     the lower bound of the interval
 * @param max     the upper bound of the interval
 * @param classes the number of classes
 *
 * @return the histogram (to release with ::histogram_destroy), or `NULL` if
 *         the allocation failed
 */
extern Histogram* histogram_create_full(const double values[], size_t count,
                                        double min, double max, size_t classes);

/**
 * Destroys a histogram and releases its memory.
 *
 * @param histogram the histogram to destroy (may be `NULL`)
 */
extern void histogram_destroy(Histogram* histogram);

/**
 * Copies a histogram into another one (previous content of `dest` is
 * released).
 *
 * @param dest the destination (not `NULL`)
 * @param src  the source (not `NULL`)
 *
 * @return `dest`, or `NULL` if the allocation failed (`dest` is then left
 *         unchanged)
 */
extern Histogram* histogram_copy(Histogram* dest, const Histogram* src);

/**
 * Clones a histogram: allocates a new histogram and copies `src` into it.
 *
 * @param src the histogram to clone (not `NULL`)
 *
 * @return the clone (to release with ::histogram_destroy), or `NULL` if the
 *         allocation failed
 */
extern Histogram* histogram_clone(const Histogram* src);

/**
 * Looks for the class of a value.
 *
 * @param histogram the histogram (not `NULL`)
 * @param value     the value
 * @param index     where to store the index of the class (may be `NULL`)
 *
 * @return `true` if the value is in `[min, max]`
 */
extern bool histogram_find_class(const Histogram* histogram, double value,
                                 size_t* index);

/**
 * Counts a value in its class.
 *
 * @param histogram the histogram (not `NULL`)
 * @param value     the value
 *
 * @return `true` if the value has been counted, `false` if it is not in
 *         `[min, max]` (or is not a number): it is then ignored
 */
extern bool histogram_add(Histogram* histogram, double value);

/**
 * Gives the lower bound of the interval.
 *
 * @param histogram the histogram (not `NULL`)
 *
 * @return the lower bound
 */
extern double histogram_get_min(const Histogram* histogram);

/**
 * Gives the upper bound of the interval.
 *
 * @param histogram the histogram (not `NULL`)
 *
 * @return the upper bound
 */
extern double histogram_get_max(const Histogram* histogram);

/**
 * Gives the number of classes.
 *
 * @param histogram the histogram (not `NULL`)
 *
 * @return the number of classes
 */
extern size_t histogram_get_classes(const Histogram* histogram);

/**
 * Gives the number of values counted in a class.
 *
 * @param histogram the histogram (not `NULL`)
 * @param index     the index of the class (lower than
 *                  ::histogram_get_classes)
 *
 * @return the frequency of the class
 */
extern size_t histogram_get_frequency(const Histogram* histogram, size_t index);

/**
 * Gives the number of values counted in the whole histogram.
 *
 * @param histogram the histogram (not `NULL`)
 *
 * @return the total
 */
extern size_t histogram_get_total(const Histogram* histogram);

/**
 * Gives the highest frequency of the classes.
 *
 * @param histogram the histogram (not `NULL`)
 *
 * @return the highest frequency
 */
extern size_t histogram_get_max_frequency(const Histogram* histogram);

/**
 * Gives the lower bound of a class.
 *
 * @param histogram the histogram (not `NULL`)
 * @param index     the index of the class (lower than
 *                  ::histogram_get_classes)
 *
 * @return the lower bound (included in the class)
 */
extern double histogram_get_lower_bound(const Histogram* histogram,
                                        size_t index);

/**
 * Gives the upper bound of a class.
 *
 * @param histogram the histogram (not `NULL`)
 * @param index     the index of the class (lower than
 *                  ::histogram_get_classes)
 *
 * @return the upper bound (excluded from the class, except for the last one)
 */
extern double histogram_get_upper_bound(const Histogram* histogram,
                                        size_t index);

/**
 * Compares two histograms (interval, classes and frequencies).
 *
 * @param a the first histogram (not `NULL`)
 * @param b the second histogram (not `NULL`)
 *
 * @return `true` if the histograms are identical
 */
extern bool histogram_equals(const Histogram* a, const Histogram* b);

/**
 * Converts a histogram into a string, for example
 * `Histogram[0, 20] 4 classes, 5 values: 1 0 3 1`.
 *
 * The string is stored in a buffer owned by the module: it can be used
 * directly in `printf("%s\n", histogram_to_string(histogram))` and must not be
 * released. It is valid until the next call to this function.
 *
 * @param histogram the histogram (not `NULL`)
 *
 * @return the string, or `NULL` if the allocation failed
 */
extern const char* histogram_to_string(const Histogram* histogram);

#endif  // GRADES_HISTOGRAM_H_
