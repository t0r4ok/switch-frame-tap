/* Exercise the actual OpenGL path on a hidden window, no USB device or preferences. */
#define main viewer_main
#include "raw-view.c"
#undef main
#define CHECK(expr) do { if (!(expr)) { fprintf(stderr,"failure line %d: %s (%s)\n",__LINE__,#expr,SDL_GetError()); exit(1); } } while (0)

enum { W = 1280, H = 720 };
static uint8_t y[W * H], u[W * H / 4], v[W * H / 4], uv[W * H / 2];
static uint8_t row[4 * W];

static int draw_test(SDL_Renderer *r, int packed, int level, int mode)
{
    uint8_t *pd[] = { y, packed ? uv : u, packed ? NULL : v };
    int pitch[] = { W, packed ? W : W / 2, W / 2 };
    g_upscaler = mode;
    g_cleanup = level;
    SDL_RenderClear(r);
    CHECK(up_draw(r, pd, pitch, W, H, mode, packed));
    CHECK(g_cleanup_active == level);
    SDL_Rect rect = {0, H / 2, W, 1};
    CHECK(SDL_RenderReadPixels(r, &rect, SDL_PIXELFORMAT_RGBA32, row, W * 4) == 0);
    SDL_RenderPresent(r);
    return row[320 * 4] - row[319 * 4];
}

int main(void)
{
    SDL_SetMainReady();
    CHECK(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl");
    SDL_Window *w = SDL_CreateWindow("Cleanup test",0,0,W,H,SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL);
    CHECK(w);
    SDL_Renderer *r = SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED);
    CHECK(r && up_init(r));
    memset(u,128,sizeof(u)); memset(v,128,sizeof(v)); memset(uv,128,sizeof(uv));
    for (int i = 0; i < W * H; ++i) {
        int x = i % W;
        y[i] = x < 320 ? 80 : x < 640 ? 88 : x < 960 ? 210 : 32 + (x-960)/2;
        if (x == 900) y[i] = 16;
        if (x == 894) y[i] += 5;
    }
    for (int p = 0; p < 2; ++p) {
        int gaps[4] = {0};
        for (int k = 1; k <= 3; ++k) {
            gaps[k] = draw_test(r,p,k,UP_OFF);
            CHECK(abs(row[639*4]-84)<=1 && abs(row[640*4]-226)<=1);
            CHECK(row[900*4] <= 1 && row[899*4] >= 225);
            CHECK(abs(row[1120*4]-112)<=1);
            CHECK(row[894*4] < 232);
        }
        printf("%s block step (8 input levels): %d %d %d\n",p?"NV12":"I420",gaps[1],gaps[2],gaps[3]);
        CHECK(gaps[1] < 10 && gaps[1] >= gaps[2] && gaps[2] >= gaps[3] && gaps[3] >= 0);
    }
    g_up_scale = 150;
    for (int mode = UP_FSR; mode <= UP_NIS; ++mode) {
        draw_test(r,1,0,mode);
        uint8_t original[sizeof(row)];
        memcpy(original,row,sizeof(row));
        draw_test(r,1,2,mode);
        draw_test(r,1,0,mode);
        CHECK(!memcmp(original,row,sizeof(row)));
    }
    // Same 720p source and 1.5x output in every case. The query ends
    // before EASU, so the control is just the original colour conversion.
    for (int k = 0; k <= 3; ++k) {
        double ms = 0;
        for (int i = 0; i < 36; ++i) {
            draw_test(r,1,k,UP_FSR);
            if (i >= 6) ms += g_colour_ms;
        }
        printf("%s 720p colour + cleanup %.3f ms\n", cleanup_names[k], ms/30);
        CHECK(ms > 0);
    }
    g_up_scale = 100;
    // Identical non-neutral planes must give identical pixels in both formats.
    for (int i = 0; i < W * H / 4; ++i) {
        u[i] = uv[2*i] = 110 + (i % 3);
        v[i] = uv[2*i+1] = 155 - (i % 5);
    }
    draw_test(r,1,2,UP_OFF);
    uint8_t packed[sizeof(row)];
    memcpy(packed,row,sizeof(row));
    draw_test(r,0,2,UP_OFF);
    CHECK(!memcmp(packed,row,sizeof(row)));
    memset(uv,128,sizeof(uv));
    g_up_crop_x = 320; g_up_crop_w = 640;
    draw_test(r,1,2,UP_OFF);
    CHECK(abs(row[4*10]-84)<=1);
    SDL_DestroyRenderer(r); SDL_DestroyWindow(w); SDL_Quit();
    return 0;
}
