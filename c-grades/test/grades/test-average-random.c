/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Compares ::student_average with a second implementation written in a very
 * different way (a real sort with qsort on a copy of the data) for thousands
 * of random scales and students.
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "grades/scale.h"
#include "grades/student.h"

#define MAX_COUNT 12

typedef struct {
  size_t index;
  double grade;
} Item;

static int compare(const void* a, const void* b) {
  const Item* x = a;
  const Item* y = b;
  if (x->grade > y->grade) return -1;
  if (x->grade < y->grade) return 1;
  return x->index < y->index ? -1 : (x->index > y->index ? 1 : 0);
}

/** Small deterministic generator (xorshift): the test is reproducible. */
static uint32_t state = 20261209;

static int next_random(void) {
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return (int)(state >> 1);
}

static double reference_average(size_t count, const double* grades,
                                const double* coefficients, double max_weight,
                                double* weights) {
  Item items[MAX_COUNT] = {{0, 0}};
  for (size_t i = 0; i < count; i++) {
    items[i].index = i;
    items[i].grade = isnan(grades[i]) ? 0 : grades[i];
    weights[i] = 0;
  }
  qsort(items, count, sizeof(Item), compare);
  double used = 0, sum = 0;
  for (size_t i = 0; i < count && used < max_weight - 1e-9; i++) {
    double room = max_weight - used;
    double w = coefficients[items[i].index] < room
                   ? coefficients[items[i].index]
                   : room;
    weights[items[i].index] = w;
    used += w;
    sum += w * items[i].grade;
  }
  return sum / used;
}

/** Random multiple of `step` between `step` and `step * steps`. */
static double random_multiple(double step, int steps) {
  return step * (1 + next_random() % steps);
}

int main(void) {
  char label[MAX_COUNT][8];
  const char* labels[MAX_COUNT];
  for (int i = 0; i < MAX_COUNT; i++) {
    snprintf(label[i], sizeof(label[i]), "G%d", i);
    labels[i] = label[i];
  }
  for (int round = 0; round < 5000; round++) {
    size_t count = 1 + (size_t)(next_random() % MAX_COUNT);
    double coefficients[MAX_COUNT];
    double grades[MAX_COUNT];
    double weights[MAX_COUNT];
    double expected_weights[MAX_COUNT];
    for (size_t i = 0; i < count; i++) {
      coefficients[i] = random_multiple(0.25, 12);
      /* few distinct values to get many ties; some absent grades */
      grades[i] =
          next_random() % 5 == 0 ? STUDENT_ABSENT : (next_random() % 9) * 2.5;
    }
    double max_weight = random_multiple(0.25, 40);
    Scale* scale = scale_create_full(count, labels, coefficients, max_weight);
    Student* student = student_create_full("1", count, grades);
    double expected = reference_average(count, grades, coefficients, max_weight,
                                        expected_weights);
    assert(fabs(student_average(student, scale) - expected) < 1e-9);
    student_get_weights(student, scale, weights);
    double total = 0;
    for (size_t i = 0; i < count; i++) {
      assert(fabs(weights[i] - expected_weights[i]) < 1e-9);
      total += weights[i];
    }
    double all = scale_get_total_weight(scale);
    assert(fabs(total - (max_weight < all ? max_weight : all)) < 1e-9);
    student_destroy(student);
    scale_destroy(scale);
  }
  return EXIT_SUCCESS;
}
