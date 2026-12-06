/**
 * @file       grades/text-buffer.h
 * @brief      Growable text buffer.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Several parts of the library need to handle texts whose length is not known
 * in advance: the lines of a CSV file (which contain as many columns as the
 * scale has grades) and the strings returned by the `*_to_string` functions.
 * A ::TextBuffer is a string that grows automatically.
 */
#ifndef GRADES_TEXT_BUFFER_H_
#define GRADES_TEXT_BUFFER_H_

#include <stdio.h>

/**
 * A growable text. Use only the `text_buffer_*` functions to manipulate it.
 */
typedef struct _TextBuffer TextBuffer;

/** Result of ::text_buffer_read_line. */
typedef enum {
  TEXT_BUFFER_OK,        /**< a line has been read */
  TEXT_BUFFER_END,       /**< the end of the stream has been reached */
  TEXT_BUFFER_ERROR,     /**< a read error occurred */
  TEXT_BUFFER_NO_MEMORY, /**< the allocation of memory failed */
  TEXT_BUFFER_INVALID    /**< the line contains a NUL character */
} TextBufferStatus;

/**
 * Creates an empty buffer.
 *
 * @return the buffer, or `NULL` if the allocation failed
 */
extern TextBuffer* text_buffer_create(void);

/**
 * Destroys a buffer.
 *
 * @param buffer the buffer to destroy (may be `NULL`)
 */
extern void text_buffer_destroy(TextBuffer* buffer);

/**
 * Empties a buffer (its memory is kept for later use).
 *
 * @param buffer the buffer (not `NULL`)
 *
 * @return the buffer
 */
extern TextBuffer* text_buffer_clear(TextBuffer* buffer);

/**
 * Appends a text to a buffer.
 *
 * @param buffer the buffer (not `NULL`)
 * @param text   the text to append (not `NULL`)
 *
 * @return the buffer, or `NULL` if the allocation failed (the buffer is then
 *         left unchanged)
 */
extern TextBuffer* text_buffer_append(TextBuffer* buffer, const char* text);

/**
 * Appends a formatted text to a buffer (same format as `printf`).
 *
 * @param buffer the buffer (not `NULL`)
 * @param format the format (not `NULL`)
 * @param ...    the values to format
 *
 * @return the buffer, or `NULL` on failure (the buffer is then left
 *         unchanged)
 */
extern TextBuffer* text_buffer_append_format(TextBuffer* buffer,
                                             const char* format, ...);

/**
 * Replaces the content of a buffer by the next line of a stream.
 *
 * The end of line (`\n` or `\r\n`) is not stored.
 *
 * @param buffer the buffer (not `NULL`)
 * @param stream the stream opened for reading (not `NULL`)
 *
 * @return ::TEXT_BUFFER_OK if a line has been read, ::TEXT_BUFFER_END if the
 *         stream was already at its end, otherwise an error status
 */
extern TextBufferStatus text_buffer_read_line(TextBuffer* buffer, FILE* stream);

/**
 * Gives the text stored in a buffer.
 *
 * @param buffer the buffer (not `NULL`)
 *
 * @return the text, valid until the next modification of the buffer
 */
extern const char* text_buffer_get_text(const TextBuffer* buffer);

/**
 * Gives the length of the text stored in a buffer.
 *
 * @param buffer the buffer (not `NULL`)
 *
 * @return the number of characters (without the final NUL)
 */
extern size_t text_buffer_get_length(const TextBuffer* buffer);

#endif  // GRADES_TEXT_BUFFER_H_
