#ifndef NEXORA_FOUNDATION_UTF8_H
#define NEXORA_FOUNDATION_UTF8_H

#include <stddef.h>
#include "nexora/foundation/status.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Validate UTF-8 bytes (strict RFC 3629; rejects overlongs, surrogates and > U+10FFFF). */
nexora_status_t nexora_utf8_validate(const char *data, size_t length);

/* Return the number of bytes in the first UTF-8 code point, or zero if invalid. */
size_t nexora_utf8_codepoint_size(const char *data, size_t available);

#ifdef __cplusplus
}
#endif

#endif
