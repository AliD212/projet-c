/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include "grades/histogram.h"

#include <assert.h>
#include <math.h>
#include <string.h>

#include "grades/grades.h"
#include "grades/text-buffer.h"

#include "grades/histogram.inc"
#include "grades/trace.inc"

static int init_counter = 0;
static TextBuffer* to_string_buffer = NULL;

bool histogram_init(void) {
  if (init_counter++ == 0) {
    GRADES_TRACE("histogram: init\n");
  }
  return true;
}

bool histogram_finish(void) {
  if (init_counter == 0) {
    return false;
  }
  if (--init_counter == 0) {
    GRADES_TRACE("histogram: finish\n");
    text_buffer_destroy(to_string_buffer);
    to_string_buffer = NULL;
  }
  return true;
}

Histogram* histogram_fill_full(Histogram* histogram, double min, double max,
                               size_t classes) {
  assert(histogram != NULL);
  assert(isfinite(min) && isfinite(max) && max > min);
  assert(classes >= 1);
  size_t* frequencies = grades_malloc(classes * sizeof(*frequencies));
  if (frequencies == NULL) {
    return NULL;
  }
  for (size_t i = 0; i < classes; i++) {
    frequencies[i] = 0;
  }
  grades_free(histogram->frequencies);
  histogram->min = min;
  histogram->max = max;
  histogram->classes = classes;
  histogram->total = 0;
  histogram->frequencies = frequencies;
  return histogram;
}

Histogram* histogram_create(double min, double max, size_t classes) {
  Histogram* histogram = grades_malloc(sizeof(*histogram));
  if (histogram != NULL) {
    memset(histogram, 0, sizeof(*histogram));
    if (histogram_fill_full(histogram, min, max, classes) == NULL) {
      grades_free(histogram);
      histogram = NULL;
    }
  }
  return histogram;
}

Histogram* histogram_create_full(const double values[], size_t count,
                                 double min, double max, size_t classes) {
  assert(count == 0 || values != NULL);
  Histogram* histogram = histogram_create(min, max, classes);
  for (size_t i = 0; histogram != NULL && i < count; i++) {
    histogram_add(histogram, values[i]);
  }
  return histogram;
}

void histogram_destroy(Histogram* histogram) {
  if (histogram != NULL) {
    grades_free(histogram->frequencies);
    grades_free(histogram);
  }
}

Histogram* histogram_copy(Histogram* dest, const Histogram* src) {
  assert(dest != NULL);
  assert(src != NULL);
  if (dest != src) {
    if (histogram_fill_full(dest, src->min, src->max, src->classes) == NULL) {
      return NULL;
    }
    memcpy(dest->frequencies, src->frequencies,
           src->classes * sizeof(*src->frequencies));
    dest->total = src->total;
  }
  return dest;
}

Histogram* histogram_clone(const Histogram* src) {
  assert(src != NULL);
  Histogram* histogram = grades_malloc(sizeof(*histogram));
  if (histogram != NULL) {
    memset(histogram, 0, sizeof(*histogram));
    if (histogram_copy(histogram, src) == NULL) {
      grades_free(histogram);
      histogram = NULL;
    }
  }
  return histogram;
}

bool histogram_find_class(const Histogram* histogram, double value,
                          size_t* index) {
  assert(histogram != NULL);
  if (!(value >= histogram->min && value <= histogram->max)) {
    return false;  // also rejects NaN
  }
  // Multiply before dividing: for example 6 * 10 / 20 is exactly 3.
  double position = (value - histogram->min) * (double)histogram->classes /
                    (histogram->max - histogram->min);
  size_t found = (size_t)position;
  if (found >= histogram->classes) {
    found = histogram->classes - 1;  // the maximum belongs to the last class
  }
  if (index != NULL) {
    *index = found;
  }
  return true;
}

bool histogram_add(Histogram* histogram, double value) {
  assert(histogram != NULL);
  size_t index;
  if (!histogram_find_class(histogram, value, &index)) {
    return false;
  }
  histogram->frequencies[index]++;
  histogram->total++;
  return true;
}

double histogram_get_min(const Histogram* histogram) {
  assert(histogram != NULL);
  return histogram->min;
}

double histogram_get_max(const Histogram* histogram) {
  assert(histogram != NULL);
  return histogram->max;
}

size_t histogram_get_classes(const Histogram* histogram) {
  assert(histogram != NULL);
  return histogram->classes;
}

size_t histogram_get_frequency(const Histogram* histogram, size_t index) {
  assert(histogram != NULL);
  assert(index < histogram->classes);
  return histogram->frequencies[index];
}

size_t histogram_get_total(const Histogram* histogram) {
  assert(histogram != NULL);
  return histogram->total;
}

size_t histogram_get_max_frequency(const Histogram* histogram) {
  assert(histogram != NULL);
  size_t highest = 0;
  for (size_t i = 0; i < histogram->classes; i++) {
    if (histogram->frequencies[i] > highest) {
      highest = histogram->frequencies[i];
    }
  }
  return highest;
}

double histogram_get_lower_bound(const Histogram* histogram, size_t index) {
  assert(histogram != NULL);
  assert(index < histogram->classes);
  return histogram->min + (histogram->max - histogram->min) * (double)index /
                              (double)histogram->classes;
}

double histogram_get_upper_bound(const Histogram* histogram, size_t index) {
  assert(histogram != NULL);
  assert(index < histogram->classes);
  if (index + 1 == histogram->classes) {
    return histogram->max;
  }
  return histogram_get_lower_bound(histogram, index + 1);
}

bool histogram_equals(const Histogram* a, const Histogram* b) {
  assert(a != NULL);
  assert(b != NULL);
  return a->min == b->min && a->max == b->max && a->classes == b->classes &&
         a->total == b->total &&
         memcmp(a->frequencies, b->frequencies,
                a->classes * sizeof(*a->frequencies)) == 0;
}

const char* histogram_to_string(const Histogram* histogram) {
  assert(histogram != NULL);
  if (to_string_buffer == NULL) {
    to_string_buffer = text_buffer_create();
    if (to_string_buffer == NULL) {
      return NULL;
    }
  }
  TextBuffer* buffer = text_buffer_clear(to_string_buffer);
  buffer = text_buffer_append_format(
      buffer, "Histogram[%g, %g] %zu classes, %zu values:", histogram->min,
      histogram->max, histogram->classes, histogram->total);
  for (size_t i = 0; buffer != NULL && i < histogram->classes; i++) {
    buffer =
        text_buffer_append_format(buffer, " %zu", histogram->frequencies[i]);
  }
  return buffer == NULL ? NULL : text_buffer_get_text(buffer);
}
