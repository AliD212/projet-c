/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include "grades/svg.h"

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#include "grades/histogram.h"

/** Geometry of the drawing, in pixels. */
#define WIDTH 800
#define HEIGHT 500
#define MARGIN_LEFT 80
#define MARGIN_RIGHT 30
#define MARGIN_TOP 80
#define MARGIN_BOTTOM 70
#define PLOT_WIDTH (WIDTH - MARGIN_LEFT - MARGIN_RIGHT)
#define PLOT_HEIGHT (HEIGHT - MARGIN_TOP - MARGIN_BOTTOM)
#define BASELINE (MARGIN_TOP + PLOT_HEIGHT)
#define MAX_X_LABELS 12

/** Colours of the series. */
static const char* const colors[] = {"#4e79a7", "#f28e2b", "#59a14f",
                                     "#e15759", "#b07aa1", "#76b7b2"};
#define COLOR_COUNT (sizeof(colors) / sizeof(colors[0]))

/** Writes a text escaping the characters that are special in XML. */
static bool put_escaped(FILE* stream, const char* text) {
  bool success = true;
  for (; success && *text != '\0'; text++) {
    switch (*text) {
      case '&':
        success = fputs("&amp;", stream) >= 0;
        break;
      case '<':
        success = fputs("&lt;", stream) >= 0;
        break;
      case '>':
        success = fputs("&gt;", stream) >= 0;
        break;
      case '"':
        success = fputs("&quot;", stream) >= 0;
        break;
      case '\'':
        success = fputs("&apos;", stream) >= 0;
        break;
      default:
        success = fputc(*text, stream) != EOF;
        break;
    }
  }
  return success;
}

/** Chooses a graduation step (1, 2 or 5 times a power of ten). */
static size_t choose_step(size_t highest) {
  size_t step = 1;
  while (highest / step > 10) {
    if (highest / (step * 2) <= 10) {
      return step * 2;
    }
    if (highest / (step * 5) <= 10) {
      return step * 5;
    }
    step *= 10;
  }
  return step;
}

/** Writes the head of the document, the title and the subtitle. */
static bool write_head(FILE* stream, const char* title, const char* subtitle) {
  bool success =
      fprintf(stream,
              "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
              "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" "
              "height=\"%d\" viewBox=\"0 0 %d %d\" "
              "font-family=\"sans-serif\" style=\"background:#ffffff\">\n"
              "  <title>",
              WIDTH, HEIGHT, WIDTH, HEIGHT) > 0 &&
      put_escaped(stream, title) && fputs("</title>\n", stream) >= 0 &&
      fprintf(stream,
              "  <text x=\"%d\" y=\"36\" font-size=\"22\" "
              "text-anchor=\"middle\" font-weight=\"bold\">",
              WIDTH / 2) > 0 &&
      put_escaped(stream, title) && fputs("</text>\n", stream) >= 0 &&
      fprintf(stream,
              "  <text x=\"%d\" y=\"58\" font-size=\"14\" "
              "text-anchor=\"middle\" fill=\"#555555\">",
              WIDTH / 2) > 0 &&
      put_escaped(stream, subtitle) && fputs("</text>\n", stream) >= 0;
  return success;
}

/** Writes the vertical axis, its graduations and the grid. */
static bool write_vertical_axis(FILE* stream, size_t top, size_t step) {
  bool success = true;
  for (size_t value = 0; success && value <= top; value += step) {
    double y = BASELINE - (double)value * PLOT_HEIGHT / (double)top;
    success = fprintf(stream,
                      "  <line x1=\"%d\" y1=\"%.2f\" x2=\"%d\" y2=\"%.2f\" "
                      "stroke=\"#dddddd\"/>\n"
                      "  <line x1=\"%d\" y1=\"%.2f\" x2=\"%d\" y2=\"%.2f\" "
                      "stroke=\"#000000\"/>\n"
                      "  <text x=\"%d\" y=\"%.2f\" font-size=\"12\" "
                      "text-anchor=\"end\">%zu</text>\n",
                      MARGIN_LEFT, y, WIDTH - MARGIN_RIGHT, y, MARGIN_LEFT - 5,
                      y, MARGIN_LEFT, y, MARGIN_LEFT - 8, y + 4, value) > 0;
  }
  return success && fprintf(stream,
                            "  <line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" "
                            "stroke=\"#000000\"/>\n",
                            MARGIN_LEFT, MARGIN_TOP, MARGIN_LEFT, BASELINE) > 0;
}

/** Writes the horizontal axis and the bounds of the classes. */
static bool write_horizontal_axis(FILE* stream, const Histogram* histogram) {
  size_t classes = histogram_get_classes(histogram);
  size_t every = (classes + MAX_X_LABELS - 1) / MAX_X_LABELS;
  double slot = (double)PLOT_WIDTH / (double)classes;
  bool success =
      fprintf(stream,
              "  <line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" "
              "stroke=\"#000000\"/>\n",
              MARGIN_LEFT, BASELINE, WIDTH - MARGIN_RIGHT, BASELINE) > 0;
  for (size_t i = 0; success && i <= classes; i++) {
    double x = MARGIN_LEFT + (double)i * slot;
    double bound = i == classes ? histogram_get_max(histogram)
                                : histogram_get_lower_bound(histogram, i);
    success = fprintf(stream,
                      "  <line x1=\"%.2f\" y1=\"%d\" x2=\"%.2f\" y2=\"%d\" "
                      "stroke=\"#000000\"/>\n",
                      x, BASELINE, x, BASELINE + 5) > 0;
    if (success && i % every == 0) {
      success = fprintf(stream,
                        "  <text x=\"%.2f\" y=\"%d\" font-size=\"12\" "
                        "text-anchor=\"middle\">%g</text>\n",
                        x, BASELINE + 20, bound) > 0;
    }
  }
  return success;
}

/** Writes the bars of a series. */
static bool write_bars(FILE* stream, const Histogram* histogram, size_t top,
                       size_t series, size_t series_count, const char* color,
                       bool with_frequencies) {
  size_t classes = histogram_get_classes(histogram);
  double slot = (double)PLOT_WIDTH / (double)classes;
  double width = slot * 0.92 / (double)series_count;
  bool success = true;
  for (size_t i = 0; success && i < classes; i++) {
    size_t frequency = histogram_get_frequency(histogram, i);
    double height = (double)frequency * PLOT_HEIGHT / (double)top;
    double x =
        MARGIN_LEFT + (double)i * slot + slot * 0.04 + (double)series * width;
    success = fprintf(stream,
                      "  <rect x=\"%.2f\" y=\"%.2f\" width=\"%.2f\" "
                      "height=\"%.2f\" fill=\"%s\" stroke=\"#333333\">"
                      "<title>[%g, %g%c %zu</title></rect>\n",
                      x, BASELINE - height, width, height, color,
                      histogram_get_lower_bound(histogram, i),
                      histogram_get_upper_bound(histogram, i),
                      i + 1 == classes ? ']' : ')', frequency) > 0;
    if (success && with_frequencies && frequency > 0) {
      success = fprintf(stream,
                        "  <text x=\"%.2f\" y=\"%.2f\" font-size=\"12\" "
                        "text-anchor=\"middle\">%zu</text>\n",
                        x + width / 2, BASELINE - height - 4, frequency) > 0;
    }
  }
  return success;
}

/** Writes the legend of several series. */
static bool write_legend(FILE* stream, const char* const titles[],
                         size_t count) {
  bool success = true;
  for (size_t i = 0; success && i < count; i++) {
    int y = MARGIN_TOP - 6;
    int x = MARGIN_LEFT + (int)i * 130;
    success = fprintf(stream,
                      "  <rect x=\"%d\" y=\"%d\" width=\"12\" height=\"12\" "
                      "fill=\"%s\"/>\n"
                      "  <text x=\"%d\" y=\"%d\" font-size=\"13\">",
                      x, y - 10, colors[i % COLOR_COUNT], x + 18, y) > 0 &&
              put_escaped(stream, titles[i]) && fputs("</text>\n", stream) >= 0;
  }
  return success;
}

const Histogram* svg_write_histograms(const Histogram* const histograms[],
                                      const char* const titles[], size_t count,
                                      const char* title, FILE* stream) {
  assert(histograms != NULL);
  assert(titles != NULL);
  assert(count >= 1);
  assert(title != NULL);
  assert(stream != NULL);
  size_t highest = 1;
  for (size_t i = 0; i < count; i++) {
    assert(histogram_get_classes(histograms[i]) ==
           histogram_get_classes(histograms[0]));
    assert(histogram_get_min(histograms[i]) ==
           histogram_get_min(histograms[0]));
    assert(histogram_get_max(histograms[i]) ==
           histogram_get_max(histograms[0]));
    if (histogram_get_max_frequency(histograms[i]) > highest) {
      highest = histogram_get_max_frequency(histograms[i]);
    }
  }
  size_t step = choose_step(highest);
  size_t top = (highest + step - 1) / step * step;
  char subtitle[128];
  if (count == 1) {
    (void)snprintf(subtitle, sizeof(subtitle), "Total: %zu students",
                   histogram_get_total(histograms[0]));
  } else {
    (void)snprintf(subtitle, sizeof(subtitle), "Total: %zu students per series",
                   histogram_get_total(histograms[0]));
  }
  bool success = write_head(stream, title, subtitle) &&
                 write_vertical_axis(stream, top, step) &&
                 write_horizontal_axis(stream, histograms[0]);
  for (size_t i = 0; success && i < count; i++) {
    success = write_bars(stream, histograms[i], top, i, count,
                         colors[i % COLOR_COUNT], count == 1);
  }
  if (success && count > 1) {
    success = write_legend(stream, titles, count);
  }
  success = success && fputs("</svg>\n", stream) >= 0 && fflush(stream) == 0;
  return success ? histograms[0] : NULL;
}

const Histogram* svg_write_histogram(const Histogram* histogram,
                                     const char* title, FILE* stream) {
  assert(histogram != NULL);
  assert(title != NULL);
  return svg_write_histograms(&histogram, &title, 1, title, stream);
}
