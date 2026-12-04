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

/******************************//*!
	Описание
	\param[out]	a	...
	\param[in]	b	...
	\return			...
*/
