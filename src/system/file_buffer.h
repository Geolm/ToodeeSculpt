#ifndef __FILE_BUFFER_H__
#define __FILE_BUFFER_H__

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Reads the whole file into a caller-provided buffer.
// Returns false when the file cannot be opened or does not fit in buffer_capacity.
bool read_file(const char* filename, void* buffer, size_t buffer_capacity, size_t* out_size);

#ifdef __cplusplus
}
#endif

#endif
