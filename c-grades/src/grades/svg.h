/**
 * @file       grades/svg.h
 * @brief      Production of SVG files from histograms.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * The produced file is a valid XML document that can be displayed in a web
 * browser. It contains:
 *
 * - one `<rect>` per class whose height is proportional to its frequency
 *   (and no other `<rect>`);
 * - a graduated horizontal axis (the bounds of the classes) and a graduated
 *   vertical axis (the frequencies);
 * - a title and the total number of values.
 */
#ifndef GRADES_SVG_H_
#define GRADES_SVG_H_

#include <stddef.h>
#include <stdio.h>

#include "grades/histogram.h"

/**
 * Writes the SVG drawing of a histogram.
 *
 * @param histogram the histogram (not `NULL`)
 * @param title     the title (not `NULL`), special XML characters are escaped
 * @param stream    the stream opened for writing (not `NULL`)
 *
 * @return the histogram on success, `NULL` on a write error
 */
extern const Histogram* svg_write_histogram(const Histogram* histogram,
                                            const char* title, FILE* stream);

/**
 * Writes the SVG drawing of several histograms superimposed: the classes of
 * all the histograms must be the same (same interval, same number of
 * classes). The bars of the classes are drawn side by side, with one colour
 * per histogram, and a legend gives the title of each histogram.
 *
 * @param histograms the histograms (not `NULL`)
 * @param titles     the title of each histogram (not `NULL`)
 * @param count      the number of histograms (at least 1)
 * @param title      the title of the drawing (not `NULL`)
 * @param stream     the stream opened for writing (not `NULL`)
 *
 * @return `histograms[0]` on success, `NULL` on a write error
 */
extern const Histogram* svg_write_histograms(
    const Histogram* const histograms[], const char* const titles[],
    size_t count, const char* title, FILE* stream);

#endif  // GRADES_SVG_H_
