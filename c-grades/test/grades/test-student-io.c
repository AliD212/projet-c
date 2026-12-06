/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "grades/student.h"

static Student* sample(void) {
  const double grades[] = {12, STUDENT_ABSENT, 14.5, 0, 20};
  Student* student = student_create_full("0021000003", 5, grades);
  assert(student != NULL);
  return student;
}

static void test_copy_clone_equals(void) {
  Student* student = sample();
  Student* clone = student_clone(student);
  assert(clone != NULL && clone != student);
  assert(student_equals(student, clone));
  assert(student_get_id(clone) != student_get_id(student));
  student_set_grade(clone, 0, 11);
  assert(!student_equals(student, clone));
  assert(student_get_grade(student, 0) == 12);
  /* copy into a student of another size */
  Student* other = student_create("x", 1);
  assert(student_copy(other, student) == other);
  assert(student_equals(other, student));
  assert(student_copy(other, other) == other);
  assert(student_equals(other, student));
  /* each field takes part in the comparison */
  student_set_id(other, "y");
  assert(!student_equals(other, student));
  student_copy(other, student);
  student_clear_grade(other, 0);
  assert(!student_equals(other, student));
  student_copy(other, student);
  student_set_grade(other, 1, 0); /* absent is not 0 */
  assert(!student_equals(other, student));
  Student* shorter = student_create("0021000003", 4);
  assert(!student_equals(shorter, student));
  student_destroy(shorter);
  student_destroy(other);
  student_destroy(clone);
  student_destroy(student);
}

static void test_to_string(void) {
  student_init();
  Student* student = sample();
  assert(strcmp(student_to_string(student),
                "Student(0021000003): [12, -, 14.5, 0, 20]") == 0);
  Student* empty = student_create("7", 0);
  assert(strcmp(student_to_string(empty), "Student(7): []") == 0);
  student_destroy(empty);
  student_destroy(student);
  student_finish();
}

static void test_binary(void) {
  Student* student = sample();
  FILE* stream = tmpfile();
  assert(student_fwrite(student, stream) == student);
  Student* second = student_create("", 0);
  assert(student_fwrite(second, stream) == second);
  rewind(stream);
  Student* read = student_create("x", 1);
  assert(student_fread(read, stream) == read);
  assert(student_equals(read, student));
  assert(student_is_present(read, 3) && !student_is_present(read, 1));
  assert(student_fread(read, stream) == read);
  assert(student_equals(read, second));
  assert(student_fread(read, stream) == NULL); /* end of file */
  assert(student_equals(read, second));
  FILE* input = fopen("/dev/null", "r");
  assert(student_fwrite(student, input) == NULL);
  fclose(input);
  fclose(stream);
  student_destroy(read);
  student_destroy(second);
  student_destroy(student);
}

static void test_truncated(void) {
  Student* student = sample();
  FILE* stream = tmpfile();
  student_fwrite(student, stream);
  int64_t size = ftell(stream);
  char* content = malloc((size_t)size);
  rewind(stream);
  assert(fread(content, 1, (size_t)size, stream) == (size_t)size);
  Student* read = student_create("keep", 0);
  for (int64_t length = 0; length < size; length++) {
    FILE* cut = tmpfile();
    fwrite(content, 1, (size_t)length, cut);
    rewind(cut);
    assert(student_fread(read, cut) == NULL);
    assert(strcmp(student_get_id(read), "keep") == 0);
    fclose(cut);
  }
  free(content);
  fclose(stream);
  student_destroy(read);
  student_destroy(student);
}

/** A binary file with an invalid grade is refused. */
static void test_invalid_content(void) {
  const double grades[] = {-1.0, 21.0, INFINITY};
  for (int i = 0; i < 3; i++) {
    FILE* stream = tmpfile();
    unsigned int id_length = 1;
    unsigned int count = 1;
    fwrite(&id_length, sizeof(id_length), 1, stream);
    fwrite("1", 1, 1, stream);
    fwrite(&count, sizeof(count), 1, stream);
    fwrite(&grades[i], sizeof(double), 1, stream);
    rewind(stream);
    Student* read = student_create("keep", 0);
    assert(student_fread(read, stream) == NULL);
    assert(strcmp(student_get_id(read), "keep") == 0);
    student_destroy(read);
    fclose(stream);
  }
  /* an absurd number of grades */
  FILE* stream = tmpfile();
  unsigned int id_length = 0;
  unsigned int count = 4000000000u;
  fwrite(&id_length, sizeof(id_length), 1, stream);
  fwrite(&count, sizeof(count), 1, stream);
  rewind(stream);
  Student* read = student_create("keep", 0);
  assert(student_fread(read, stream) == NULL);
  student_destroy(read);
  fclose(stream);
}

int main(void) {
  test_copy_clone_equals();
  test_to_string();
  test_binary();
  test_truncated();
  test_invalid_content();
  return EXIT_SUCCESS;
}
