#include "convertfile.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* Internal recursive collector: base_dir is the original base (for relative
 * paths), dirpath is the current directory being scanned.
 */
static int collect_files_recursive(const char *base_dir, const char *dirpath,
								   char ***names, int *count) {
	DIR *dir = opendir(dirpath);
	if (dir == NULL)
		return -1;

	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL) {
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
			continue;

		char full_path[4096];
		size_t dirlen = strlen(dirpath);
		if (dirlen > 0 && dirpath[dirlen - 1] == '/')
			snprintf(full_path, sizeof(full_path), "%s%s", dirpath,
					 entry->d_name);
		else
			snprintf(full_path, sizeof(full_path), "%s/%s", dirpath,
					 entry->d_name);

		struct stat st;
		if (stat(full_path, &st) == -1)
			continue;

		if (S_ISDIR(st.st_mode)) {
			if (collect_files_recursive(base_dir, full_path, names, count) !=
				0) {
				closedir(dir);
				return -1;
			}
		} else {
			if (!IsTxtFile(entry->d_name))
				continue;

			size_t base_len = strlen(base_dir);
			if (base_len > 1 && base_dir[base_len - 1] == '/')
				base_len--;

			const char *relative = full_path + base_len;
			char *copy;
			if (relative[0] != '/') {
				size_t rl = strlen(relative);
				copy = (char *)malloc(rl + 2);
				if (!copy) {
					closedir(dir);
					return -1;
				}
				copy[0] = '/';
				memcpy(copy + 1, relative, rl + 1);
			} else {
				size_t rl = strlen(relative);
				copy = (char *)malloc(rl + 1);
				if (!copy) {
					closedir(dir);
					return -1;
				}
				memcpy(copy, relative, rl + 1);
			}

			char **tmp =
				(char **)realloc(*names, (*count + 1) * sizeof(char *));
			if (tmp == NULL) {
				free(copy);
				closedir(dir);
				return -1;
			}
			*names = tmp;
			(*names)[*count] = copy;
			(*count)++;
		}
	}

	closedir(dir);
	return 0;
}

int GetAllFileNames(const char *base_dir, char ***names, int *count) {
	if (!base_dir || !names || !count)
		return -1;
	*names = NULL;
	*count = 0;
	return collect_files_recursive(base_dir, base_dir, names, count);
}

int IsTxtFile(const char *name) {
	size_t len = strlen(name);
	return len > 4 && strcmp(name + len - 4, ".txt") == 0;
}

void FreeNames(char **names, int count) {
	if (!names)
		return;
	for (int i = 0; i < count; i++)
		free(names[i]);
	free(names);
}

int CompareByFrameNumber(const void *a, const void *b) {
	const char *const *pa = (const char *const *)a;
	const char *const *pb = (const char *const *)b;
	const char *sa = *pa;
	const char *sb = *pb;

	const char *dotA = strrchr(sa, '.');
	const char *dotB = strrchr(sb, '.');
	if (dotA == NULL || dotB == NULL || dotA - sa < 4 || dotB - sb < 4) {
		return strcmp(sa, sb);
	}

	char bufA[5] = {0};
	char bufB[5] = {0};
	memcpy(bufA, dotA - 4, 4);
	memcpy(bufB, dotB - 4, 4);
	int numA = atoi(bufA);
	int numB = atoi(bufB);
	if (numA < numB)
		return -1;
	if (numA > numB)
		return 1;
	return strcmp(sa, sb);
}
