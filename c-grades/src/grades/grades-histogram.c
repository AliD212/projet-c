/**
 * @file       grades/grades-histogram.c
 * @brief      Application producing SVG histograms of the grades.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Usage: `grades-histogram grades.csv Exam 10 exam.svg`. The column may be a
 * list of labels separated by commas (`Exam,Project`): the histograms are then
 * superimposed. The column `*` draws every column.
 */

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grades/cohort.h"
#include "grades/csv.h"
#include "grades/grades.h"
#include "grades/histogram.h"
#include "grades/student.h"
#include "grades/svg.h"

#include "grades/app-utils.h"

/** Maximal number of classes accepted by the application. */
#define MAX_CLASSES 1000

/** Maximal number of superimposed histograms. */
#define MAX_SERIES 16

/** Everything needed to draw the histograms. */
typedef struct _Series {
  size_t count;
  Histogram* histograms[MAX_SERIES];
  const char* titles[MAX_SERIES];
} Series;

/** Converts the number of classes given by the user. */
static bool parse_classes(const char* text, size_t* classes) {
  char* end;
  errno = 0;
  uint64_t value = strtoull(text, &end, 10);
  if (end == text || *end != '\0' || errno != 0 || text[0] == '-' ||
      value < 1 || value > MAX_CLASSES) {
    return false;
  }
  *classes = value;
  return true;
}

/** Builds the histogram of the column `index` of the cohort. */
static bool add_series(Series* series, const Cohort* cohort, size_t index,
                       size_t classes, const char* title) {
  Histogram* histogram =
      histogram_create(GRADES_MIN_GRADE, GRADES_MAX_GRADE, classes);
  if (histogram == NULL) {
    return false;
  }
  for (size_t i = 0; i < cohort_get_count(cohort); i++) {
    histogram_add(histogram,
                  student_get_grade(cohort_get_student(cohort, i), index));
  }
  series->histograms[series->count] = histogram;
  series->titles[series->count++] = title;
  return true;
}

/**
 * Builds the histograms described by `columns`: a label, a list of labels
 * separated by commas, or `*`. `list` is a copy of `columns` (modified).
 */
static bool build_series(const char* program, Series* series,
                         const Cohort* cohort, char* list, size_t classes) {
  const Scale* scale = cohort_get_scale(cohort);
  if (strcmp(list, "*") == 0 && !scale_find_label(scale, list, NULL)) {
    for (size_t i = 0; i < scale_get_count(scale); i++) {
      if (series->count == MAX_SERIES ||
          !add_series(series, cohort, i, classes, scale_get_label(scale, i))) {
        report_error(program, "too many columns or out of memory");
        return false;
      }
    }
    return true;
  }
  size_t index;
  // A label may contain no comma, so the list can be cut at the commas, except
  // when the whole text is itself a label.
  if (scale_find_label(scale, list, &index)) {
    return add_series(series, cohort, index, classes,
                      scale_get_label(scale, index)) ||
           (report_error(program, "out of memory"), false);
  }
  for (char* label = list; label != NULL;) {
    char* comma = strchr(label, ',');
    if (comma != NULL) {
      *comma = '\0';
    }
    if (!scale_find_label(scale, label, &index)) {
      report_error(program, "unknown column '%s'", label);
      return false;
    }
    if (series->count == MAX_SERIES ||
        !add_series(series, cohort, index, classes,
                    scale_get_label(scale, index))) {
      report_error(program, "too many columns or out of memory");
      return false;
    }
    label = comma == NULL ? NULL : comma + 1;
  }
  return true;
}

int main(int argc, char** argv) {
  size_t classes;
  if (argc != 5 || !parse_classes(argv[3], &classes)) {
    (void)fprintf(stderr,
                  "Usage: %s grades.csv column classes output.svg\n"
                  "Draws the histogram of a column on [0, 20] with the given "
                  "number of classes (between 1 and %d). The column is a "
                  "label, a list of labels separated by commas (superimposed "
                  "histograms) or '*' (all the columns).\n",
                  argv[0], MAX_CLASSES);
    return EXIT_USAGE;
  }
  int status = EXIT_FAILURE;
  grades_init();
  Series series;
  series.count = 0;
  Cohort* cohort = load_csv(argv[0], argv[1]);
  char* list = cohort == NULL ? NULL : grades_strdup(argv[2]);
  if (cohort != NULL && list == NULL) {
    report_error(argv[0], "out of memory");
  }
  if (list != NULL && build_series(argv[0], &series, cohort, list, classes)) {
    FILE* output = open_output(argv[0], argv[4], "w");
    if (output != NULL) {
      bool written = svg_write_histograms(
                         (const Histogram* const*)series.histograms,
                         series.titles, series.count, argv[2], output) != NULL;
      if (!written) {
        report_error(argv[0], "cannot write '%s'", argv[4]);
      }
      if (close_stream(argv[0], argv[4], output) && written) {
        status = EXIT_SUCCESS;
      }
    }
  }
  for (size_t i = 0; i < series.count; i++) {
    histogram_destroy(series.histograms[i]);
  }
  grades_free(list);
  cohort_destroy(cohort);
  grades_finish();
  return status;
}
