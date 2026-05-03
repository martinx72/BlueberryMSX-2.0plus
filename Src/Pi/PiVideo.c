/*****************************************************************************
**
** blueberryMSX
** https://github.com/pokebyte/blueberryMSX
**
** SDL2 video backend for Raspberry Pi.
**
******************************************************************************
*/

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL2/SDL.h>

#include "FrameBuffer.h"
#include "Properties.h"
#include "VideoRender.h"

#define TEX_WIDTH        600
#define TEX_HEIGHT       480
#define WIDTH            544
#define HEIGHT           480
#define BIT_DEPTH        16
#define BYTES_PER_PIXEL  (BIT_DEPTH >> 3)

extern Video* video;
extern Properties* properties;

uint32_t screenWidth;
uint32_t screenHeight;

char* msxScreen = NULL;
int msxScreenPitch;
int height = HEIGHT;

static SDL_Window* window = NULL;
static SDL_Renderer* renderer = NULL;
static SDL_Texture* texture = NULL;

static int width = WIDTH;
static int interlace = -1;

static void drawScanlines(const SDL_Rect* dst, int sourceHeight)
{
    int y;
    int alpha;
    double scaleY;

    if (!video || !video->scanLinesEnable || dst == NULL || sourceHeight <= 0 || dst->h <= sourceHeight) {
        return;
    }

    alpha = video->scanLinesPct * 255 / 100;
    if (alpha < 24) {
        alpha = 24;
    }
    if (alpha > 180) {
        alpha = 180;
    }

    scaleY = (double)dst->h / sourceHeight;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, (Uint8)alpha);

    for (y = 0; y < sourceHeight; y++) {
        int lineY = dst->y + (int)((y + 1) * scaleY) - 1;
        int nextY = dst->y + (int)((y + 2) * scaleY) - 1;
        if (lineY < dst->y || lineY >= dst->y + dst->h) {
            continue;
        }
        if (nextY == lineY) {
            continue;
        }
        SDL_RenderDrawLine(renderer, dst->x, lineY, dst->x + dst->w - 1, lineY);
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

static void updateRenderSize(FrameBuffer* frameBuffer)
{
    int doubleWidth;

    if (frameBuffer == NULL) {
        width = WIDTH;
        height = HEIGHT;
        msxScreenPitch = WIDTH;
        return;
    }

    doubleWidth = frameBufferGetDoubleWidth(frameBuffer, 0);
    width = frameBuffer->maxWidth * (doubleWidth + 1);
    if (width <= 0 || width > TEX_WIDTH) {
        width = WIDTH;
    }

    height = frameBuffer->lines > 0 ? frameBuffer->lines : HEIGHT;
    if (height > TEX_HEIGHT) {
        height = TEX_HEIGHT;
    }

    msxScreenPitch = width;
    interlace = frameBuffer->interlace;
}

int piInitVideo()
{
    const char* driver = SDL_GetCurrentVideoDriver();
    int displayIndex = 0;
    SDL_DisplayMode mode;

    if (driver == NULL) {
        driver = "unknown";
    }

    if (SDL_GetCurrentDisplayMode(displayIndex, &mode) == 0) {
        screenWidth = (uint32_t)mode.w;
        screenHeight = (uint32_t)mode.h;
    } else {
        screenWidth = 640;
        screenHeight = 480;
        fprintf(stderr, "SDL_GetCurrentDisplayMode failed: %s\n", SDL_GetError());
    }

    window = SDL_CreateWindow("BlueberryMSX",
                              SDL_WINDOWPOS_UNDEFINED,
                              SDL_WINDOWPOS_UNDEFINED,
                              (int)screenWidth,
                              (int)screenHeight,
                              SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_SHOWN);
    if (window == NULL) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return 0;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer accelerated failed: %s\n", SDL_GetError());
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        window = NULL;
        return 0;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
    SDL_RenderSetIntegerScale(renderer, SDL_FALSE);
    SDL_ShowCursor(SDL_DISABLE);

    texture = SDL_CreateTexture(renderer,
                                SDL_PIXELFORMAT_RGB565,
                                SDL_TEXTUREACCESS_STREAMING,
                                TEX_WIDTH,
                                TEX_HEIGHT);
    if (texture == NULL) {
        fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        piDestroyVideo();
        return 0;
    }

    msxScreenPitch = WIDTH;
    height = HEIGHT;
    width = WIDTH;
    msxScreen = (char*)calloc(TEX_WIDTH * TEX_HEIGHT, BYTES_PER_PIXEL);
    if (msxScreen == NULL) {
        fprintf(stderr, "Error allocating screen texture\n");
        piDestroyVideo();
        return 0;
    }

    fprintf(stderr, "SDL2 video initialized using driver '%s', display %ux%u\n",
            driver, screenWidth, screenHeight);
    return 1;
}

void piDestroyVideo()
{
    if (texture) {
        SDL_DestroyTexture(texture);
        texture = NULL;
    }
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = NULL;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = NULL;
    }
    if (msxScreen) {
        free(msxScreen);
        msxScreen = NULL;
    }
}

void piUpdateEmuDisplay()
{
    SDL_Rect src;
    SDL_Rect dst;
    FrameBuffer* frameBuffer;
    int viewportWidth;
    int viewportHeight;

    if (renderer == NULL || texture == NULL || msxScreen == NULL) {
        return;
    }

    frameBuffer = frameBufferFlipViewFrame(properties->emulation.syncMethod == P_EMU_SYNCTOVBLANKASYNC);
    if (frameBuffer == NULL) {
        frameBuffer = frameBufferGetWhiteNoiseFrame();
    }

    updateRenderSize(frameBuffer);
    memset(msxScreen, 0, TEX_WIDTH * TEX_HEIGHT * BYTES_PER_PIXEL);
    videoRender(video, frameBuffer, BIT_DEPTH, 1, msxScreen, 0, msxScreenPitch * BYTES_PER_PIXEL, -1);

    src.x = 0;
    src.y = 0;
    src.w = msxScreenPitch;
    src.h = height;

    if (SDL_UpdateTexture(texture, &src, msxScreen, msxScreenPitch * BYTES_PER_PIXEL) != 0) {
        fprintf(stderr, "SDL_UpdateTexture failed: %s\n", SDL_GetError());
        return;
    }

    viewportWidth = (int)screenWidth;
    viewportHeight = (int)screenHeight;
    if (properties->video.force4x3ratio) {
        int forcedWidth = viewportHeight * 4 / 3;
        if (forcedWidth < viewportWidth) {
            dst.x = (viewportWidth - forcedWidth) / 2;
            dst.y = 0;
            dst.w = forcedWidth;
            dst.h = viewportHeight;
        } else {
            int forcedHeight = viewportWidth * 3 / 4;
            dst.x = 0;
            dst.y = (viewportHeight - forcedHeight) / 2;
            dst.w = viewportWidth;
            dst.h = forcedHeight;
        }
    } else {
        dst.x = 0;
        dst.y = 0;
        dst.w = viewportWidth;
        dst.h = viewportHeight;
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, &src, &dst);
    drawScanlines(&dst, src.h);
    SDL_RenderPresent(renderer);
}
