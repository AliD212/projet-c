/**
 * @file       test-support.inc
 * @brief      Helpers shared by the unit tests (not part of the library).
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * - a counting allocator that can be told to fail at a given allocation, to
 *   check that no memory leaks on every error path;
 * - a function giving the path of a test data file.
 */
#ifndef TEST_SUPPORT_INC_
#define TEST_SUPPORT_INC_

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grades/grades.h"

/** Marks the helpers that a given test may not use. */
#if defined(__GNUC__)
#define TEST_UNUSED __attribute__((unused))
#else
#define TEST_UNUSED
#endif

static int64_t allocations = 0;      /* number of successful allocations */
static int64_t deallocations = 0;    /* number of releases of a block */
static int64_t attempts = 0;         /* number of allocation requests */
static int64_t failing_attempt = -1; /* the request that fails, -1 for none */
static bool failure_happened = false;

TEST_UNUSED static void* counting_malloc(size_t size) {
  if (attempts++ == failing_attempt) {
    failure_happened = true;
    return NULL;
  }
  allocations++;
  return malloc(size);
}

TEST_UNUSED static void* counting_realloc(void* ptr, size_t size) {
  if (attempts++ == failing_attempt) {
    failure_happened = true;
    return NULL;
  }
  if (ptr == NULL) {
    allocations++;
  }
  return realloc(ptr, size);
}

TEST_UNUSED static void counting_free(void* ptr) {
  if (ptr != NULL) {
    deallocations++;
  }
  free(ptr);
}

/** Installs the counting allocator; the request number `fail` fails. */
TEST_UNUSED static void counting_start(int64_t fail) {
  allocations = 0;
  deallocations = 0;
  attempts = 0;
  failing_attempt = fail;
  failure_happened = false;
  grades_malloc = counting_malloc;
  grades_realloc = counting_realloc;
  grades_free = counting_free;
}

/** Restores the standard allocator. */
TEST_UNUSED static void counting_stop(void) {
  grades_malloc = malloc;
  grades_realloc = realloc;
  grades_free = free;
}

/** Number of blocks allocated and not released yet. */
TEST_UNUSED static int64_t counting_outstanding(void) {
  return allocations - deallocations;
}

/** Builds the path of a file of the `test/data` directory. */
TEST_UNUSED static const char* data_path(const char* name) {
  static char path[1024];
  (void)snprintf(path, sizeof(path), "%s/%s", TEST_DATA_DIR, name);
  return path;
}

/** Opens a data file (the test fails if it cannot). */
TEST_UNUSED static FILE* open_data(const char* name) {
  FILE* stream = fopen(data_path(name), "r");
  if (stream == NULL) {
    (void)fprintf(stderr, "cannot open %s\n", data_path(name));
    exit(EXIT_FAILURE);
  }
  return stream;
}

#endif  // TEST_SUPPORT_INC_
