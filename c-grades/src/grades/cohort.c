/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include "grades/cohort.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "grades/grades.h"
#include "grades/scale.h"
#include "grades/student.h"
#include "grades/text-buffer.h"

#include "grades/cohort.inc"
#include "grades/trace.inc"

/** Signature written at the beginning of a binary file. */
#define SIGNATURE "GRD1"
#define SIGNATURE_SIZE 4

static int init_counter = 0;
static TextBuffer* to_string_buffer = NULL;

bool cohort_init(void) {
  bool result = true;
  if (init_counter++ == 0) {
    GRADES_TRACE("cohort: init\n");
    result = scale_init() && student_init();
  }
  return result;
}

bool cohort_finish(void) {
  if (init_counter == 0) {
    return false;
  }
  bool result = true;
  if (--init_counter == 0) {
    GRADES_TRACE("cohort: finish\n");
    text_buffer_destroy(to_string_buffer);
    to_string_buffer = NULL;
    result = student_finish() && scale_finish();
  }
  return result;
}

/** Releases the fields of a cohort (every pointer is `NULL` or valid). */
static void release_fields(Cohort* cohort) {
  for (size_t i = 0; i < cohort->count; i++) {
    student_destroy(cohort->students[i]);
  }
  grades_free(cohort->students);
  scale_destroy(cohort->scale);
  memset(cohort, 0, sizeof(*cohort));
}

/** Stores a student (that the cohort now owns) at the end of the cohort. */
static bool push(Cohort* cohort, Student* student) {
  if (cohort->count == cohort->capacity) {
    size_t capacity = cohort->capacity == 0 ? 8 : cohort->capacity * 2;
    Student** students =
        grades_realloc(cohort->students, capacity * sizeof(*students));
    if (students == NULL) {
      return false;
    }
    cohort->students = students;
    cohort->capacity = capacity;
  }
  cohort->students[cohort->count++] = student;
  return true;
}

/** Initialises `out` as an empty cohort owning a clone of `scale`. */
static bool build_empty(Cohort* out, const Scale* scale) {
  memset(out, 0, sizeof(*out));
  out->scale = scale_clone(scale);
  return out->scale != NULL;
}

/** Initialises `out` as a deep copy of `src`. */
static bool build_copy(Cohort* out, const Cohort* src) {
  if (!build_empty(out, src->scale)) {
    return false;
  }
  for (size_t i = 0; i < src->count; i++) {
    Student* student = student_clone(src->students[i]);
    if (student == NULL || !push(out, student)) {
      student_destroy(student);
      release_fields(out);
      return false;
    }
  }
  return true;
}

Cohort* cohort_create(const Scale* scale) {
  assert(scale != NULL);
  Cohort* cohort = grades_malloc(sizeof(*cohort));
  if (cohort != NULL && !build_empty(cohort, scale)) {
    grades_free(cohort);
    cohort = NULL;
  }
  return cohort;
}

Cohort* cohort_create_default(void) {
  Scale* scale = scale_create_default();
  if (scale == NULL) {
    return NULL;
  }
  Cohort* cohort = cohort_create(scale);
  scale_destroy(scale);
  return cohort;
}

void cohort_destroy(Cohort* cohort) {
  if (cohort != NULL) {
    release_fields(cohort);
    grades_free(cohort);
  }
}

Cohort* cohort_copy(Cohort* dest, const Cohort* src) {
  assert(dest != NULL);
  assert(src != NULL);
  if (dest != src) {
    Cohort built;
    if (!build_copy(&built, src)) {
      return NULL;
    }
    release_fields(dest);
    *dest = built;
  }
  return dest;
}

Cohort* cohort_clone(const Cohort* src) {
  assert(src != NULL);
  Cohort* cohort = grades_malloc(sizeof(*cohort));
  if (cohort != NULL && !build_copy(cohort, src)) {
    grades_free(cohort);
    cohort = NULL;
  }
  return cohort;
}

bool cohort_equals(const Cohort* a, const Cohort* b) {
  assert(a != NULL);
  assert(b != NULL);
  if (a->count != b->count || !scale_equals(a->scale, b->scale)) {
    return false;
  }
  for (size_t i = 0; i < a->count; i++) {
    if (!student_equals(a->students[i], b->students[i])) {
      return false;
    }
  }
  return true;
}

const Scale* cohort_get_scale(const Cohort* cohort) {
  assert(cohort != NULL);
  return cohort->scale;
}

Cohort* cohort_set_scale(Cohort* cohort, const Scale* scale) {
  assert(cohort != NULL);
  assert(scale != NULL);
  assert(scale_get_count(scale) == scale_get_count(cohort->scale));
  return scale_copy(cohort->scale, scale) == NULL ? NULL : cohort;
}

size_t cohort_get_count(const Cohort* cohort) {
  assert(cohort != NULL);
  return cohort->count;
}

Student* cohort_get_student(const Cohort* cohort, size_t index) {
  assert(cohort != NULL);
  assert(index < cohort->count);
  return cohort->students[index];
}

Student* cohort_find(const Cohort* cohort, const char* id) {
  assert(cohort != NULL);
  assert(id != NULL);
  for (size_t i = 0; i < cohort->count; i++) {
    if (strcmp(student_get_id(cohort->students[i]), id) == 0) {
      return cohort->students[i];
    }
  }
  return NULL;
}

Student* cohort_add(Cohort* cohort, const Student* student) {
  assert(cohort != NULL);
  assert(student != NULL);
  assert(student_is_compatible(student, cohort->scale));
  Student* clone = student_clone(student);
  if (clone != NULL && !push(cohort, clone)) {
    student_destroy(clone);
    clone = NULL;
  }
  return clone;
}

double cohort_get_average(const Cohort* cohort, size_t index) {
  assert(cohort != NULL);
  assert(index < cohort->count);
  return student_average(cohort->students[index], cohort->scale);
}

const char* cohort_to_string(const Cohort* cohort) {
  assert(cohort != NULL);
  if (to_string_buffer == NULL) {
    to_string_buffer = text_buffer_create();
    if (to_string_buffer == NULL) {
      return NULL;
    }
  }
  TextBuffer* buffer = text_buffer_clear(to_string_buffer);
  const char* text = scale_to_string(cohort->scale);
  buffer = text == NULL ? NULL : text_buffer_append(buffer, text);
  for (size_t i = 0; buffer != NULL && i < cohort->count; i++) {
    text = student_to_string(cohort->students[i]);
    buffer = text == NULL ? NULL : text_buffer_append(buffer, "\n");
    buffer = buffer == NULL ? NULL : text_buffer_append(buffer, text);
  }
  return buffer == NULL ? NULL : text_buffer_get_text(buffer);
}

const Cohort* cohort_fwrite(const Cohort* cohort, FILE* stream) {
  assert(cohort != NULL);
  assert(stream != NULL);
  bool success =
      fwrite(SIGNATURE, 1, SIGNATURE_SIZE, stream) == SIGNATURE_SIZE &&
      scale_fwrite(cohort->scale, stream) != NULL &&
      grades_fwrite_size(cohort->count, stream);
  for (size_t i = 0; success && i < cohort->count; i++) {
    success = student_fwrite(cohort->students[i], stream) != NULL;
  }
  return success ? cohort : NULL;
}

/** Reads the students of a binary file into `built`. */
static bool read_students(Cohort* built, FILE* stream) {
  size_t count;
  if (!grades_fread_size(&count, stream)) {
    return false;
  }
  Student* student = student_create("", 0);
  bool success = student != NULL;
  for (size_t i = 0; success && i < count; i++) {
    success = student_fread(student, stream) != NULL &&
              student_is_compatible(student, built->scale);
    if (success) {
      Student* clone = student_clone(student);
      success = clone != NULL && push(built, clone);
      if (!success) {
        student_destroy(clone);
      }
    }
  }
  student_destroy(student);
  return success;
}

Cohort* cohort_fread(Cohort* cohort, FILE* stream) {
  assert(cohort != NULL);
  assert(stream != NULL);
  char signature[SIGNATURE_SIZE];
  if (fread(signature, 1, SIGNATURE_SIZE, stream) != SIGNATURE_SIZE ||
      memcmp(signature, SIGNATURE, SIGNATURE_SIZE) != 0) {
    return NULL;
  }
  Cohort built;
  if (!build_empty(&built, cohort->scale)) {
    return NULL;
  }
  if (scale_fread(built.scale, stream) == NULL ||
      !read_students(&built, stream)) {
    release_fields(&built);
    return NULL;
  }
  release_fields(cohort);
  *cohort = built;
  return cohort;
}
