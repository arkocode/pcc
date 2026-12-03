/* Native program emitted by pcc. SPDX-License-Identifier: MIT */
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <conio.h>
#endif
/* Volatile prevents the compiler from substituting the original placeholder. */
static const volatile unsigned char question[128] = "PCC_QUESTION_PLACEHOLDER_v1";
int main(void) {
    char text[128];
    unsigned int i;
    int failed;
    for (i = 0; i < sizeof text; ++i) text[i] = (char)question[i];
    text[sizeof text - 1] = '\0';
    failed = puts(text) == EOF || fflush(stdout) == EOF;
#ifdef _WIN32
    /* A console opened by Explorer should stay visible; terminal use exits. */
    {
        DWORD processes[2];
        if (_isatty(_fileno(stdin)) && _isatty(_fileno(stdout)) &&
            GetConsoleProcessList(processes, 2) == 1) {
            fputs("\nPress any key to close...", stdout);
            fflush(stdout);
            (void)_getch();
        }
    }
#endif
    return failed ? 1 : 0;
}
