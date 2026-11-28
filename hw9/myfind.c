#include <dirent.h>
#include <fnmatch.h>
#include <limits.h>
#include <string.h>
#include "common.h"

typedef struct {
    const char* m_namePattern;
    char m_type;
    int m_minDepth;
    int m_maxDepth;
} FindOptions;

static void usage(const char* prog) {
    fprintf(stderr,
            "usage: %s [directory] [-name <pattern>] [-type f|d|l] "
            "[-mindepth <n>] [-maxdepth <n>]\n", prog);
    exit(1);
}

static int matches(const char* name, const struct stat* st, int depth,
                   const FindOptions* opts) {
    if (depth < opts->m_minDepth) return 0;
    if (opts->m_namePattern && fnmatch(opts->m_namePattern, name, 0) != 0) return 0;
    if (opts->m_type == 'f' && !S_ISREG(st->st_mode)) return 0;
    if (opts->m_type == 'd' && !S_ISDIR(st->st_mode)) return 0;
    if (opts->m_type == 'l' && !S_ISLNK(st->st_mode)) return 0;
    return 1;
}

static void walk(const char* path, const char* name, int depth,
                 const FindOptions* opts) {
    struct stat st;
    if (lstat(path, &st) != 0) {
        perror(path);
        return;
    }

    if (matches(name, &st, depth, opts)) printf("%s\n", path);

    if (!S_ISDIR(st.st_mode)) return;
    if (opts->m_maxDepth >= 0 && depth >= opts->m_maxDepth) return;

    DIR* d = opendir(path);
    if (d == NULL) {
        perror(path);
        return;
    }

    size_t len = strlen(path);
    const char* sep = (len > 0 && path[len - 1] == '/') ? "" : "/";

    struct dirent* entry;
    while ((entry = readdir(d)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;

        char child[PATH_MAX];
        int n = snprintf(child, sizeof(child), "%s%s%s", path, sep, entry->d_name);
        if (n < 0 || (size_t)n >= sizeof(child)) {
            fprintf(stderr, "%s%s%s: path too long\n", path, sep, entry->d_name);
            continue;
        }
        walk(child, entry->d_name, depth + 1, opts);
    }
    closedir(d);
}

static int parse_depth(const char* prog, const char* arg) {
    char* end = NULL;
    long value = strtol(arg, &end, 10);
    if (end == arg || *end != '\0' || value < 0 || value > INT_MAX) usage(prog);
    return (int)value;
}

int main(int argc, char** argv) {
    FindOptions opts = { NULL, 0, 0, -1 };
    const char* root = ".";

    int i = 1;
    if (i < argc && argv[i][0] != '-') root = argv[i++];

    for (; i < argc; i++) {
        if (i + 1 >= argc) usage(argv[0]);
        if (strcmp(argv[i], "-name") == 0) {
            opts.m_namePattern = argv[++i];
        } else if (strcmp(argv[i], "-type") == 0) {
            const char* t = argv[++i];
            if (strlen(t) != 1 || strchr("fdl", t[0]) == NULL) usage(argv[0]);
            opts.m_type = t[0];
        } else if (strcmp(argv[i], "-mindepth") == 0) {
            opts.m_minDepth = parse_depth(argv[0], argv[++i]);
        } else if (strcmp(argv[i], "-maxdepth") == 0) {
            opts.m_maxDepth = parse_depth(argv[0], argv[++i]);
        } else {
            usage(argv[0]);
        }
    }

    const char* base = strrchr(root, '/');
    const char* root_name = (base && base[1] != '\0') ? base + 1 : root;
    walk(root, root_name, 0, &opts);
    return 0;
}
