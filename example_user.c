#include <stdio.h>
#include <stdlib.h>

#include "convertfile.h"

int main(void) {
	char **names = NULL;
	int n = 0;
	const char *base = "../b025fe84-7fa2-4ad3-95e6-f3348fc00a1b";
	if (GetAllFileNames(base, &names, &n) != 0) {
		fprintf(stderr, "failed to scan\n");
		return 1;
	}
	printf("found %d txt files\n", n);
	qsort(names, n, sizeof(char *), CompareByFrameNumber);
	if (n > 0) {
		for (int i = 0; i < n; i++)
			printf("%s\n", names[i]);
	}
	FreeNames(names, n);
	return 0;
}
