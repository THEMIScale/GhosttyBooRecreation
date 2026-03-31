#ifndef CONVERTFILE_H
#define CONVERTFILE_H

#include <stddef.h>

/* Collect all .txt files under base_dir.
 * Returned names are paths relative to base_dir and start with '/'.
 * Caller must free with FreeNames().
 */
int GetAllFileNames(const char *base_dir, char ***names, int *count);

int IsTxtFile(const char *name);
void FreeNames(char **names, int count);

int CompareByFrameNumber(const void *a, const void *b);

#endif /* CONVERTFILE_H */
