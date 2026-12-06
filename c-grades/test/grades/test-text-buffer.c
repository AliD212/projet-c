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

#include "grades/text-buffer.h"

#include "test-support.inc"

static FILE* stream_with(const char* content, size_t length) {
  FILE* stream = tmpfile();
  assert(stream != NULL);
  assert(fwrite(content, 1, length, stream) == length);
  rewind(stream);
  return stream;
}

static void test_append(void) {
  TextBuffer* buffer = text_buffer_create();
  assert(buffer != NULL);
  assert(text_buffer_get_length(buffer) == 0);
  assert(strcmp(text_buffer_get_text(buffer), "") == 0);
  assert(text_buffer_append(buffer, "abc") == buffer);
  assert(text_buffer_append(buffer, "") == buffer);
  assert(text_buffer_append_format(buffer, "-%d-%s", 42, "x") == buffer);
  assert(strcmp(text_buffer_get_text(buffer), "abc-42-x") == 0);
  assert(text_buffer_get_length(buffer) == 8);
  /* growth far beyond the initial capacity */
  for (int i = 0; i < 1000; i++) {
    assert(text_buffer_append_format(buffer, "%05d", i) == buffer);
  }
  assert(text_buffer_get_length(buffer) == 8 + 5000);
  assert(strncmp(text_buffer_get_text(buffer) + 8, "00000000010000200003",
                 20) == 0);
  assert(text_buffer_clear(buffer) == buffer);
  assert(text_buffer_get_length(buffer) == 0);
  assert(strcmp(text_buffer_get_text(buffer), "") == 0);
  text_buffer_destroy(buffer);
  text_buffer_destroy(NULL);
}

static void test_read_line(void) {
  const char content[] = "first\r\nsecond\n\nlast without end of line";
  FILE* stream = stream_with(content, sizeof(content) - 1);
  TextBuffer* buffer = text_buffer_create();
  assert(text_buffer_read_line(buffer, stream) == TEXT_BUFFER_OK);
  assert(strcmp(text_buffer_get_text(buffer), "first") == 0);
  assert(text_buffer_read_line(buffer, stream) == TEXT_BUFFER_OK);
  assert(strcmp(text_buffer_get_text(buffer), "second") == 0);
  assert(text_buffer_read_line(buffer, stream) == TEXT_BUFFER_OK);
  assert(text_buffer_get_length(buffer) == 0);
  assert(text_buffer_read_line(buffer, stream) == TEXT_BUFFER_OK);
  assert(strcmp(text_buffer_get_text(buffer), "last without end of line") == 0);
  assert(text_buffer_read_line(buffer, stream) == TEXT_BUFFER_END);
  assert(text_buffer_get_length(buffer) == 0);
  fclose(stream);

  /* a very long line */
  char* long_line = malloc(100001);
  memset(long_line, 'x', 100000);
  long_line[100000] = '\n';
  stream = stream_with(long_line, 100001);
  assert(text_buffer_read_line(buffer, stream) == TEXT_BUFFER_OK);
  assert(text_buffer_get_length(buffer) == 100000);
  fclose(stream);
  free(long_line);

  /* a NUL character is refused */
  stream = stream_with("ab\0cd\n", 6);
  assert(text_buffer_read_line(buffer, stream) == TEXT_BUFFER_INVALID);
  fclose(stream);

  /* a read error: the stream is opened for writing only */
  stream = fopen("/dev/null", "w");
  assert(stream != NULL);
  assert(text_buffer_read_line(buffer, stream) == TEXT_BUFFER_ERROR);
  fclose(stream);
  text_buffer_destroy(buffer);
}

static void test_allocation_failures(void) {
  for (int64_t fail = 0;; fail++) {
    counting_start(fail);
    TextBuffer* buffer = text_buffer_create();
    bool ok = buffer != NULL;
    if (ok) {
      char big[200];
      memset(big, 'a', sizeof(big) - 1);
      big[sizeof(big) - 1] = '\0';
      ok = text_buffer_append(buffer, "short") != NULL;
      if (!ok) {
        assert(strcmp(text_buffer_get_text(buffer), "") == 0);
      } else {
        ok = text_buffer_append(buffer, big) != NULL;
        if (!ok) { /* unchanged on failure */
          assert(strcmp(text_buffer_get_text(buffer), "short") == 0);
        }
      }
      if (ok) {
        ok = text_buffer_append_format(buffer, "%s%s", big, big) != NULL;
        if (!ok) {
          assert(text_buffer_get_length(buffer) == 204);
        }
      }
    }
    text_buffer_destroy(buffer);
    assert(counting_outstanding() == 0);
    counting_stop();
    if (!failure_happened) {
      assert(ok);
      break;
    }
    assert(fail < 100);
  }
}

int main(void) {
  test_append();
  test_read_line();
  test_allocation_failures();
  return EXIT_SUCCESS;
}
