/**
 * @file       grades/grades.h
 * @brief      Common definitions of the grades library.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * This header gathers what is shared by every module of the library:
 *
 * - the limits of the data model (range of a grade, maximal sizes);
 * - the replaceable memory allocation functions (::grades_malloc,
 *   ::grades_realloc, ::grades_free), see `docs/memory.rst`;
 * - small helpers used by the binary file formats;
 * - ::grades_init and ::grades_finish which initialise or finalise every
 *   module at once.
 */
#ifndef GRADES_GRADES_H_
#define GRADES_GRADES_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/** Lowest valid grade. */
#define GRADES_MIN_GRADE 0.0

/** Highest valid grade. */
#define GRADES_MAX_GRADE 20.0

/** Maximal number of grades of a student (and of columns of a scale). */
#define GRADES_MAX_COLUMNS 100000

/** Maximal length of a text stored in a binary file. */
#define GRADES_MAX_TEXT 1048576

/**
 * Allocation function used by the whole library (default: `malloc`).
 *
 * The user may replace it to control the memory used by the library. The new
 * function must have the same contract as `malloc`.
 */
extern void* (*grades_malloc)(size_t size);

/**
 * Reallocation function used by the whole library (default: `realloc`).
 *
 * The new function must have the same contract as `realloc`.
 */
extern void* (*grades_realloc)(void* ptr, size_t size);

/**
 * Deallocation function used by the whole library (default: `free`).
 *
 * The new function must have the same contract as `free`, in particular it
 * must accept a `NULL` pointer.
 */
extern void (*grades_free)(void* ptr);

/**
 * Duplicates a string with ::grades_malloc.
 *
 * @param text the string to duplicate (not `NULL`)
 *
 * @return a copy of the string that must be released with ::grades_free, or
 *         `NULL` if the allocation failed
 */
extern char* grades_strdup(const char* text);

/**
 * Initialises the library: every module is initialised.
 *
 * Calls may be nested, only the first call has an effect. Each call must be
 * matched by a call to ::grades_finish.
 *
 * @return `true` if everything went well
 */
extern bool grades_init(void);

/**
 * Finalises the library: every module is finalised when this function has been
 * called as many times as ::grades_init.
 *
 * @return `true` if everything went well, `false` if there was no matching
 *         call to ::grades_init
 */
extern bool grades_finish(void);

/**
 * Writes a count in a binary stream (as a 32 bits unsigned integer).
 *
 * @param value  the count to write (at most 4294967295)
 * @param stream the stream opened for writing in binary mode
 *
 * @return `true` on success, `false` on failure
 */
extern bool grades_fwrite_size(size_t value, FILE* stream);

/**
 * Reads a count written by ::grades_fwrite_size.
 *
 * @param value  where to store the count
 * @param stream the stream opened for reading in binary mode
 *
 * @return `true` on success, `false` on failure (end of file, error)
 */
extern bool grades_fread_size(size_t* value, FILE* stream);

/**
 * Writes a text in a binary stream (its length followed by its characters).
 *
 * @param text   the text to write (not `NULL`, at most ::GRADES_MAX_TEXT
 *               characters)
 * @param stream the stream opened for writing in binary mode
 *
 * @return `true` on success, `false` on failure
 */
extern bool grades_fwrite_text(const char* text, FILE* stream);

/**
 * Reads a text written by ::grades_fwrite_text.
 *
 * @param stream the stream opened for reading in binary mode
 *
 * @return the text (to release with ::grades_free), or `NULL` on failure
 *         (end of file, error, invalid content, allocation failure)
 */
extern char* grades_fread_text(FILE* stream);

#endif  // GRADES_GRADES_H_
