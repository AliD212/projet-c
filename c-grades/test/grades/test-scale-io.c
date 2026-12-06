/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "grades/scale.h"

#include "test-support.inc"

static const char* const labels[] = {"CC1", "CC2", "Exam", "Project"};
static const double coefficients[] = {1, 1.5, 3, 2.5};

static void test_to_string(void) {
  scale_init();
  Scale* scale = scale_create_full(4, labels, coefficients, 6);
  assert(strcmp(scale_to_string(scale),
                "Scale(max weight 6): CC1*1 CC2*1.5 Exam*3 Project*2.5") == 0);
  /* usable directly as an argument, without leak */
  char text[200];
  snprintf(text, sizeof(text), "%s", scale_to_string(scale));
  assert(strlen(text) > 10);
  scale_destroy(scale);
  scale_finish();
}

static void test_binary(void) {
  Scale* scale = scale_create_full(4, labels, coefficients, 6.25);
  scale_set_student_label(scale, "");
  FILE* stream = tmpfile();
  assert(scale_fwrite(scale, stream) == scale);
  rewind(stream);
  Scale* read = scale_create_default();
  assert(scale_fread(read, stream) == read);
  assert(scale_equals(read, scale));
  /* nothing more to read */
  assert(scale_fread(read, stream) == NULL);
  assert(scale_equals(read, scale)); /* unchanged on failure */
  /* writing in a stream opened for reading fails */
  FILE* input = fopen("/dev/null", "r");
  assert(scale_fwrite(scale, input) == NULL);
  fclose(input);
  fclose(stream);
  scale_destroy(read);
  scale_destroy(scale);
}

/** Every truncation of a valid binary scale is refused. */
static void test_truncated(void) {
  Scale* scale = scale_create_full(4, labels, coefficients, 6);
  FILE* stream = tmpfile();
  scale_fwrite(scale, stream);
  int64_t size = ftell(stream);
  Scale* read = scale_create_default();
  Scale* reference = scale_create_default();
  for (int64_t length = 0; length < size; length++) {
    rewind(stream);
    char* content = malloc((size_t)size);
    assert(fread(content, 1, (size_t)size, stream) == (size_t)size);
    FILE* cut = tmpfile();
    assert(fwrite(content, 1, (size_t)length, cut) == (size_t)length);
    rewind(cut);
    assert(scale_fread(read, cut) == NULL);
    assert(scale_equals(read, reference));
    fclose(cut);
    free(content);
  }
  scale_destroy(reference);
  scale_destroy(read);
  fclose(stream);
  scale_destroy(scale);
}

static void write_raw(FILE* stream, unsigned count, double max_weight,
                      double coefficient) {
  unsigned int zero = 0;
  fwrite(&count, sizeof(count), 1, stream);
  fwrite(&max_weight, sizeof(max_weight), 1, stream);
  for (unsigned i = 0; i < count; i++) {
    fwrite(&coefficient, sizeof(coefficient), 1, stream);
  }
  for (unsigned i = 0; i < 3 + count; i++) { /* empty texts */
    fwrite(&zero, sizeof(zero), 1, stream);
  }
}

/** Invalid contents are refused even when the structure is complete. */
static void test_invalid_content(void) {
  Scale* read = scale_create_default();
  FILE* stream = tmpfile();
  write_raw(stream, 2, 4.0, 1.0); /* valid */
  rewind(stream);
  assert(scale_fread(read, stream) == read);
  assert(scale_get_count(read) == 2);
  fclose(stream);
  double bad_values[] = {0.0, -1.0};
  for (int i = 0; i < 2; i++) {
    stream = tmpfile();
    write_raw(stream, 2, bad_values[i], 1.0); /* invalid maximal weight */
    rewind(stream);
    assert(scale_fread(read, stream) == NULL);
    fclose(stream);
    stream = tmpfile();
    write_raw(stream, 2, 4.0, bad_values[i]); /* invalid coefficient */
    rewind(stream);
    assert(scale_fread(read, stream) == NULL);
    fclose(stream);
  }
  stream = tmpfile();
  write_raw(stream, 0, 4.0, 1.0); /* no grade */
  rewind(stream);
  assert(scale_fread(read, stream) == NULL);
  fclose(stream);
  stream = tmpfile();
  unsigned int absurd = 4000000000u; /* only the header: it must be refused */
  double weight = 4.0;
  fwrite(&absurd, sizeof(absurd), 1, stream);
  fwrite(&weight, sizeof(weight), 1, stream);
  rewind(stream);
  assert(scale_fread(read, stream) == NULL);
  fclose(stream);
  assert(scale_get_count(read) == 2);
  scale_destroy(read);
}

int main(void) {
  test_to_string();
  test_binary();
  test_truncated();
  test_invalid_content();
  return EXIT_SUCCESS;
}
