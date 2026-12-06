/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include "grades/grades.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grades/cohort.h"
#include "grades/histogram.h"
#include "grades/scale.h"
#include "grades/student.h"

#include "grades/trace.inc"

void* (*grades_malloc)(size_t size) = malloc;
void* (*grades_realloc)(void* ptr, size_t size) = realloc;
void (*grades_free)(void* ptr) = free;

static int init_counter = 0;

char* grades_strdup(const char* text) {
  assert(text != NULL);
  size_t length = strlen(text);
  char* copy = grades_malloc(length + 1);
  if (copy != NULL) {
    memcpy(copy, text, length + 1);
  }
  return copy;
}

bool grades_init(void) {
  bool result = true;
  if (init_counter++ == 0) {
    GRADES_TRACE("grades: init\n");
    result =
        scale_init() && student_init() && cohort_init() && histogram_init();
  }
  return result;
}

bool grades_finish(void) {
  if (init_counter == 0) {
    return false;
  }
  bool result = true;
  if (--init_counter == 0) {
    GRADES_TRACE("grades: finish\n");
    result = histogram_finish() && cohort_finish() && student_finish() &&
             scale_finish();
  }
  return result;
}

bool grades_fwrite_size(size_t value, FILE* stream) {
  assert(stream != NULL);
  if (value > UINT32_MAX) {
    return false;
  }
  uint32_t portable = (uint32_t)value;
  return fwrite(&portable, sizeof(portable), 1, stream) == 1;
}

bool grades_fread_size(size_t* value, FILE* stream) {
  assert(value != NULL);
  assert(stream != NULL);
  uint32_t portable;
  if (fread(&portable, sizeof(portable), 1, stream) != 1) {
    return false;
  }
  *value = portable;
  return true;
}

bool grades_fwrite_text(const char* text, FILE* stream) {
  assert(text != NULL);
  assert(stream != NULL);
  size_t length = strlen(text);
  if (length > GRADES_MAX_TEXT || !grades_fwrite_size(length, stream)) {
    return false;
  }
  return length == 0 || fwrite(text, 1, length, stream) == length;
}

char* grades_fread_text(FILE* stream) {
  assert(stream != NULL);
  size_t length;
  if (!grades_fread_size(&length, stream) || length > GRADES_MAX_TEXT) {
    return NULL;
  }
  char* text = grades_malloc(length + 1);
  if (text == NULL) {
    return NULL;
  }
  bool complete = length == 0 || fread(text, 1, length, stream) == length;
  text[length] = '\0';
  if (!complete || memchr(text, '\0', length) != NULL) {
    grades_free(text);
    return NULL;
  }
  return text;
}
