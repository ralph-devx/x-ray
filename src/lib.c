/******************************//*!
 * \file
 * \brief	Описание
 * \author
 * \date	Создан:
 * \date	Изменён:
 */

#define _DEFAULT_SOURCE
#include "lib.h"
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <stdint.h>

/*
 *	Data definition:
 */
const int X_RAY_V = 1;

const char *dt_types[] = {
	[DT_UNKNOWN]	= "UNKNOWN",
	[DT_FIFO]		= "FIFO",
	[DT_CHR]		= "CHR",
	[DT_DIR]		= "DIR",
	[DT_BLK]		= "BLK",
	[DT_REG]		= "REG",
	[DT_LNK]		= "LINK",
	[DT_SOCK]		= "SOCKET",
	[DT_WHT]		= "WHT"
};

/*
 *	Function(s) definition:
 */


/**
 * Получить тип DT строкой
 * \param [in] type	тип
 * \return результат
 */
const char *get_dt_type(int type) {
	if (type < 0 || type > DT_WHT || dt_types[type] == NULL) {
		return "UNKNOWN";
	}
	return dt_types[type];
}


void get_value(const char *buf, const char *key, void *dest, const char *fmt) {
	const char *pos = buf;
	while ((pos = strstr(pos, key)) != NULL) {
		if ((pos == buf || *(pos - 1) == '\n') && pos[strlen(key)] == ':') {
			break;
		}
		pos++;
	}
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
	printf("\nX-RAY v%d\n", X_RAY_V);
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


void proc_descriptors(char *pid) {
	char name[30];
	snprintf(name, sizeof(name), "/proc/%s/fd", pid);

	DIR *fd_dir = opendir(name);
	if (!fd_dir) {
		perror("fail proc_descriptors");
		return;
	}

	struct dirent *entry;
	errno = 0;
	char link_path[PATH_MAX];
	char origin_path[PATH_MAX];
	struct stat origin_stat;
	puts("FD\tTYPE\t\tTARGET\n");
	
	while ((entry = readdir(fd_dir)) != NULL) {
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
			continue;
		}
		snprintf(link_path, sizeof(link_path), "%s/%s", name, entry->d_name);
		ssize_t readed = readlink(link_path, origin_path, sizeof(origin_path) - 1);
		if (readed < 0 || stat(link_path, &origin_stat) == -1) {
			continue;
		}
		origin_path[readed] = '\0';
		printf("%s\t%s\t\t%s\n", entry->d_name, get_dt_type(IFTODT(origin_stat.st_mode)), origin_path);
	}

	closedir(fd_dir);
}


void proc_maps(char *pid) {
	char path_maps[30];
	snprintf(path_maps, sizeof(path_maps), "/proc/%s/maps", pid);

	FILE *fd = fopen(path_maps, "r");
	if (!fd) {
		perror("fail open");
		return;
	}
	uintptr_t start;
	uintptr_t end;
	char perms[5];
	uintptr_t offset;
	unsigned int major;
	unsigned int minor;
	unsigned long inode;
	char proc_path[PATH_MAX];
	int bytes_to_end = 0;
	size_t sz = 0;
	size_t total_size = 0;
	size_t regions = 0;

	puts("──────────────────────────────────────────────────────────────\n X-RAY | MEMORY MAP\n");
	printf("%-35s    %-6s    %12s\n\n", "ADDRESS RANGE", "PERM", "SIZE");
	puts("--------------------------------------------------------------");
	char *line = NULL;
	size_t len = 0;
	int parsed = 0;
	while (getline(&line, &len, fd) != -1) {
		parsed = sscanf(line, "%lx-%lx %4s %lx %x:%x %lu %n", 
			&start, &end, perms, &offset,
			&major, &minor, &inode, &bytes_to_end
		);
		if (parsed < 7) {
			continue;
		}
		snprintf(proc_path, sizeof(proc_path), "%s", line + bytes_to_end);
		proc_path[strcspn(proc_path, "\n")] = '\0';
		sz = (end - start) / 1024;
		total_size += sz;
		regions++;

		printf("%016lx - %016lx    %-6s    %8lu KiB\n", 
			start, end, perms, sz
		);
		if (proc_path[0] != '\0') {
			printf("  └─ %s\n\n", proc_path);
		} else {
			puts("  └─ anonymous memory...\n");
		}
		proc_path[0] = '\0';
	}
	free(line);
	puts("--------------------------------------------------------------");
	printf("Total regions:\t\t%zu\n", regions);
	printf("Total mapped size:\t%zu KiB\n", total_size);
	puts("──────────────────────────────────────────────────────────────");
	fclose(fd);
}


int get_status_thread(struct f_status *st, char *path) {
	int fd = open(path, O_RDONLY);
	if (fd < 0) {
		perror("fail open");
		return 1;
	}
	char buf[1024];
	ssize_t readed = read(fd, buf, sizeof(buf) - 1);
	if (readed < 0) {
		perror("fail read");
		close(fd);
		return 1;
	}
	buf[readed] = '\0';

	get_value(buf, "Name",	st->name,	"%29s");
	get_value(buf, "Pid",	&st->pid,	"%d");
	get_value(buf, "State",	st->state,	"%29s");
	get_value(buf, "TGID",	&st->ppid,	"%d");

	close(fd);
	return 0;
}


void proc_threads(char *pid) {
	char name[30];
	snprintf(name, sizeof(name), "/proc/%s/task", pid);

	DIR *fd_dir = opendir(name);
	if (!fd_dir) {
		perror("fail proc_threads");
		return;
	}

	struct dirent *entry;
	errno = 0;
	char thread_path[PATH_MAX];

	while ((entry = readdir(fd_dir)) != NULL) {
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
			continue;
		}
		snprintf(thread_path, sizeof(thread_path), "%s/%s", name, entry->d_name);
		// доделать
	}
	
	closedir(fd_dir);
}