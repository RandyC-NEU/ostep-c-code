#include <dirent.h>
#include <limits.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "common.h"

typedef struct {
    char** m_names;
    size_t m_count;
    size_t m_capacity;
} NameList;

static void name_list_add(NameList* list, const char* name) {
    if (list->m_count == list->m_capacity) {
        list->m_capacity = list->m_capacity ? list->m_capacity * 2 : 16;
        list->m_names = realloc(list->m_names, list->m_capacity * sizeof(char*));
        CHECK(list->m_names != NULL);
    }
    list->m_names[list->m_count] = strdup(name);
    CHECK(list->m_names[list->m_count] != NULL);
    list->m_count++;
}

static void name_list_free(NameList* list) {
    for (size_t i = 0; i < list->m_count; i++) free(list->m_names[i]);
    free(list->m_names);
}

static int compare_names(const void* a, const void* b) {
    return strcmp(*(char* const*)a, *(char* const*)b);
}

static void print_long(const char* dir, const char* name) {
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/%s", dir, name);

    struct stat st;
    if (lstat(path, &st) != 0) {
        perror(path);
        return;
    }

    char perms[11];
    mode_to_string(st.st_mode, perms);

    char when[32];
    strftime(when, sizeof(when), "%b %e %H:%M", localtime(&st.st_mtime));

    printf("%s %3lu %-8s %-8s %8lld %s %s", perms, (unsigned long)st.st_nlink,
           user_name(st.st_uid), group_name(st.st_gid),
           (long long)st.st_size, when, name);

    if (S_ISLNK(st.st_mode)) {
        char target[PATH_MAX];
        ssize_t len = readlink(path, target, sizeof(target) - 1);
        if (len >= 0) {
            target[len] = '\0';
            printf(" -> %s", target);
        }
    }
    printf("\n");
}

int main(int argc, char** argv) {
    int long_format = 0;
    int opt;
    while ((opt = getopt(argc, argv, "l")) != -1) {
        if (opt == 'l') {
            long_format = 1;
        } else {
            fprintf(stderr, "usage: %s [-l] [directory]\n", argv[0]);
            exit(1);
        }
    }
    if (argc - optind > 1) {
        fprintf(stderr, "usage: %s [-l] [directory]\n", argv[0]);
        exit(1);
    }

    char cwd[PATH_MAX];
    const char* dir = NULL;
    if (optind < argc) {
        dir = argv[optind];
    } else {
        CHECK(getcwd(cwd, sizeof(cwd)) != NULL);
        dir = cwd;
    }

    DIR* d = opendir(dir);
    if (d == NULL) {
        perror(dir);
        return 1;
    }

    NameList list = { NULL, 0, 0 };
    struct dirent* entry;
    while ((entry = readdir(d)) != NULL) {
        if (entry->d_name[0] == '.') continue;
        name_list_add(&list, entry->d_name);
    }
    closedir(d);

    qsort(list.m_names, list.m_count, sizeof(char*), compare_names);

    for (size_t i = 0; i < list.m_count; i++) {
        if (long_format) {
            print_long(dir, list.m_names[i]);
        } else {
            printf("%s\n", list.m_names[i]);
        }
    }

    name_list_free(&list);
    return 0;
}
