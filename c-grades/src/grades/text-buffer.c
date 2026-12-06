/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include "grades/text-buffer.h"

#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "grades/grades.h"

#include "grades/text-buffer.inc"

/** Initial capacity of a buffer, in bytes. */
#define INITIAL_CAPACITY 64

/**
 * Makes sure that the buffer can store `length` characters and a final NUL.
 *
 * @return `true` on success, `false` if the allocation failed (the buffer is
 *         then unchanged)
 */
static bool reserve(TextBuffer* buffer, size_t length) {
  if (length == (size_t)-1) {
    return false;  // overflow
  }
  size_t needed = length + 1;
  if (needed <= buffer->capacity) {
    return true;
  }
  size_t capacity = buffer->capacity == 0 ? INITIAL_CAPACITY : buffer->capacity;
  while (capacity < needed) {
    if (capacity > ((size_t)-1) / 2) {
      return false;
    }
    capacity *= 2;
  }
  char* text = grades_realloc(buffer->text, capacity);
  if (text == NULL) {
    return false;
  }
  buffer->text = text;
  buffer->capacity = capacity;
  return true;
}

TextBuffer* text_buffer_create(void) {
  TextBuffer* buffer = grades_malloc(sizeof(*buffer));
  if (buffer != NULL) {
    buffer->text = NULL;
    buffer->length = 0;
    buffer->capacity = 0;
    if (!reserve(buffer, 0)) {
      grades_free(buffer);
      return NULL;
    }
    buffer->text[0] = '\0';
  }
  return buffer;
}

void text_buffer_destroy(TextBuffer* buffer) {
  if (buffer != NULL) {
    grades_free(buffer->text);
    grades_free(buffer);
  }
}

TextBuffer* text_buffer_clear(TextBuffer* buffer) {
  assert(buffer != NULL);
  buffer->length = 0;
  buffer->text[0] = '\0';
  return buffer;
}

TextBuffer* text_buffer_append(TextBuffer* buffer, const char* text) {
  assert(buffer != NULL);
  assert(text != NULL);
  size_t length = strlen(text);
  if (!reserve(buffer, buffer->length + length)) {
    return NULL;
  }
  memcpy(buffer->text + buffer->length, text, length + 1);
  buffer->length += length;
  return buffer;
}

TextBuffer* text_buffer_append_format(TextBuffer* buffer, const char* format,
                                      ...) {
  assert(buffer != NULL);
  assert(format != NULL);
  va_list arguments;
  va_list copy;
  va_start(arguments, format);
  va_copy(copy, arguments);
  // Flawfinder: ignore (the format is given by the callers, as literals)
  int length = vsnprintf(NULL, 0, format, arguments);
  va_end(arguments);
  TextBuffer* result = NULL;
  if (length >= 0 && reserve(buffer, buffer->length + (size_t)length)) {
    // The room has been reserved, vsnprintf writes the text and its final NUL.
    // Flawfinder: ignore (the format is given by the callers, as literals)
    (void)vsnprintf(buffer->text + buffer->length,
                    buffer->capacity - buffer->length, format, copy);
    buffer->length += (size_t)length;
    result = buffer;
  }
  va_end(copy);
  return result;
}

TextBufferStatus text_buffer_read_line(TextBuffer* buffer, FILE* stream) {
  assert(buffer != NULL);
  assert(stream != NULL);
  text_buffer_clear(buffer);
  int c = fgetc(stream);
  if (c == EOF) {
    return ferror(stream) != 0 ? TEXT_BUFFER_ERROR : TEXT_BUFFER_END;
  }
  while (c != EOF && c != '\n') {
    if (c == '\0') {
      return TEXT_BUFFER_INVALID;
    }
    if (!reserve(buffer, buffer->length + 1)) {
      return TEXT_BUFFER_NO_MEMORY;
    }
    buffer->text[buffer->length++] = (char)c;
    buffer->text[buffer->length] = '\0';
    c = fgetc(stream);
  }
  if (c == EOF && ferror(stream) != 0) {
    return TEXT_BUFFER_ERROR;
  }
  if (buffer->length != 0 && buffer->text[buffer->length - 1] == '\r') {
    buffer->text[--buffer->length] = '\0';
  }
  return TEXT_BUFFER_OK;
}

const char* text_buffer_get_text(const TextBuffer* buffer) {
  assert(buffer != NULL);
  return buffer->text;
}

size_t text_buffer_get_length(const TextBuffer* buffer) {
  assert(buffer != NULL);
  return buffer->length;
}
