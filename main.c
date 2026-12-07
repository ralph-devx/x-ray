#include <stdio.h>
#include <stdlib.h>
#include "lib.h"


int main(int argc, char *argv[]) {
	if (argc < 2) {
		printf("[FAIL] PID not passed.\n");
		return 1;
	};
	char proc_path[30];
	snprintf(proc_path, sizeof(proc_path), "/proc/%s/status", argv[1]);

	struct f_status *st = malloc(sizeof(struct f_status));
	if (!st) {
		perror("[main] Fail malloc");
		return 1;
	}
	if (get_status(st, proc_path) == 0) {
		print_info(st);
	}

	proc_descriptors(argv[1]);
	proc_maps(argv[1]);

	free(st);
	return 0;
}
