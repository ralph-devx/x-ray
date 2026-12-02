#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/stat.h>


char *file_read(char *path) {
	int fd = open(path, O_RDONLY);
	if (fd < 0) {
		printf("Fail open %s\n", path);
		return NULL;
	}

	// struct stat st;
	// if (fstat(fd, &st) == -1) {
	// 	perror("fstat");
	// 	close(fd);
	// 	return NULL;
	// }
	size_t capacity = 4096;
	size_t total_read = 0;

	// char *buf = malloc(capacity);
	// if (!buf) {
	// 	perror("malloc buf");
	// 	close(fd);
	// 	return NULL;
	// }

	char buf[256];
	ssize_t readed = 0;
	while ((readed = read(fd, buf, 256)) > 0) {
		printf("%s\n", buf);
	}
	
	// ssize_t byt_reads = read(fd, buf, st.st_size + 1);
	buf[readed] = '\0';
	close(fd);
	return buf;
}


// void _info(char *buf) {
// }


int main(int argc, char *argv[]) {
	char proc_path[30];
	snprintf(proc_path, sizeof(proc_path), "/proc/%s/status", argv[1]);
	printf("### path: %s\n", proc_path);

	char *buf = file_read(proc_path);
	printf("%s\n", buf);
}
