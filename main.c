#include <stdint.h>

/* ---------------------------------------------------------------------
 * Minimal UEFI type / struct definitions (x86_64, MS ABI)
 * ------------------------------------------------------------------- */

typedef void*     EFI_HANDLE;
typedef uint64_t  EFI_STATUS;
typedef uint16_t  CHAR16;

typedef struct {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t  Data4[8];
} EFI_GUID;

typedef struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    void* Reset;
    EFI_STATUS (*OutputString)(struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This, CHAR16 *String);
    void* TestString;
    void* QueryMode;
    void* SetMode;
    void* SetAttribute;
    EFI_STATUS (*ClearScreen)(struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This);
} EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

/* We only need one function out of EFI_BOOT_SERVICES: LocateProtocol.
 * Per the UEFI spec it is the 38th function pointer in the table
 * (after Hdr). We type the first 37 as opaque placeholders purely to
 * keep LocateProtocol's byte offset correct - we never call them. */
typedef struct {
    char  Header[24];
    void* Reserved[37];
    EFI_STATUS (*LocateProtocol)(EFI_GUID *Protocol, void *Registration, void **Interface);
} EFI_BOOT_SERVICES;

typedef struct {
    char Header[24];
    CHAR16 *FirmwareVendor;
    uint32_t FirmwareRevision;      /* compiler inserts 4 bytes padding after this */
    EFI_HANDLE ConsoleInHandle;
    void *ConIn;
    EFI_HANDLE ConsoleOutHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;
    EFI_HANDLE StandardErrorHandle;
    void *StdErr;
    void *RuntimeServices;
    EFI_BOOT_SERVICES *BootServices;
} EFI_SYSTEM_TABLE;

/* ---------------------------------------------------------------------
 * Graphics Output Protocol (GOP)
 * ------------------------------------------------------------------- */

typedef struct {
    uint32_t Version;
    uint32_t HorizontalResolution;
    uint32_t VerticalResolution;
    uint32_t PixelFormat;
    uint32_t PixelInformation[4];   /* EFI_PIXEL_BITMASK */
    uint32_t PixelsPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;

typedef struct {
    uint32_t MaxMode;
    uint32_t Mode;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info;
    uint64_t SizeOfInfo;
    uint64_t FrameBufferBase;
    uint64_t FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

typedef struct {
    void* QueryMode;
    void* SetMode;
    void* Blt;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *Mode;
} EFI_GRAPHICS_OUTPUT_PROTOCOL;

static EFI_GUID gEfiGraphicsOutputProtocolGuid =
    { 0x9042a9de, 0x23dc, 0x4a38, { 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a } };

/* ---------------------------------------------------------------------
 * Framebuffer drawing helpers
 * ------------------------------------------------------------------- */

static uint32_t *gFB;
static uint32_t  gPPSL;   /* pixels per scan line (row stride) */
static uint32_t  gWidth, gHeight;

#define COLOR_WHITE 0x00FFFFFFu
#define COLOR_BLACK 0x00000000u

static inline void put_pixel(int x, int y, uint32_t color) {
    if (x < 0 || y < 0 || (uint32_t)x >= gWidth || (uint32_t)y >= gHeight) return;
    gFB[(uint32_t)y * gPPSL + (uint32_t)x] = color;
}

static void fill_rect(int x0, int y0, int x1, int y1, uint32_t color) {
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
            put_pixel(x, y, color);
}

static void fill_circle(int cx, int cy, int r, uint32_t color) {
    int r2 = r * r;
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++)
            if (x * x + y * y <= r2)
                put_pixel(cx + x, cy + y, color);
}

static void fill_ellipse(int cx, int cy, int rx, int ry, uint32_t color) {
    if (rx <= 0 || ry <= 0) return;
    for (int y = -ry; y <= ry; y++)
        for (int x = -rx; x <= rx; x++)
            if ((long)x * x * ry * ry + (long)y * y * rx * rx <= (long)rx * rx * ry * ry)
                put_pixel(cx + x, cy + y, color);
}

/* downward-pointing filled triangle, used for the nasal cavity */
static void fill_triangle_down(int cx, int topY, int halfW, int h, uint32_t color) {
    for (int y = 0; y < h; y++) {
        int w = halfW - (halfW * y / (h ? h : 1));
        fill_rect(cx - w, topY + y, cx + w, topY + y + 1, color);
    }
}

/* ---------------------------------------------------------------------
 * Skull composition
 * ------------------------------------------------------------------- */

static void draw_skull(void) {
    fill_rect(0, 0, (int)gWidth, (int)gHeight, COLOR_BLACK);

    int cx = (int)gWidth / 2;
    int cy = (int)gHeight / 2;

    int craniumRX = (int)gWidth  / 6;
    int craniumRY = (int)gHeight / 5;
    int craniumCY = cy - craniumRY / 2;

    /* cranium dome */
    fill_ellipse(cx, craniumCY, craniumRX, craniumRY, COLOR_WHITE);
    /* widen the lower half so it reads as cheekbones, not just a circle */
    fill_rect(cx - craniumRX, craniumCY, cx + craniumRX, craniumCY + craniumRY, COLOR_WHITE);

    /* jaw */
    int jawRX = craniumRX * 3 / 4;
    int jawTop = craniumCY + craniumRY;
    int jawH  = craniumRY * 2 / 3;
    fill_rect(cx - jawRX, jawTop, cx + jawRX, jawTop + jawH, COLOR_WHITE);
    fill_ellipse(cx, jawTop + jawH, jawRX, jawH / 2, COLOR_WHITE); /* rounded chin */

    /* eye sockets */
    int eyeR = craniumRX / 3;
    int eyeOffsetX = craniumRX / 2;
    int eyeY = craniumCY - eyeR / 4;
    fill_circle(cx - eyeOffsetX, eyeY, eyeR, COLOR_BLACK);
    fill_circle(cx + eyeOffsetX, eyeY, eyeR, COLOR_BLACK);

    /* nasal cavity */
    fill_triangle_down(cx, eyeY + eyeR / 2, eyeR / 2, eyeR, COLOR_BLACK);

    /* teeth: mouth crease + vertical gaps */
    int mouthY = jawTop + 4;
    fill_rect(cx - jawRX, mouthY, cx + jawRX, mouthY + 3, COLOR_BLACK);

    int toothW = 4;
    for (int x = cx - jawRX + toothW; x < cx + jawRX; x += toothW * 2) {
        fill_rect(x, mouthY, x + toothW / 2, jawTop + jawH - 6, COLOR_BLACK);
    }
}

/* ---------------------------------------------------------------------
 * Entry point
 * ------------------------------------------------------------------- */

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
    (void)ImageHandle;

    SystemTable->ConOut->ClearScreen(SystemTable->ConOut);
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Locating Graphics Output Protocol...\r\n");

    EFI_GRAPHICS_OUTPUT_PROTOCOL *gop = 0;
    EFI_STATUS status = SystemTable->BootServices->LocateProtocol(
        &gEfiGraphicsOutputProtocolGuid, 0, (void**)&gop);

    if (status != 0 || gop == 0) {
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"GOP not found. Halting.\r\n");
        while (1) { __asm__ __volatile__("hlt"); }
    }

    gFB     = (uint32_t*)gop->Mode->FrameBufferBase;
    gPPSL   = gop->Mode->Info->PixelsPerScanLine;
    gWidth  = gop->Mode->Info->HorizontalResolution;
    gHeight = gop->Mode->Info->VerticalResolution;

    draw_skull();

    while (1) {
        __asm__ __volatile__("hlt");
    }
    return 0;
}
