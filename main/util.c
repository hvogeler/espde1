#include <stdio.h>
#include <string.h>

void trim_string(const char* source, char* dest, int max_length) {
    if (source == NULL || dest == NULL || max_length < 1) {
        return;
    }
    
    int len = strlen(source);
    
    if (len <= max_length) {
        strcpy(dest, source);
    } else {
        if (max_length >= 3) {
            snprintf(dest, max_length + 1, "%.*s...", max_length - 3, source);
        } else {
            snprintf(dest, max_length + 1, "%.*s", max_length, source);
        }
    }
}