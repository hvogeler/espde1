#pragma once

#ifdef __cplusplus
extern "C"
{
#endif

    void trim_string(const char *source, char *dest, int max_length);
    char *extract_filename(const char *path);
    int min_int(int a, int b);

#ifdef __cplusplus
}
#endif
