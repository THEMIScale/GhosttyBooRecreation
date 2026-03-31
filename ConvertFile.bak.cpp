#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <signal.h>
#include <time.h>

#define TXT_DIR "../b025fe84-7fa2-4ad3-95e6-f3348fc00a1b"

int GetAllFileNames(const char *dirpath, char ***names, int *count);
int IsTxtFile(const char *name);
void FreeNames(char **names, int count);
void PlayFrames(char **names, int count, const char *dirpath);
void RestoreTerminal();
int CompareByFrameNumber(const void *a, const void *b);

volatile sig_atomic_t interrupted = 0;

void sigint_handler(int sig) {
	(void)sig;
	interrupted = 1;
	RestoreTerminal();
	exit(0);
}

int main() {
	char **names = NULL;
	int n = 0;

	if (GetAllFileNames(TXT_DIR, &names, &n) != 0) {
		fprintf(stderr, "error opening dir: %s\n", TXT_DIR);
		return 1;
	}

	printf("total %d files\n", n);
	qsort(names, n, sizeof(char *), CompareByFrameNumber);
	signal(SIGINT, sigint_handler);
	PlayFrames(names, n, TXT_DIR);
	RestoreTerminal();

	FreeNames(names, n);
	return 0;
}

int GetAllFileNames(const char *dirpath, char ***names, int *count) {
	DIR *dir = opendir(dirpath);
	if (dir == NULL) {
		return -1;
	}

	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL) {
		if (strcmp(entry->d_name, ".") == 0 ||
			strcmp(entry->d_name, "..") == 0) {
			continue;
		}

		char full_path[4096];
		snprintf(full_path, sizeof(full_path), "%s/%s", dirpath, entry->d_name);

		struct stat stat_buf;
		if (stat(full_path, &stat_buf) == -1) {
			continue;
		}

		if (S_ISDIR(stat_buf.st_mode)) {
			GetAllFileNames(full_path, names, count);
		} else {
			if (!IsTxtFile(entry->d_name)) {
				continue;
			}

			const char *relative = full_path + strlen(TXT_DIR);
			char *copy = (char *)malloc(strlen(relative) + 1);
			if (copy == NULL) {
				closedir(dir);
				return -1;
			}
			strcpy(copy, relative);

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

int IsTxtFile(const char *name) {
	size_t len = strlen(name);
	return len > 4 && strcmp(name + len - 4, ".txt") == 0;
}

void FreeNames(char **names, int count) {
	for (int i = 0; i < count; i++) {
		free(names[i]);
	}
	free(names);
}

void PlayFrames(char **names, int count, const char *dirpath) {
	const useconds_t frame_delay = 1000000 / 24;
	char full_path[4096];
	char line[2048];
	struct timespec start, end;

	// 进入替代屏幕，隐藏光标
	printf("\033[?1049h\033[?25l");
	fflush(stdout);

	for (int i = 0; i < count && !interrupted; i++) {
		snprintf(full_path, sizeof(full_path), "%s%s", dirpath, names[i]);
		FILE *file = fopen(full_path, "r");
		if (file == NULL) {
			continue;
		}

		// 只移动光标到左上角，不清屏
		printf("\033[H");
		while (fgets(line, sizeof(line), file) != NULL) {
			fputs(line, stdout);
		}
		fflush(stdout);
		fclose(file);

		// 精确控制帧率
		clock_gettime(CLOCK_MONOTONIC, &start);
		usleep(frame_delay);
		clock_gettime(CLOCK_MONOTONIC, &end);
		// 可扩展：根据实际渲染耗时动态调整sleep
	}
}

void RestoreTerminal() {
	// 恢复光标，退出替代屏幕
	printf("\033[?25h\033[?1049l");
	fflush(stdout);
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