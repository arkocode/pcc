#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
/* pcc: philosophical C compiler. SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include "runtime_image.h"
#ifdef _WIN32
#include <process.h>
#include <windows.h>
#define get_process_id _getpid
#else
#include <unistd.h>
#include <fcntl.h>
#ifdef __APPLE__
#include <sys/wait.h>
#endif
#define get_process_id getpid
#endif

static const char *questions[] = {
    "Why?", "What for?", "To what end?", "But why?",
    "Does it matter?", "What is the point?", "And then what?",
    "Must we?", "What does it mean?", "Is this necessary?",
    "Who is asking?", "Could it be otherwise?"
};

static void usage(void) {
    puts("Usage: pcc [OPTIONS] FILE\n"
         "Turn a source file into an executable that asks a question.\n\n"
         "  -o FILE     Write executable to FILE (default: a.exe / a.out)\n"
         "  --why       Always answer: Why?\n"
         "  --list      List all possible questions\n"
         "  -h, --help  Show this help\n"
         "  --version   Show version\n"
         "  --          End options; FILE may start with a dash\n\n"
         "Use - as FILE to read standard input. No C validation is performed.");
}

/* Reject aliases of the input, including hard links and symlinks. */
static int same_file(const char *a, const char *b) {
#ifdef _WIN32
    HANDLE x = CreateFileA(a, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                          NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    HANDLE y = CreateFileA(b, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                          NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    BY_HANDLE_FILE_INFORMATION xi, yi;
    int same = 0;
    if (x != INVALID_HANDLE_VALUE && y != INVALID_HANDLE_VALUE &&
        GetFileInformationByHandle(x, &xi) && GetFileInformationByHandle(y, &yi))
        same = xi.dwVolumeSerialNumber == yi.dwVolumeSerialNumber &&
               xi.nFileIndexHigh == yi.nFileIndexHigh && xi.nFileIndexLow == yi.nFileIndexLow;
    if (x != INVALID_HANDLE_VALUE) CloseHandle(x);
    if (y != INVALID_HANDLE_VALUE) CloseHandle(y);
    return same;
#else
    struct stat x, y;
    return stat(a, &x) == 0 && stat(b, &y) == 0 &&
           x.st_dev == y.st_dev && x.st_ino == y.st_ino;
#endif
}

static int emit(const char *path, const char *answer) {
    FILE *dest;
    unsigned char slot[128] = {0};
    size_t tail = runtime_question_offset + sizeof slot;
    /* Do not overwrite any existing file: preserve sources, tools, and aliases. */
    dest = fopen(path, "rb");
    if (dest != NULL) {
        fclose(dest);
        fprintf(stderr, "pcc: output already exists: %s (remove it first)\n", path);
        return 1;
    }
#ifdef _WIN32
    {
        HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                                  FILE_ATTRIBUTE_NORMAL, NULL);
        DWORD written;
        int ok;
        if (file == INVALID_HANDLE_VALUE) {
            fprintf(stderr, "pcc: cannot create output: %s\n", path); return 1;
        }
        memcpy(slot, answer, strlen(answer));
        ok = WriteFile(file, runtime_image, (DWORD)runtime_question_offset, &written, NULL) &&
             written == runtime_question_offset &&
             WriteFile(file, slot, sizeof slot, &written, NULL) && written == sizeof slot &&
             WriteFile(file, runtime_image + tail, (DWORD)(sizeof runtime_image - tail), &written, NULL) &&
             written == sizeof runtime_image - tail;
        if (!CloseHandle(file)) ok = 0;
        if (!ok) { DeleteFileA(path); fputs("pcc: cannot write executable\n", stderr); return 1; }
    }
#else
    {
        int fd;
        /* Exclusive creation avoids following output symlinks or racing files. */
        fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0777);
        if (fd < 0) { perror(path); return 1; }
        dest = fdopen(fd, "wb");
        if (!dest) { close(fd); unlink(path); perror(path); return 1; }
        memcpy(slot, answer, strlen(answer));
        if (fwrite(runtime_image, 1, runtime_question_offset, dest) != runtime_question_offset ||
            fwrite(slot, 1, sizeof slot, dest) != sizeof slot ||
            fwrite(runtime_image + tail, 1, sizeof runtime_image - tail, dest) != sizeof runtime_image - tail) {
            fclose(dest); unlink(path); fputs("pcc: cannot write executable\n", stderr); return 1;
        }
        if (fclose(dest)) { unlink(path); perror(path); return 1; }
#ifdef __APPLE__
        /* Apple Silicon requires ad-hoc signing after modifying the image. */
        {
            pid_t pid = fork();
            int status;
            if (pid == 0) { execl("/usr/bin/codesign", "codesign", "--force", "--sign", "-", "--", path, (char *)NULL); _exit(127); }
            if (pid < 0 || waitpid(pid, &status, 0) < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) {
                unlink(path); fputs("pcc: could not sign executable\n", stderr); return 1;
            }
        }
#endif
    }
#endif
    return 0;
}

int main(int argc, char **argv) {
    const char *input = NULL, *output = NULL, *answer;
    int why = 0, options = 1, i;
    FILE *source;
    unsigned char buffer[8192];
    size_t count;
    for (i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (options && strcmp(arg, "--") == 0) { options = 0; continue; }
        if (options && (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0)) {
            usage(); return 0;
        }
        if (options && strcmp(arg, "--version") == 0) {
            puts("pcc 1.1.0 (philosophical C compiler)"); return 0;
        }
        if (options && strcmp(arg, "--list") == 0) {
            size_t j;
            for (j = 0; j < sizeof questions / sizeof questions[0]; ++j)
                puts(questions[j]);
            return 0;
        }
        if (options && strcmp(arg, "--why") == 0) { why = 1; continue; }
        if (options && strcmp(arg, "-o") == 0) {
            if (++i == argc || output != NULL) {
                fputs("pcc: -o requires one output path and may appear once\n", stderr);
                return 2;
            }
            output = argv[i]; continue;
        }
        if (options && arg[0] == '-' && arg[1] != '\0') {
            fprintf(stderr, "pcc: unknown option: %s\n", arg); return 2;
        }
        if (input != NULL) {
            fputs("pcc: expected exactly one input file\n", stderr); return 2;
        }
        input = arg;
    }
    if (input == NULL) {
        fputs("pcc: no input file; try pcc --help\n", stderr); return 2;
    }
    if (output == NULL) {
#ifdef _WIN32
        output = "a.exe";
#else
        output = "a.out";
#endif
    }
    if (strcmp(output, "-") == 0) {
        fputs("pcc: executable output requires a file path\n", stderr); return 2;
    }
    if (strcmp(input, "-") != 0 && same_file(input, output)) {
        fputs("pcc: output would overwrite the input\n", stderr); return 1;
    }
    source = strcmp(input, "-") == 0 ? stdin : fopen(input, "rb");
    if (source == NULL) { perror(input); return 1; }
    /* Read everything, without storing the source or executing any of it. */
    do { count = fread(buffer, 1, sizeof buffer, source); } while (count != 0);
    if (ferror(source)) {
        fprintf(stderr, "pcc: cannot read %s\n", input);
        if (source != stdin) fclose(source);
        return 1;
    }
    if (source != stdin && fclose(source) != 0) { perror(input); return 1; }
    srand((unsigned int)time(NULL) ^ ((unsigned int)get_process_id() * 2654435761u)
          ^ (unsigned int)clock());
    answer = why ? questions[0] : questions[(unsigned int)rand() %
              (sizeof questions / sizeof questions[0])];
    return emit(output, answer);
}
