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

#include "grades/histogram.h"
#include "grades/svg.h"

#include "test-support.inc"

static char* slurp(FILE* stream) {
  int64_t size = ftell(stream);
  char* text = malloc((size_t)size + 1);
  rewind(stream);
  assert(fread(text, 1, (size_t)size, stream) == (size_t)size);
  text[size] = '\0';
  return text;
}

static size_t count_of(const char* text, const char* pattern) {
  size_t count = 0;
  for (const char* p = strstr(text, pattern); p != NULL;
       p = strstr(p + 1, pattern)) {
    count++;
  }
  return count;
}

/** Heights of the bars, in the order of the document. */
static size_t bar_heights(const char* text, double* heights, size_t capacity) {
  size_t count = 0;
  for (const char* rect = strstr(text, "<rect");
       rect != NULL && count < capacity; rect = strstr(rect + 1, "<rect")) {
    const char* height = strstr(rect, "height=\"");
    assert(height != NULL);
    heights[count++] = atof(height + 8);
  }
  return count;
}

static void test_structure(void) {
  const double values[] = {1, 1, 3, 5, 5, 5, 5, 9, 19, 20};
  Histogram* histogram = histogram_create_full(values, 10, 0, 20, 10);
  FILE* stream = tmpfile();
  assert(svg_write_histogram(histogram, "Exam", stream) == histogram);
  char* text = slurp(stream);
  /* an XML document */
  assert(strncmp(text, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg ",
                 44) == 0);
  assert(strstr(text, "xmlns=\"http://www.w3.org/2000/svg\"") != NULL);
  assert(strstr(text, "</svg>") != NULL);
  assert(count_of(text, "<svg") == 1);
  /* title and total */
  assert(strstr(text, "<title>Exam</title>") != NULL);
  assert(strstr(text, ">Exam</text>") != NULL);
  assert(strstr(text, "Total: 10 students") != NULL);
  /* exactly one rect per class, heights proportional to the frequencies */
  assert(count_of(text, "<rect") == 10);
  double heights[10];
  assert(bar_heights(text, heights, 10) == 10);
  double unit = heights[2] / 4; /* class 2 ([4, 6)) contains 4 values */
  assert(unit > 0);
  /* classes: [0,2): 1,1 -> 2; [2,4): 3 -> 1; [4,6): 5,5,5,5 -> 4;
     [8,10): 9 -> 1; [18,20]: 19, 20 -> 2 */
  const double frequencies[] = {2, 1, 4, 0, 1, 0, 0, 0, 0, 2};
  for (size_t i = 0; i < 10; i++) {
    assert(fabs(heights[i] - frequencies[i] * unit) < 0.01);
  }
  /* graduated axes: the bounds of the classes and the frequencies */
  for (int bound = 0; bound <= 20; bound += 2) {
    char label[32];
    snprintf(label, sizeof(label), "text-anchor=\"middle\">%d</text>", bound);
    assert(strstr(text, label) != NULL);
  }
  assert(strstr(text, "text-anchor=\"end\">0</text>") != NULL);
  assert(strstr(text, "text-anchor=\"end\">4</text>") != NULL);
  free(text);
  fclose(stream);
  histogram_destroy(histogram);
}

static void test_escaping(void) {
  Histogram* histogram = histogram_create(0, 20, 2);
  FILE* stream = tmpfile();
  assert(svg_write_histogram(histogram, "A&B <\"C\"> 'D'", stream) != NULL);
  char* text = slurp(stream);
  assert(strstr(text, "A&amp;B &lt;&quot;C&quot;&gt; &apos;D&apos;") != NULL);
  assert(strstr(text, "A&B") == NULL);
  assert(strstr(text, "Total: 0 students") != NULL);
  assert(count_of(text, "<rect") == 2); /* empty histogram: bars of height 0 */
  free(text);
  fclose(stream);
  histogram_destroy(histogram);
}

static void test_many_classes_and_frequencies(void) {
  /* many classes: the labels are thinned out, the document stays valid */
  Histogram* histogram = histogram_create(0, 20, 100);
  for (int i = 0; i < 1234; i++) {
    histogram_add(histogram, (i % 201) / 10.0);
  }
  FILE* stream = tmpfile();
  assert(svg_write_histogram(histogram, "Many", stream) == histogram);
  char* text = slurp(stream);
  assert(count_of(text, "<rect") == 100);
  assert(count_of(text, "y=\"450\"") < 20); /* labels of the bounds */
  assert(strstr(text, "Total: 1234 students") != NULL);
  free(text);
  fclose(stream);
  histogram_destroy(histogram);
}

static void test_superimposed(void) {
  Histogram* a = histogram_create_full((double[]){1, 2, 12}, 3, 0, 20, 4);
  Histogram* b = histogram_create_full((double[]){19, 20, 11}, 3, 0, 20, 4);
  const Histogram* histograms[] = {a, b};
  const char* titles[] = {"Exam", "Project <2>"};
  FILE* stream = tmpfile();
  assert(svg_write_histograms(histograms, titles, 2, "Both", stream) == a);
  char* text = slurp(stream);
  assert(count_of(text, "<rect") == 2 * 4 + 2); /* bars and legend */
  assert(strstr(text, "Project &lt;2&gt;") != NULL);
  assert(strstr(text, "<title>Both</title>") != NULL);
  free(text);
  fclose(stream);
  histogram_destroy(b);
  histogram_destroy(a);
}

static void test_write_error(void) {
  Histogram* histogram = histogram_create(0, 20, 4);
  FILE* input = fopen("/dev/null", "r"); /* not opened for writing */
  assert(svg_write_histogram(histogram, "x", input) == NULL);
  fclose(input);
  FILE* full = fopen("/dev/full", "w");
  if (full != NULL) {
    assert(svg_write_histogram(histogram, "x", full) == NULL);
    fclose(full);
  }
  histogram_destroy(histogram);
}

int main(void) {
  test_structure();
  test_escaping();
  test_many_classes_and_frequencies();
  test_superimposed();
  test_write_error();
  return EXIT_SUCCESS;
}
