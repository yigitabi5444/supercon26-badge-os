#pragma once
#include <stdbool.h>
#include <stddef.h>

// Clock entry/explicit reload only, never ticks. Caller retains the copied bytes.
// No network or writes; false/size0 leaves built-in faces usable.
bool app_manager_clock_faces_load(void *out,size_t capacity,size_t *size);
