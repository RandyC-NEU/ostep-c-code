#include <time.h>
#include "common.h"

static const char* file_type_name(mode_t mode) {
    if (S_ISREG(mode))  return "regular file";
    if (S_ISDIR(mode))  return "directory";
    if (S_ISLNK(mode))  return "symbolic link";
    if (S_ISCHR(mode))  return "character device";
    if (S_ISBLK(mode))  return "block device";
    if (S_ISFIFO(mode)) return "fifo";
    if (S_ISSOCK(mode)) return "socket";
    return "unknown";
}

static void print_time(const char* label, time_t t) {
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S %z", localtime(&t));
    printf("%s: %s\n", label, buf);
}

static int print_stat(const char* path) {
    struct stat st;
    if (stat(path, &st) != 0) {
        perror(path);
        return 1;
    }

    char perms[11];
    mode_to_string(st.st_mode, perms);

    printf("  File: %s\n", path);
    printf("  Size: %-12lld Blocks: %-10lld IO Block: %-8ld %s\n",
           (long long)st.st_size, (long long)st.st_blocks,
           (long)st.st_blksize, file_type_name(st.st_mode));
    printf("Device: %-12llu Inode: %-11llu Links: %lu\n",
           (unsigned long long)st.st_dev, (unsigned long long)st.st_ino,
           (unsigned long)st.st_nlink);
    printf("Access: (%04o/%s)  Uid: (%u/%s)  Gid: (%u/%s)\n",
           (unsigned)(st.st_mode & 07777), perms,
           (unsigned)st.st_uid, user_name(st.st_uid),
           (unsigned)st.st_gid, group_name(st.st_gid));
    print_time("Access", st.st_atime);
    print_time("Modify", st.st_mtime);
    print_time("Change", st.st_ctime);
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <path>...\n", argv[0]);
        exit(1);
    }

    int failed = 0;
    for (int i = 1; i < argc; i++) {
        if (i > 1) printf("\n");
        failed |= print_stat(argv[i]);
    }
    return failed;
}
