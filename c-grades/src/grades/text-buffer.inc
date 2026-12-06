/**
 * @file       grades/text-buffer.inc
 * @brief      Private definition of ::TextBuffer (not exported).
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */
#ifndef GRADES_TEXT_BUFFER_INC_
#define GRADES_TEXT_BUFFER_INC_

#include <stddef.h>

/** Definition of ::TextBuffer. */
struct _TextBuffer {
  char* text;      /**< the characters, always terminated by a NUL */
  size_t length;   /**< the number of characters, without the final NUL */
  size_t capacity; /**< the number of bytes allocated for `text` */
};

#endif  // GRADES_TEXT_BUFFER_INC_
