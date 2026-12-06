/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include "grades/scale.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "grades/grades.h"
#include "grades/text-buffer.h"

#include "grades/scale.inc"
#include "grades/trace.inc"

/** Default content of the optional CSV cells. */
#define DEFAULT_STUDENT_LABEL "student"
#define DEFAULT_COEFFICIENT_LABEL "coefficient"
#define DEFAULT_AVERAGE_LABEL "average"

static int init_counter = 0;
static TextBuffer* to_string_buffer = NULL;

bool scale_init(void) {
  if (init_counter++ == 0) {
    GRADES_TRACE("scale: init\n");
  }
  return true;
}

bool scale_finish(void) {
  if (init_counter == 0) {
    return false;
  }
  if (--init_counter == 0) {
    GRADES_TRACE("scale: finish\n");
    text_buffer_destroy(to_string_buffer);
    to_string_buffer = NULL;
  }
  return true;
}

bool scale_is_valid_label(const char* label) {
  assert(label != NULL);
  return strpbrk(label, ",\r\n") == NULL;
}

/** Tells if a coefficient or a maximal weight is acceptable. */
static bool is_valid_weight(double weight) {
  return isfinite(weight) && weight > 0.0;
}

/**
 * Releases the fields of a scale, whatever the state of its construction
 * (every pointer is either `NULL` or valid). The scale is left empty.
 */
static void release_fields(Scale* scale) {
  if (scale->labels != NULL) {
    for (size_t i = 0; i < scale->count; i++) {
      grades_free(scale->labels[i]);
    }
  }
  grades_free(scale->labels);
  grades_free(scale->coefficients);
  grades_free(scale->student_label);
  grades_free(scale->coefficient_label);
  grades_free(scale->average_label);
  memset(scale, 0, sizeof(*scale));
}

/**
 * Builds the fields of a scale from scratch (nothing is shared with the
 * arguments).
 *
 * @return `true` on success, `false` if an allocation failed (`out` is then
 *         empty and nothing leaks)
 */
static bool build_fields(Scale* out, size_t count, const char* const labels[],
                         const double coefficients[], double max_weight,
                         const char* student_label,
                         const char* coefficient_label,
                         const char* average_label) {
  memset(out, 0, sizeof(*out));
  out->labels = grades_malloc(count * sizeof(*out->labels));
  if (out->labels == NULL) {
    return false;
  }
  out->count = count;
  for (size_t i = 0; i < count; i++) {
    out->labels[i] = NULL;
  }
  out->coefficients = grades_malloc(count * sizeof(*out->coefficients));
  bool success = out->coefficients != NULL;
  for (size_t i = 0; success && i < count; i++) {
    out->labels[i] = grades_strdup(labels[i]);
    success = out->labels[i] != NULL;
  }
  if (success) {
    memcpy(out->coefficients, coefficients, count * sizeof(*out->coefficients));
    out->max_weight = max_weight;
    out->student_label = grades_strdup(student_label);
    out->coefficient_label = grades_strdup(coefficient_label);
    out->average_label = grades_strdup(average_label);
    success = out->student_label != NULL && out->coefficient_label != NULL &&
              out->average_label != NULL;
  }
  if (!success) {
    release_fields(out);
  }
  return success;
}

Scale* scale_fill_full(Scale* scale, size_t count, const char* const labels[],
                       const double coefficients[], double max_weight) {
  assert(scale != NULL);
  assert(count > 0 && count <= GRADES_MAX_COLUMNS);
  assert(labels != NULL);
  assert(coefficients != NULL);
  assert(is_valid_weight(max_weight));
  for (size_t i = 0; i < count; i++) {
    assert(labels[i] != NULL && scale_is_valid_label(labels[i]));
    assert(is_valid_weight(coefficients[i]));
  }
  Scale built;
  if (!build_fields(&built, count, labels, coefficients, max_weight,
                    DEFAULT_STUDENT_LABEL, DEFAULT_COEFFICIENT_LABEL,
                    DEFAULT_AVERAGE_LABEL)) {
    return NULL;
  }
  release_fields(scale);
  *scale = built;
  GRADES_TRACE("scale: fill %zu grades, max weight %g\n", count, max_weight);
  return scale;
}

Scale* scale_create_full(size_t count, const char* const labels[],
                         const double coefficients[], double max_weight) {
  Scale* scale = grades_malloc(sizeof(*scale));
  if (scale != NULL) {
    memset(scale, 0, sizeof(*scale));
    if (scale_fill_full(scale, count, labels, coefficients, max_weight) ==
        NULL) {
      grades_free(scale);
      scale = NULL;
    }
  }
  return scale;
}

Scale* scale_create_default(void) {
  static const char* const labels[] = {"presence", "cc1", "cc2", "exam",
                                       "project"};
  static const double coefficients[] = {1.0, 2.0, 2.0, 5.0, 5.0};
  return scale_create_full(5, labels, coefficients, 10.0);
}

void scale_destroy(Scale* scale) {
  if (scale != NULL) {
    release_fields(scale);
    grades_free(scale);
  }
}

Scale* scale_copy(Scale* dest, const Scale* src) {
  assert(dest != NULL);
  assert(src != NULL);
  if (dest != src) {
    Scale built;
    if (!build_fields(&built, src->count, (const char* const*)src->labels,
                      src->coefficients, src->max_weight, src->student_label,
                      src->coefficient_label, src->average_label)) {
      return NULL;
    }
    release_fields(dest);
    *dest = built;
  }
  return dest;
}

Scale* scale_clone(const Scale* src) {
  assert(src != NULL);
  Scale* scale = grades_malloc(sizeof(*scale));
  if (scale != NULL) {
    memset(scale, 0, sizeof(*scale));
    if (scale_copy(scale, src) == NULL) {
      grades_free(scale);
      scale = NULL;
    }
  }
  return scale;
}

bool scale_equals(const Scale* a, const Scale* b) {
  assert(a != NULL);
  assert(b != NULL);
  if (a->count != b->count || a->max_weight != b->max_weight ||
      strcmp(a->student_label, b->student_label) != 0 ||
      strcmp(a->coefficient_label, b->coefficient_label) != 0 ||
      strcmp(a->average_label, b->average_label) != 0) {
    return false;
  }
  for (size_t i = 0; i < a->count; i++) {
    if (a->coefficients[i] != b->coefficients[i] ||
        strcmp(a->labels[i], b->labels[i]) != 0) {
      return false;
    }
  }
  return true;
}

size_t scale_get_count(const Scale* scale) {
  assert(scale != NULL);
  return scale->count;
}

const char* scale_get_label(const Scale* scale, size_t index) {
  assert(scale != NULL);
  assert(index < scale->count);
  return scale->labels[index];
}

double scale_get_coefficient(const Scale* scale, size_t index) {
  assert(scale != NULL);
  assert(index < scale->count);
  return scale->coefficients[index];
}

double scale_get_max_weight(const Scale* scale) {
  assert(scale != NULL);
  return scale->max_weight;
}

double scale_get_total_weight(const Scale* scale) {
  assert(scale != NULL);
  double total = 0.0;
  for (size_t i = 0; i < scale->count; i++) {
    total += scale->coefficients[i];
  }
  return total;
}

const char* scale_get_student_label(const Scale* scale) {
  assert(scale != NULL);
  return scale->student_label;
}

const char* scale_get_coefficient_label(const Scale* scale) {
  assert(scale != NULL);
  return scale->coefficient_label;
}

const char* scale_get_average_label(const Scale* scale) {
  assert(scale != NULL);
  return scale->average_label;
}

bool scale_find_label(const Scale* scale, const char* label, size_t* index) {
  assert(scale != NULL);
  assert(label != NULL);
  for (size_t i = 0; i < scale->count; i++) {
    if (strcmp(scale->labels[i], label) == 0) {
      if (index != NULL) {
        *index = i;
      }
      return true;
    }
  }
  return false;
}

/** Replaces a string of the scale by a copy of `label`. */
static Scale* replace_text(Scale* scale, char** slot, const char* label) {
  assert(scale != NULL);
  assert(label != NULL && scale_is_valid_label(label));
  char* copy = grades_strdup(label);
  if (copy == NULL) {
    return NULL;
  }
  grades_free(*slot);
  *slot = copy;
  return scale;
}

Scale* scale_set_label(Scale* scale, size_t index, const char* label) {
  assert(scale != NULL);
  assert(index < scale->count);
  return replace_text(scale, &scale->labels[index], label);
}

Scale* scale_set_coefficient(Scale* scale, size_t index, double coefficient) {
  assert(scale != NULL);
  assert(index < scale->count);
  assert(is_valid_weight(coefficient));
  scale->coefficients[index] = coefficient;
  return scale;
}

Scale* scale_set_max_weight(Scale* scale, double max_weight) {
  assert(scale != NULL);
  assert(is_valid_weight(max_weight));
  scale->max_weight = max_weight;
  return scale;
}

Scale* scale_set_student_label(Scale* scale, const char* label) {
  assert(scale != NULL);
  return replace_text(scale, &scale->student_label, label);
}

Scale* scale_set_coefficient_label(Scale* scale, const char* label) {
  assert(scale != NULL);
  return replace_text(scale, &scale->coefficient_label, label);
}

Scale* scale_set_average_label(Scale* scale, const char* label) {
  assert(scale != NULL);
  return replace_text(scale, &scale->average_label, label);
}

const char* scale_to_string(const Scale* scale) {
  assert(scale != NULL);
  if (to_string_buffer == NULL) {
    to_string_buffer = text_buffer_create();
    if (to_string_buffer == NULL) {
      return NULL;
    }
  }
  TextBuffer* buffer = text_buffer_clear(to_string_buffer);
  buffer = text_buffer_append_format(
      buffer, "Scale(max weight %g):", scale->max_weight);
  for (size_t i = 0; buffer != NULL && i < scale->count; i++) {
    buffer = text_buffer_append_format(buffer, " %s*%g", scale->labels[i],
                                       scale->coefficients[i]);
  }
  return buffer == NULL ? NULL : text_buffer_get_text(buffer);
}

/** Writes the sequence of texts that follows the coefficients. */
static bool write_labels(const Scale* scale, FILE* stream) {
  bool success = grades_fwrite_text(scale->student_label, stream) &&
                 grades_fwrite_text(scale->coefficient_label, stream) &&
                 grades_fwrite_text(scale->average_label, stream);
  for (size_t i = 0; success && i < scale->count; i++) {
    success = grades_fwrite_text(scale->labels[i], stream);
  }
  return success;
}

const Scale* scale_fwrite(const Scale* scale, FILE* stream) {
  assert(scale != NULL);
  assert(stream != NULL);
  bool success =
      grades_fwrite_size(scale->count, stream) &&
      fwrite(&scale->max_weight, sizeof(scale->max_weight), 1, stream) == 1 &&
      fwrite(scale->coefficients, sizeof(*scale->coefficients), scale->count,
             stream) == scale->count &&
      write_labels(scale, stream);
  return success ? scale : NULL;
}

/** Reads the texts written by write_labels into `built`. */
static bool read_labels(Scale* built, FILE* stream) {
  built->student_label = grades_fread_text(stream);
  built->coefficient_label = grades_fread_text(stream);
  built->average_label = grades_fread_text(stream);
  bool success = built->student_label != NULL &&
                 built->coefficient_label != NULL &&
                 built->average_label != NULL &&
                 scale_is_valid_label(built->student_label) &&
                 scale_is_valid_label(built->coefficient_label) &&
                 scale_is_valid_label(built->average_label);
  for (size_t i = 0; success && i < built->count; i++) {
    built->labels[i] = grades_fread_text(stream);
    success =
        built->labels[i] != NULL && scale_is_valid_label(built->labels[i]);
  }
  return success;
}

/** Reads a whole scale into `built` (empty on failure). */
static bool read_fields(Scale* built, FILE* stream) {
  memset(built, 0, sizeof(*built));
  size_t count;
  if (!grades_fread_size(&count, stream) || count == 0 ||
      count > GRADES_MAX_COLUMNS ||
      fread(&built->max_weight, sizeof(built->max_weight), 1, stream) != 1 ||
      !is_valid_weight(built->max_weight)) {
    return false;
  }
  built->labels = grades_malloc(count * sizeof(*built->labels));
  if (built->labels == NULL) {
    return false;
  }
  built->count = count;
  for (size_t i = 0; i < count; i++) {
    built->labels[i] = NULL;
  }
  built->coefficients = grades_malloc(count * sizeof(*built->coefficients));
  bool success = built->coefficients != NULL &&
                 fread(built->coefficients, sizeof(*built->coefficients), count,
                       stream) == count;
  for (size_t i = 0; success && i < count; i++) {
    success = is_valid_weight(built->coefficients[i]);
  }
  success = success && read_labels(built, stream);
  if (!success) {
    release_fields(built);
  }
  return success;
}

Scale* scale_fread(Scale* scale, FILE* stream) {
  assert(scale != NULL);
  assert(stream != NULL);
  Scale built;
  if (!read_fields(&built, stream)) {
    return NULL;
  }
  release_fields(scale);
  *scale = built;
  return scale;
}
