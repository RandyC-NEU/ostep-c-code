#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "common.h"

#define BLOCK_SIZE 4096

static void read_full(int fd, char* buf, size_t len) {
    size_t done = 0;
    while (done < len) {
        ssize_t n = read(fd, buf + done, len - done);
        CHECK(n > 0);
        done += (size_t)n;
    }
}

static void write_full(int fd, const char* buf, size_t len) {
    size_t done = 0;
    while (done < len) {
        ssize_t n = write(fd, buf + done, len - done);
        CHECK(n > 0);
        done += (size_t)n;
    }
}

static off_t find_start(int fd, off_t size, long lines) {
    char buf[BLOCK_SIZE];
    off_t scan_end = size;

    CHECK(lseek(fd, size - 1, SEEK_SET) == size - 1);
    read_full(fd, buf, 1);
    if (buf[0] == '\n') scan_end = size - 1;

    long found = 0;
    off_t pos = scan_end;
    while (pos > 0) {
        off_t chunk = pos < BLOCK_SIZE ? pos : BLOCK_SIZE;
        pos -= chunk;
        CHECK(lseek(fd, pos, SEEK_SET) == pos);
        read_full(fd, buf, (size_t)chunk);
        for (off_t i = chunk - 1; i >= 0; i--) {
            if (buf[i] == '\n' && ++found == lines) return pos + i + 1;
        }
    }
    return 0;
}

int main(int argc, char** argv) {
    char* end = NULL;
    long lines = 0;
    if (argc == 3 && argv[1][0] == '-') lines = strtol(argv[1] + 1, &end, 10);
    if (argc != 3 || argv[1][0] != '-' || end == argv[1] + 1 || *end != '\0' || lines < 0) {
        fprintf(stderr, "usage: %s -<n> <file>\n", argv[0]);
        exit(1);
    }

    int fd = open(argv[2], O_RDONLY);
    if (fd < 0) {
        perror(argv[2]);
        return 1;
    }

    struct stat st;
    CHECK(fstat(fd, &st) == 0);
    if (!S_ISREG(st.st_mode)) {
        fprintf(stderr, "%s: not a regular file\n", argv[2]);
        close(fd);
        return 1;
    }

    if (lines > 0 && st.st_size > 0) {
        off_t start = find_start(fd, st.st_size, lines);
        CHECK(lseek(fd, start, SEEK_SET) == start);

        char buf[BLOCK_SIZE];
        ssize_t n;
        while ((n = read(fd, buf, sizeof(buf))) > 0) {
            write_full(STDOUT_FILENO, buf, (size_t)n);
        }
        CHECK(n == 0);
    }

    close(fd);
    return 0;
}
