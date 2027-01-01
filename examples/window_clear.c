#include "isabell_window.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv) {
    IsabellWindow* window = NULL;
    IsabellResult r = isabellCreateWindow("Isabell 1.x", 800, 600, &window);
    if (r != ISABELL_SUCCESS) {
        fprintf(stderr, "Window creation failed: %d (%s)\n", (int)r, SDL_GetError());
        return 1;
    }
    const float color[4] = {0.12f, 0.36f, 0.85f, 1.0f};
    int status = 0;
    unsigned limit = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) : 0;
    unsigned frames = 0;
    while (isabellPollWindow(window)) {
        r = isabellPresentClear(window, color);
        if (r == ISABELL_ERROR_OUT_OF_DATE_KHR || r == ISABELL_SUBOPTIMAL_KHR) { SDL_Delay(16); continue; }
        if (r != ISABELL_SUCCESS) { fprintf(stderr, "Present failed: %d\n", (int)r); status = 1; break; }
        if (limit && ++frames >= limit) break;
    }
    isabellDestroyWindow(window);
    return status;
}
