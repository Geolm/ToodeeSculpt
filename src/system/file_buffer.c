#include "file_buffer.h"
#include <stdio.h>

bool read_file(const char* filename, void* buffer, size_t buffer_capacity, size_t* out_size)
{
    FILE* f = fopen(filename, "rb");
    if (f == NULL)
        return false;
    fseek(f, 0L, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0L, SEEK_SET);
    if (file_size < 0 || (size_t)file_size > buffer_capacity || fread(buffer, 1, (size_t)file_size, f) != (size_t)file_size)
    {
        fclose(f);
        return false;
    }
    fclose(f);
    *out_size = (size_t)file_size;
    return true;
}
