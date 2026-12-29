// Exercise the actual RGB/gray renderer with the G1010 plain-paper profile.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bjl_render.h"

#ifndef G1010_COLOR_PROFILE
#define G1010_COLOR_PROFILE 1
#endif

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "color test failed: %s (line %d)\n", #expr, __LINE__); exit(1); \
} } while (0)

static int discard(void *ctx, const uint8_t *data, size_t len)
{
    (void)ctx; (void)data; (void)len;
    return 0;
}

static int original(int demand, int ch)
{
    float v = demand / 255.0f;
    float gain = ch == BJL_K ? 0.15f : 0.25f;
    return (int)(255.0f * v * (1.0f - gain * (1.0f - v)) + 0.5f);
}

static void check_model(bjl_model_id_t model, bjl_mode_id_t mode)
{
    bjl_job_t j;
    bjl_render_t r;
    CHECK(bjl_job_init(&j, model, mode, BJL_PAPER_A4, discard, NULL) == 0);
    CHECK(bjl_render_init(&r, &j) == 0);
    CHECK(bjl_page_begin(&j) == 0);
    // Four 256-step ramps in a single row, each generating only one ink.
    int width = j.left + 4 * 256;
    uint8_t *rgb = malloc((size_t)width * 3);
    uint8_t *gray = malloc((size_t)width);
    CHECK(rgb && gray && j.width >= 4 * 256);
    memset(rgb, 255, (size_t)width * 3);
    memset(gray, 255, (size_t)width);
    for (int ch = 0; ch < 4; ch++) {
        for (int d = 0; d < 256; d++) {
            int x = j.left + ch * 256 + d;
            if (ch == BJL_K) {
                memset(rgb + 3 * x, 255 - d, 3);
                gray[x] = 255 - d;
            } else {
                rgb[3 * x + ch] = (uint8_t)(255 - d);
            }
        }
    }
    int calibrated = G1010_COLOR_PROFILE && model == BJL_MODEL_G1000 && mode == BJL_MODE_600DPI;
    bjl_render_page(&r, width, j.top + 2, 3);
    CHECK(bjl_render_line(&r, j.top, rgb) == 0);
    uint8_t k[256];
    for (int ch = 0; ch < 4; ch++) {
        for (int d = 0; d < 256; d++) {
            int x = ch * 256 + d;
            int expected = original(d, ch);
            int actual = r.density[ch][x];
            // At 100% of a single CMY primary the RGB input has no K.
            if (calibrated) {
                CHECK(actual <= expected);
                if (d == 128) {
                    static const int low[] = {35, 50, 45, 42};
                    static const int high[] = {50, 70, 62, 55};
                    CHECK(actual >= low[ch] && actual <= high[ch]);
                }
            } else {
                CHECK(actual == expected);
            }
            if (d) CHECK(actual >= r.density[ch][x - 1]);
            for (int other = 0; other < 4; other++)
                if (other != ch) CHECK(r.density[other][x] == 0);
        }
        CHECK(r.density[ch][ch * 256] == 0);
    }
    if (calibrated) {
        // Full primary coverage must also be limited, not only midtones.
        CHECK(r.density[BJL_C][255] == original(120, BJL_C));
        CHECK(r.density[BJL_M][511] == original(159, BJL_M));
        CHECK(r.density[BJL_Y][767] == original(125, BJL_Y));
    }
    CHECK(r.density[BJL_K][1023] == 255); // solid black text
    memcpy(k, r.density[BJL_K] + 768, sizeof(k));
    bjl_render_page(&r, width, j.top + 2, 1);
    CHECK(bjl_render_line(&r, j.top + 1, gray) == 0);
    CHECK(memcmp(k, r.density[BJL_K] + 768, sizeof(k)) == 0);
    CHECK(bjl_page_end(&j) == 0);
    bjl_render_free(&r);
    bjl_job_free(&j);
    free(rgb);
    free(gray);
}

int main(void)
{
    for (int model = 0; model < BJL_MODEL_COUNT; model++)
        for (int mode = 0; mode < BJL_MODE_COUNT; mode++)
            check_model((bjl_model_id_t)model, (bjl_mode_id_t)mode);
    printf("Color profile %d: %d model/mode combinations passed\n",
           G1010_COLOR_PROFILE, BJL_MODEL_COUNT * BJL_MODE_COUNT);
    return 0;
}
