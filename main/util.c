#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void trim_string(const char *source, char *dest, int max_length)
{
    if (source == NULL || dest == NULL || max_length < 1)
    {
        return;
    }

    int len = strlen(source);

    if (len <= max_length)
    {
        strcpy(dest, source);
    }
    else
    {
        if (max_length >= 3)
        {
            snprintf(dest, max_length + 1, "%.*s...", max_length - 3, source);
        }
        else
        {
            snprintf(dest, max_length + 1, "%.*s", max_length, source);
        }
    }
}

static inline int is_whitespace(char c)
{
    return (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f');
}

/**
 * Extracts filename from path by cutting off everything before the last '/'
 * and returns a trimmed copy (removes leading/trailing whitespace)
 *
 * @param path Input string (can be NULL)
 * @return Newly allocated string with the result, or NULL if error
 *         Caller must free() the returned string
 */
char *extract_filename(const char *path)
{
    if (path == NULL)
    {
        return NULL;
    }

    // Find the last occurrence of '/'
    const char *last_slash = strrchr(path, '/');
    const char *start;

    if (last_slash == NULL)
    {
        // No '/' found, use the entire string
        start = path;
    }
    else
    {
        // Move past the last '/'
        start = last_slash + 1;
    }

    // Find the start of non-whitespace characters
    while (*start && is_whitespace((unsigned char)*start))
    {
        start++;
    }

    // Find the end of the string (excluding trailing whitespace)
    const char *end = start + strlen(start) - 1;
    while (end >= start && is_whitespace((unsigned char)*end))
    {
        end--;
    }

    // Calculate length of trimmed string
    size_t len = (end >= start) ? (size_t)(end - start + 1) : 0;

    // Allocate memory for the result
    char *result = malloc(len + 1);
    if (result == NULL)
    {
        return NULL; // Memory allocation failed
    }

    // Copy the trimmed substring
    if (len > 0)
    {
        memcpy(result, start, len);
    }
    result[len] = '\0';

    return result;
}

int min_int(int a, int b)
{
    return a < b ? a : b;
}