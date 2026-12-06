/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include "grades/student.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "grades/grades.h"
#include "grades/scale.h"
#include "grades/text-buffer.h"

#include "grades/student.inc"
#include "grades/trace.inc"

/** Weights below this value are considered as null. */
#define WEIGHT_EPSILON 1e-9

static int init_counter = 0;
static TextBuffer* to_string_buffer = NULL;

bool student_init(void) {
  if (init_counter++ == 0) {
    GRADES_TRACE("student: init\n");
  }
  return true;
}

bool student_finish(void) {
  if (init_counter == 0) {
    return false;
  }
  if (--init_counter == 0) {
    GRADES_TRACE("student: finish\n");
    text_buffer_destroy(to_string_buffer);
    to_string_buffer = NULL;
  }
  return true;
}

bool student_is_valid_grade(double grade) {
  return isfinite(grade) && grade >= GRADES_MIN_GRADE &&
         grade <= GRADES_MAX_GRADE;
}

/** Releases the fields of a student (every pointer is `NULL` or valid). */
static void release_fields(Student* student) {
  grades_free(student->id);
  grades_free(student->grades);
  memset(student, 0, sizeof(*student));
}

/**
 * Builds the fields of a student from scratch. If `grades` is `NULL` every
 * grade is absent.
 *
 * @return `true` on success, `false` if an allocation failed (`out` is then
 *         empty and nothing leaks)
 */
static bool build_fields(Student* out, const char* id, size_t count,
                         const double grades[]) {
  memset(out, 0, sizeof(*out));
  out->id = grades_strdup(id);
  if (out->id == NULL) {
    return false;
  }
  if (count > 0) {
    out->grades = grades_malloc(count * sizeof(*out->grades));
    if (out->grades == NULL) {
      release_fields(out);
      return false;
    }
    for (size_t i = 0; i < count; i++) {
      out->grades[i] = grades == NULL ? NAN : grades[i];
    }
  }
  out->count = count;
  return true;
}

/** Replaces the content of `student` by the one of `built`. */
static Student* adopt(Student* student, const Student* built) {
  release_fields(student);
  *student = *built;
  return student;
}

/** Fills a student; `grades` may be `NULL` (all absent). */
static Student* fill(Student* student, const char* id, size_t count,
                     const double grades[]) {
  assert(student != NULL);
  assert(id != NULL);
  assert(count <= GRADES_MAX_COLUMNS);
  Student built;
  if (!build_fields(&built, id, count, grades)) {
    return NULL;
  }
  return adopt(student, &built);
}

Student* student_fill_full(Student* student, const char* id, size_t count,
                           const double grades[]) {
  assert(count == 0 || grades != NULL);
  for (size_t i = 0; i < count; i++) {
    assert(isnan(grades[i]) || student_is_valid_grade(grades[i]));
  }
  return fill(student, id, count, grades);
}

/** Allocates and fills a student; `grades` may be `NULL` (all absent). */
static Student* create(const char* id, size_t count, const double grades[]) {
  Student* student = grades_malloc(sizeof(*student));
  if (student != NULL) {
    memset(student, 0, sizeof(*student));
    if (fill(student, id, count, grades) == NULL) {
      grades_free(student);
      student = NULL;
    }
  }
  return student;
}

Student* student_create_full(const char* id, size_t count,
                             const double grades[]) {
  assert(count == 0 || grades != NULL);
  for (size_t i = 0; i < count; i++) {
    assert(isnan(grades[i]) || student_is_valid_grade(grades[i]));
  }
  return create(id, count, grades);
}

Student* student_create(const char* id, size_t count) {
  return create(id, count, NULL);
}

void student_destroy(Student* student) {
  if (student != NULL) {
    release_fields(student);
    grades_free(student);
  }
}

Student* student_copy(Student* dest, const Student* src) {
  assert(dest != NULL);
  assert(src != NULL);
  if (dest != src) {
    Student built;
    if (!build_fields(&built, src->id, src->count, src->grades)) {
      return NULL;
    }
    adopt(dest, &built);
  }
  return dest;
}

Student* student_clone(const Student* src) {
  assert(src != NULL);
  return create(src->id, src->count, src->grades);
}

bool student_equals(const Student* a, const Student* b) {
  assert(a != NULL);
  assert(b != NULL);
  if (a->count != b->count || strcmp(a->id, b->id) != 0) {
    return false;
  }
  for (size_t i = 0; i < a->count; i++) {
    bool absent = isnan(a->grades[i]);
    if (absent != isnan(b->grades[i]) ||
        (!absent && a->grades[i] != b->grades[i])) {
      return false;
    }
  }
  return true;
}

const char* student_get_id(const Student* student) {
  assert(student != NULL);
  return student->id;
}

size_t student_get_count(const Student* student) {
  assert(student != NULL);
  return student->count;
}

double student_get_grade(const Student* student, size_t index) {
  assert(student != NULL);
  assert(index < student->count);
  return isnan(student->grades[index]) ? 0.0 : student->grades[index];
}

bool student_is_present(const Student* student, size_t index) {
  assert(student != NULL);
  assert(index < student->count);
  return !isnan(student->grades[index]);
}

bool student_get_grade_by_label(const Student* student, const Scale* scale,
                                const char* label, double* grade) {
  assert(student != NULL);
  assert(scale != NULL);
  assert(scale_get_count(scale) == student->count);
  size_t index;
  if (!scale_find_label(scale, label, &index)) {
    return false;
  }
  if (grade != NULL) {
    *grade = student_get_grade(student, index);
  }
  return true;
}

Student* student_set_id(Student* student, const char* id) {
  assert(student != NULL);
  assert(id != NULL);
  char* copy = grades_strdup(id);
  if (copy == NULL) {
    return NULL;
  }
  grades_free(student->id);
  student->id = copy;
  return student;
}

Student* student_set_grade(Student* student, size_t index, double grade) {
  assert(student != NULL);
  assert(index < student->count);
  assert(student_is_valid_grade(grade));
  student->grades[index] = grade;
  return student;
}

Student* student_clear_grade(Student* student, size_t index) {
  assert(student != NULL);
  assert(index < student->count);
  student->grades[index] = NAN;
  return student;
}

Student* student_set_grade_by_label(Student* student, const Scale* scale,
                                    const char* label, double grade) {
  assert(student != NULL);
  assert(scale != NULL);
  assert(scale_get_count(scale) == student->count);
  size_t index;
  if (!scale_find_label(scale, label, &index)) {
    return NULL;
  }
  return student_set_grade(student, index, grade);
}

bool student_is_compatible(const Student* student, const Scale* scale) {
  assert(student != NULL);
  assert(scale != NULL);
  if (student->count != scale_get_count(scale)) {
    return false;
  }
  for (size_t i = 0; i < student->count; i++) {
    if (!isnan(student->grades[i]) &&
        !student_is_valid_grade(student->grades[i])) {
      return false;
    }
  }
  return true;
}

/** Walk through the grades kept in the average, best grade first. */
typedef struct {
  const Student* student;
  const Scale* scale;
  bool started;     /**< a grade has already been returned */
  size_t last;      /**< index of the last returned grade */
  double remaining; /**< weight that can still be used */
} Walk;

/** Value of a grade for the sort: an absent grade counts as 0. */
static double value_of(const Student* student, size_t index) {
  return isnan(student->grades[index]) ? 0.0 : student->grades[index];
}

/** Tells if grade `a` is before grade `b`: higher value, or lower index. */
static bool comes_before(const Student* student, size_t a, size_t b) {
  double value_a = value_of(student, a);
  double value_b = value_of(student, b);
  return value_a > value_b || (value_a == value_b && a < b);
}

static void walk_start(Walk* walk, const Student* student, const Scale* scale) {
  walk->student = student;
  walk->scale = scale;
  walk->started = false;
  walk->last = 0;
  walk->remaining = scale_get_max_weight(scale);
}

/**
 * Moves to the next kept grade. The grades are not sorted: the next one is
 * the best of those that come after the last returned one. This needs no
 * memory, at the price of a time proportional to count * kept grades.
 *
 * @return `false` when there is no more kept grade
 */
static bool walk_next(Walk* walk, size_t* index, double* weight) {
  if (walk->remaining <= 0.0) {
    return false;
  }
  bool found = false;
  size_t best = 0;
  for (size_t i = 0; i < walk->student->count; i++) {
    bool candidate =
        !walk->started || comes_before(walk->student, walk->last, i);
    if (candidate && (!found || comes_before(walk->student, i, best))) {
      found = true;
      best = i;
    }
  }
  if (!found) {
    return false;
  }
  double coefficient = scale_get_coefficient(walk->scale, best);
  if (coefficient <= walk->remaining) {
    *weight = coefficient;
    walk->remaining -= coefficient;
  } else {
    *weight = walk->remaining;
    walk->remaining = 0.0;
  }
  if (walk->remaining <= WEIGHT_EPSILON) {
    walk->remaining = 0.0;
  }
  walk->started = true;
  walk->last = best;
  *index = best;
  return true;
}

double student_average(const Student* student, const Scale* scale) {
  assert(student != NULL);
  assert(scale != NULL);
  assert(student_is_compatible(student, scale));
  Walk walk;
  walk_start(&walk, student, scale);
  size_t index;
  double weight;
  double sum = 0.0;
  double total = 0.0;
  while (walk_next(&walk, &index, &weight)) {
    sum += weight * value_of(student, index);
    total += weight;
  }
  return sum / total;
}

double* student_get_weights(const Student* student, const Scale* scale,
                            double weights[]) {
  assert(student != NULL);
  assert(scale != NULL);
  assert(weights != NULL);
  assert(student_is_compatible(student, scale));
  for (size_t i = 0; i < student->count; i++) {
    weights[i] = 0.0;
  }
  Walk walk;
  walk_start(&walk, student, scale);
  size_t index;
  double weight;
  while (walk_next(&walk, &index, &weight)) {
    weights[index] = weight;
  }
  return weights;
}

/** Empties the shared buffer (created on first use). */
static TextBuffer* start_text(void) {
  if (to_string_buffer == NULL) {
    to_string_buffer = text_buffer_create();
    if (to_string_buffer == NULL) {
      return NULL;
    }
  }
  return text_buffer_clear(to_string_buffer);
}

const char* student_to_string(const Student* student) {
  assert(student != NULL);
  TextBuffer* buffer = start_text();
  if (buffer != NULL) {
    buffer = text_buffer_append_format(buffer, "Student(%s): [", student->id);
  }
  for (size_t i = 0; buffer != NULL && i < student->count; i++) {
    const char* separator = i == 0 ? "" : ", ";
    if (isnan(student->grades[i])) {
      buffer = text_buffer_append_format(buffer, "%s-", separator);
    } else {
      buffer = text_buffer_append_format(buffer, "%s%g", separator,
                                         student->grades[i]);
    }
  }
  if (buffer != NULL) {
    buffer = text_buffer_append(buffer, "]");
  }
  return buffer == NULL ? NULL : text_buffer_get_text(buffer);
}

const char* student_to_string_kept(const Student* student, const Scale* scale) {
  assert(student != NULL);
  assert(scale != NULL);
  assert(student_is_compatible(student, scale));
  double* weights = grades_malloc((student->count + 1) * sizeof(*weights));
  if (weights == NULL) {
    return NULL;
  }
  student_get_weights(student, scale, weights);
  TextBuffer* buffer = start_text();
  if (buffer != NULL) {
    buffer = text_buffer_append_format(buffer, "Student(%s):", student->id);
  }
  for (size_t i = 0; buffer != NULL && i < student->count; i++) {
    if (weights[i] > 0.0) {
      buffer = text_buffer_append_format(buffer, " %s=%.2f(%.2f)",
                                         scale_get_label(scale, i),
                                         value_of(student, i), weights[i]);
    }
  }
  if (buffer != NULL) {
    buffer = text_buffer_append_format(buffer, " -> %.2f",
                                       student_average(student, scale));
  }
  grades_free(weights);
  return buffer == NULL ? NULL : text_buffer_get_text(buffer);
}

const Student* student_fwrite(const Student* student, FILE* stream) {
  assert(student != NULL);
  assert(stream != NULL);
  bool success =
      grades_fwrite_text(student->id, stream) &&
      grades_fwrite_size(student->count, stream) &&
      (student->count == 0 || fwrite(student->grades, sizeof(*student->grades),
                                     student->count, stream) == student->count);
  return success ? student : NULL;
}

Student* student_fread(Student* student, FILE* stream) {
  assert(student != NULL);
  assert(stream != NULL);
  char* id = grades_fread_text(stream);
  if (id == NULL) {
    return NULL;
  }
  size_t count;
  Student built;
  bool success = grades_fread_size(&count, stream) &&
                 count <= GRADES_MAX_COLUMNS &&
                 build_fields(&built, id, count, NULL);
  grades_free(id);
  if (!success) {
    return NULL;
  }
  if (count > 0 &&
      fread(built.grades, sizeof(*built.grades), count, stream) != count) {
    release_fields(&built);
    return NULL;
  }
  for (size_t i = 0; i < count; i++) {
    if (!isnan(built.grades[i]) && !student_is_valid_grade(built.grades[i])) {
      release_fields(&built);
      return NULL;
    }
  }
  return adopt(student, &built);
}
