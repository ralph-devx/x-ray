#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>


const float X_RAY_V = 0.1;

struct f_status {
	char		name[30];
	int			pid;
	int			ppid;
	char		state[30];
	int			threads;
	// memory:
	int			vm_size;
	int			vm_rss;
	int			vm_stk;
};


void get_value(const char *buf, const char *key, void *dest, const char *fmt) {
	const char *pos = strstr(buf, key);
	if (pos == NULL) {
		return;
	}
	pos += strlen(key);
	char full_fmt[64];
	snprintf(full_fmt, sizeof(full_fmt), " : %s", fmt);
	sscanf(pos, full_fmt, dest);
}


int get_status(struct f_status *st, char *path) {
	int fd = open(path, O_RDONLY);
	if (fd < 0) {
		perror("fail open");
		return 1;
	}
	char buf[1024];
	ssize_t readed = read(fd, buf, sizeof(buf) - 1);
	if (readed  < 0) {
		perror("fail read");
		close(fd);
		return 1;
	}
	buf[readed] = '\0';

	get_value(buf, "Name",		st->name,		"%29s");
	get_value(buf, "Pid",		&st->pid,		"%d");
	get_value(buf, "PPid",		&st->ppid,		"%d");
	get_value(buf, "State",		st->state,		"%29s");
	get_value(buf, "Threads",	&st->threads,	"%d");
	get_value(buf, "VmSize",	&st->vm_size,	"%d");
	get_value(buf, "VmRSS",		&st->vm_rss,	"%d");
	get_value(buf, "VmStk",		&st->vm_stk,	"%d");

	close(fd);
	return 0;
}


void print_info(struct f_status *st) {
	printf("\nX-RAY v%.1f\n", X_RAY_V);
	puts("────────────────────────────────\n PROCESS INFORMATION\n");
	printf(" Name:			%s\n", st->name);
	printf(" PID:			%d\n", st->pid);
	printf(" Parent PID:		%d\n", st->ppid);
	printf(" State:			%s\n", st->state);
	printf(" Threads:		%d\n", st->threads);
	puts("\n MEMORY\n");
	printf(" Virtual:		%d kB\n", st->vm_size);
	printf(" Resident:		%d kB\n", st->vm_rss);
	printf(" Stack:			%d kB\n", st->vm_stk);
	puts("────────────────────────────────");
}


int main(int argc, char *argv[]) {
	if (argc < 2) {
		printf("[FAIL] PID not passed.\n");
		return 1;
	}
	char proc_path[30];
	snprintf(proc_path, sizeof(proc_path), "/proc/%s/status", argv[1]);
	// printf("### path: %s\n", proc_path);

	struct f_status *st = malloc(sizeof(struct f_status));
	if (!st) {
		perror("[main] Fail malloc");
		return 1;
	}
	if (get_status(st, proc_path) == 0) {
		print_info(st);
	}
	free(st);
	return 0;
}
