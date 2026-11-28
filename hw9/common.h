#ifndef COMMON_H
#define COMMON_H

#include <grp.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>

#define CHECK(expr)                                                         \
    do {                                                                    \
        if (!(expr)) {                                                      \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, \
                    #expr);                                                 \
            exit(1);                                                        \
        }                                                                   \
    } while (0)

static inline char file_type_char(mode_t mode) {
    if (S_ISDIR(mode))  return 'd';
    if (S_ISLNK(mode))  return 'l';
    if (S_ISCHR(mode))  return 'c';
    if (S_ISBLK(mode))  return 'b';
    if (S_ISFIFO(mode)) return 'p';
    if (S_ISSOCK(mode)) return 's';
    return '-';
}

static inline void mode_to_string(mode_t mode, char* out) {
    const char* rwx = "rwxrwxrwx";
    out[0] = file_type_char(mode);
    for (int i = 0; i < 9; i++) {
        out[i + 1] = (mode & (1 << (8 - i))) ? rwx[i] : '-';
    }
    out[10] = '\0';
}

static inline const char* user_name(uid_t uid) {
    static char buf[32];
    struct passwd* pw = getpwuid(uid);
    if (pw) return pw->pw_name;
    snprintf(buf, sizeof(buf), "%u", (unsigned)uid);
    return buf;
}

static inline const char* group_name(gid_t gid) {
    static char buf[32];
    struct group* gr = getgrgid(gid);
    if (gr) return gr->gr_name;
    snprintf(buf, sizeof(buf), "%u", (unsigned)gid);
    return buf;
}

#endif
