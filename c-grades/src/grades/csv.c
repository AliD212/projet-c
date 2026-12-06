/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include "grades/csv.h"

#include <assert.h>
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grades/cohort.h"
#include "grades/grades.h"
#include "grades/scale.h"
#include "grades/student.h"
#include "grades/text-buffer.h"

/**
 * Everything needed while reading a stream. All the resources are kept in
 * the structure so that one function releases them whatever the way the
 * reading ends.
 */
typedef struct _Reader {
  FILE* stream;
  char* error; /**< where to write the error message */
  size_t error_size;
  size_t line_number;      /**< number of the last line read */
  TextBuffer* header_line; /**< the first line (fields point into it) */
  TextBuffer* line;        /**< the current line (fields point into it) */
  char** header_fields;    /**< the fields of the first line */
  char** fields;           /**< the fields of the current line */
  size_t columns;          /**< number of columns of the file */
  double* values;          /**< the grades of the current student */
  Scale* scale;
  Student* student; /**< student reused for every line */
  Cohort* cohort;
} Reader;

/** Writes the error message (only the first one is kept). */
static void fail(Reader* reader, const char* format, ...) {
  if (reader->error != NULL && reader->error_size > 0 &&
      reader->error[0] == '\0') {
    va_list arguments;
    va_start(arguments, format);
    // Flawfinder: ignore (the format is given by the callers, as literals)
    (void)vsnprintf(reader->error, reader->error_size, format, arguments);
    va_end(arguments);
  }
}

static void reader_start(Reader* reader, FILE* stream, char* error,
                         size_t error_size) {
  memset(reader, 0, sizeof(*reader));
  reader->stream = stream;
  reader->error = error;
  reader->error_size = error_size;
  if (error != NULL && error_size > 0) {
    error[0] = '\0';
  }
}

static void reader_release(Reader* reader) {
  text_buffer_destroy(reader->header_line);
  text_buffer_destroy(reader->line);
  grades_free(reader->header_fields);
  grades_free(reader->fields);
  grades_free(reader->values);
  scale_destroy(reader->scale);
  student_destroy(reader->student);
  cohort_destroy(reader->cohort);
}

/**
 * Reads the next line into `buffer`.
 *
 * @param skip_empty ignore the empty lines
 *
 * @return `true` if a line has been read, `false` at the end of the stream or
 *         on error (an error message is written, `*ended` tells which case)
 */
static bool next_line(Reader* reader, TextBuffer* buffer, bool skip_empty,
                      bool* ended) {
  *ended = false;
  while (true) {
    TextBufferStatus status = text_buffer_read_line(buffer, reader->stream);
    if (status == TEXT_BUFFER_OK) {
      reader->line_number++;
      if (skip_empty && text_buffer_get_length(buffer) == 0) {
        continue;
      }
      return true;
    }
    if (status == TEXT_BUFFER_END) {
      *ended = true;
    } else if (status == TEXT_BUFFER_NO_MEMORY) {
      fail(reader, "out of memory");
    } else if (status == TEXT_BUFFER_INVALID) {
      fail(reader, "line %zu: the file is not a text file",
           reader->line_number + 1);
    } else {
      fail(reader, "read error");
    }
    return false;
  }
}

/** Counts the cells of a line. */
static size_t count_fields(const char* line) {
  size_t count = 1;
  for (const char* comma = strchr(line, ','); comma != NULL;
       comma = strchr(comma + 1, ',')) {
    count++;
  }
  return count;
}

/** Splits a line in place: every comma is replaced by a NUL. */
static void split_fields(char* line, char* fields[]) {
  size_t index = 0;
  fields[index++] = line;
  for (char* comma = strchr(line, ','); comma != NULL;
       comma = strchr(comma, ',')) {
    *comma++ = '\0';
    fields[index++] = comma;
  }
}

/**
 * Converts a cell into a number. Only decimal numbers are accepted (optional
 * sign, digits, optional point, optional exponent), surrounded by spaces if
 * needed: `nan`, `inf` and hexadecimal numbers are refused.
 */
static bool parse_number(const char* text, double* value) {
  while (*text == ' ' || *text == '\t') {
    text++;
  }
  const char* cursor = text;
  if (*cursor == '+' || *cursor == '-') {
    cursor++;
  }
  size_t digits = 0;
  while (isdigit((unsigned char)*cursor)) {
    cursor++;
    digits++;
  }
  if (*cursor == '.') {
    cursor++;
    while (isdigit((unsigned char)*cursor)) {
      cursor++;
      digits++;
    }
  }
  if (digits == 0) {
    return false;
  }
  if (*cursor == 'e' || *cursor == 'E') {
    cursor++;
    if (*cursor == '+' || *cursor == '-') {
      cursor++;
    }
    if (!isdigit((unsigned char)*cursor)) {
      return false;
    }
    while (isdigit((unsigned char)*cursor)) {
      cursor++;
    }
  }
  const char* end = cursor;
  while (*cursor == ' ' || *cursor == '\t') {
    cursor++;
  }
  if (*cursor != '\0') {
    return false;
  }
  (void)end;
  *value = strtod(text, NULL);
  return isfinite(*value);
}

/** Tells if a cell is empty (nothing but spaces). */
static bool is_blank(const char* text) {
  return text[strspn(text, " \t")] == '\0';
}

/** Reads the first line and allocates what depends on the number of columns. */
static bool read_header(Reader* reader) {
  bool ended;
  reader->header_line = text_buffer_create();
  reader->line = text_buffer_create();
  if (reader->header_line == NULL || reader->line == NULL) {
    fail(reader, "out of memory");
    return false;
  }
  if (!next_line(reader, reader->header_line, true, &ended)) {
    if (ended) {
      fail(reader, "the file is empty: the first line (labels) is missing");
    }
    return false;
  }
  char* line = (char*)text_buffer_get_text(reader->header_line);
  reader->columns = count_fields(line);
  if (reader->columns < 3 || reader->columns > GRADES_MAX_COLUMNS + 2) {
    fail(reader,
         "line %zu: found %zu column(s), expected between 3 and %d (student, "
         "at least one grade, average)",
         reader->line_number, reader->columns, GRADES_MAX_COLUMNS + 2);
    return false;
  }
  reader->header_fields =
      grades_malloc(reader->columns * sizeof(*reader->header_fields));
  reader->fields = grades_malloc(reader->columns * sizeof(*reader->fields));
  reader->values =
      grades_malloc((reader->columns - 2) * sizeof(*reader->values));
  if (reader->header_fields == NULL || reader->fields == NULL ||
      reader->values == NULL) {
    fail(reader, "out of memory");
    return false;
  }
  split_fields(line, reader->header_fields);
  return true;
}

/** Reads the coefficient line and builds the scale. */
static bool read_coefficients(Reader* reader) {
  bool ended;
  if (!next_line(reader, reader->line, true, &ended)) {
    if (ended) {
      fail(reader, "the second line (coefficients) is missing");
    }
    return false;
  }
  char* line = (char*)text_buffer_get_text(reader->line);
  size_t found = count_fields(line);
  if (found != reader->columns) {
    fail(reader,
         "line %zu: inconsistent number of columns (found %zu, expected %zu)",
         reader->line_number, found, reader->columns);
    return false;
  }
  split_fields(line, reader->fields);
  size_t count = reader->columns - 2;
  double max_weight;
  for (size_t i = 0; i < count; i++) {
    const char* label = reader->header_fields[i + 1];
    if (!parse_number(reader->fields[i + 1], &reader->values[i])) {
      fail(reader,
           "line %zu, column %zu (%s): the coefficient '%s' is not a number",
           reader->line_number, i + 2, label, reader->fields[i + 1]);
      return false;
    }
    if (reader->values[i] <= 0.0) {
      fail(reader,
           "line %zu, column %zu (%s): the coefficient must be strictly "
           "positive",
           reader->line_number, i + 2, label);
      return false;
    }
  }
  if (!parse_number(reader->fields[count + 1], &max_weight)) {
    fail(reader,
         "line %zu, column %zu: the maximal weight '%s' is not a number",
         reader->line_number, count + 2, reader->fields[count + 1]);
    return false;
  }
  if (max_weight <= 0.0) {
    fail(reader,
         "line %zu, column %zu: the maximal weight must be strictly positive",
         reader->line_number, count + 2);
    return false;
  }
  reader->scale =
      scale_create_full(count, (const char* const*)&reader->header_fields[1],
                        reader->values, max_weight);
  if (reader->scale == NULL ||
      scale_set_student_label(reader->scale, reader->header_fields[0]) ==
          NULL ||
      scale_set_coefficient_label(reader->scale, reader->fields[0]) == NULL ||
      scale_set_average_label(reader->scale,
                              reader->header_fields[count + 1]) == NULL) {
    fail(reader, "out of memory");
    return false;
  }
  return true;
}

/** Reads one student line (already split) into the reusable student. */
static bool read_student(Reader* reader) {
  size_t count = reader->columns - 2;
  for (size_t i = 0; i < count; i++) {
    const char* cell = reader->fields[i + 1];
    if (is_blank(cell)) {
      reader->values[i] = STUDENT_ABSENT;
      continue;
    }
    if (!parse_number(cell, &reader->values[i])) {
      fail(reader, "line %zu, column %zu (%s): the grade '%s' is not a number",
           reader->line_number, i + 2, scale_get_label(reader->scale, i), cell);
      return false;
    }
    if (!student_is_valid_grade(reader->values[i])) {
      fail(reader,
           "line %zu, column %zu (%s): the grade '%s' is outside [0, 20]",
           reader->line_number, i + 2, scale_get_label(reader->scale, i), cell);
      return false;
    }
  }
  if (student_fill_full(reader->student, reader->fields[0], count,
                        reader->values) == NULL ||
      cohort_add(reader->cohort, reader->student) == NULL) {
    fail(reader, "out of memory");
    return false;
  }
  return true;
}

/** Reads all the student lines. */
static bool read_students(Reader* reader) {
  reader->cohort = cohort_create(reader->scale);
  reader->student = student_create("", 0);
  if (reader->cohort == NULL || reader->student == NULL) {
    fail(reader, "out of memory");
    return false;
  }
  bool ended;
  while (next_line(reader, reader->line, true, &ended)) {
    char* line = (char*)text_buffer_get_text(reader->line);
    size_t found = count_fields(line);
    if (found != reader->columns) {
      fail(reader,
           "line %zu: inconsistent number of columns (found %zu, expected %zu)",
           reader->line_number, found, reader->columns);
      return false;
    }
    split_fields(line, reader->fields);
    if (!read_student(reader)) {
      return false;
    }
  }
  return ended;
}

Scale* csv_read_scale(FILE* stream, char* error, size_t error_size) {
  assert(stream != NULL);
  Reader reader;
  reader_start(&reader, stream, error, error_size);
  Scale* result = NULL;
  if (read_header(&reader) && read_coefficients(&reader)) {
    result = reader.scale;
    reader.scale = NULL;
  }
  reader_release(&reader);
  return result;
}

Cohort* csv_read_cohort(FILE* stream, char* error, size_t error_size) {
  assert(stream != NULL);
  Reader reader;
  reader_start(&reader, stream, error, error_size);
  Cohort* result = NULL;
  if (read_header(&reader) && read_coefficients(&reader) &&
      read_students(&reader)) {
    result = reader.cohort;
    reader.cohort = NULL;
  }
  reader_release(&reader);
  return result;
}

/** Writes a number with at most 15 significant digits (no useless zero). */
static bool put_number(FILE* stream, double value) {
  return fprintf(stream, "%.15g", value) > 0;
}

const Scale* csv_write_scale(const Scale* scale, FILE* stream) {
  assert(scale != NULL);
  assert(stream != NULL);
  size_t count = scale_get_count(scale);
  bool success = fputs(scale_get_student_label(scale), stream) >= 0;
  for (size_t i = 0; success && i < count; i++) {
    success = fputc(',', stream) != EOF &&
              fputs(scale_get_label(scale, i), stream) >= 0;
  }
  success = success &&
            fprintf(stream, ",%s\n", scale_get_average_label(scale)) > 0 &&
            fputs(scale_get_coefficient_label(scale), stream) >= 0;
  for (size_t i = 0; success && i < count; i++) {
    success = fputc(',', stream) != EOF &&
              put_number(stream, scale_get_coefficient(scale, i));
  }
  success = success && fputc(',', stream) != EOF &&
            put_number(stream, scale_get_max_weight(scale)) &&
            fputc('\n', stream) != EOF;
  return success ? scale : NULL;
}

/** Writes one student line. */
static bool write_student(const Cohort* cohort, size_t index, FILE* stream,
                          bool with_average) {
  const Student* student = cohort_get_student(cohort, index);
  bool success = fputs(student_get_id(student), stream) >= 0;
  for (size_t i = 0; success && i < student_get_count(student); i++) {
    success = fputc(',', stream) != EOF;
    if (success && student_is_present(student, i)) {
      success = put_number(stream, student_get_grade(student, i));
    }
  }
  success = success && fputc(',', stream) != EOF;
  if (success && with_average) {
    success = fprintf(stream, "%.2f", cohort_get_average(cohort, index)) > 0;
  }
  return success && fputc('\n', stream) != EOF;
}

const Cohort* csv_write_cohort(const Cohort* cohort, FILE* stream,
                               bool with_averages) {
  assert(cohort != NULL);
  assert(stream != NULL);
  bool success = csv_write_scale(cohort_get_scale(cohort), stream) != NULL;
  for (size_t i = 0; success && i < cohort_get_count(cohort); i++) {
    success = write_student(cohort, i, stream, with_averages);
  }
  return success && fflush(stream) == 0 ? cohort : NULL;
}
