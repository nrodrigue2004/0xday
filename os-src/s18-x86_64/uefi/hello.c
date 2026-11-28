#include "uefi.h"

/* A UEFI application: the firmware loads this PE file from the EFI System Partition, already in
 * 64-bit long mode with paging on, and calls efi_main. No real mode, no BIOS, no boot sector. */
static const EFI_GUID gop_guid = { 0x9042a9de, 0x23dc, 0x4a38, { 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a } };
static EFI_SIMPLE_TEXT_OUTPUT *out;

static void puts16(const CHAR16 *s) { out->OutputString(out, s); }

static void put_hex(u64 v)
{
    CHAR16 b[19]; b[0] = '0'; b[1] = 'x';
    for (int i = 0; i < 16; i++) b[2 + i] = L"0123456789abcdef"[(v >> (60 - 4 * i)) & 15];
    b[18] = 0;
    puts16(b);
}
static void put_dec(u64 v)
{
    CHAR16 b[24]; int n = 23; b[n] = 0;
    do { b[--n] = (CHAR16)('0' + v % 10); v /= 10; } while (v);
    puts16(&b[n]);
}

/* After ExitBootServices the console is gone. Talk to the serial port directly. */
static inline void outb(u16 port, u8 v) { __asm__ volatile ("outb %0, %1" : : "a"(v), "Nd"(port)); }
static void ser(const char *s) { for (; *s; s++) outb(0x3F8, (u8)*s); }

static u8 mapbuf[32768];

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *st)
{
    out = st->ConOut;
    puts16(L"0xday UEFI application\r\n");
    puts16(L"firmware: "); puts16(st->FirmwareVendor);
    puts16(L"  revision "); put_dec(st->FirmwareRevision >> 16); puts16(L"\r\n");

    /* the memory map: the UEFI equivalent of BIOS INT 15h E820 */
    UINTN size = sizeof mapbuf, key, dsize; u32 dver;
    EFI_BOOT_SERVICES *bs = st->BootServices;
    if (bs->GetMemoryMap(&size, (EFI_MEMORY_DESCRIPTOR *)mapbuf, &key, &dsize, &dver)) { puts16(L"GetMemoryMap failed\r\n"); return 1; }
    u64 free_pages = 0;
    for (UINTN off = 0; off < size; off += dsize) {
        EFI_MEMORY_DESCRIPTOR *d = (EFI_MEMORY_DESCRIPTOR *)(mapbuf + off);
        if (d->Type == EfiConventionalMemory) free_pages += d->NumberOfPages;
    }
    puts16(L"memory map: "); put_dec(size / dsize); puts16(L" descriptors, ");
    put_dec(free_pages * 4 / 1024); puts16(L" MiB conventional\r\n");

    /* the framebuffer */
    EFI_GOP *gop = 0;
    u32 *fb = 0; u32 w = 0, h = 0, stride = 0;
    if (!bs->LocateProtocol(&gop_guid, 0, (void **)&gop) && gop) {
        fb = (u32 *)gop->Mode->FrameBufferBase;
        w = gop->Mode->Info->HorizontalResolution; h = gop->Mode->Info->VerticalResolution;
        stride = gop->Mode->Info->PixelsPerScanLine;
        puts16(L"framebuffer: "); put_dec(w); puts16(L"x"); put_dec(h);
        puts16(L" at "); put_hex((u64)fb); puts16(L"\r\n");
    }

    puts16(L"leaving boot services: the firmware's console and allocator go away now.\r\n");
    bs->Stall(500000);
    /* ExitBootServices needs the CURRENT map key: any allocation since GetMemoryMap invalidates it. */
    size = sizeof mapbuf;
    bs->GetMemoryMap(&size, (EFI_MEMORY_DESCRIPTOR *)mapbuf, &key, &dsize, &dver);
    if (bs->ExitBootServices(image, key)) return 1;

    /* From here we own the machine. */
    ser("\r\nUEFI: ExitBootServices succeeded, kernel is in control\r\n");
    for (u32 y = 0; fb && y < h; y++)
        for (u32 x = 0; x < w; x++)
            fb[y * stride + x] = (x * 255 / w) << 8 | (y * 255 / h);       /* a green/blue gradient */
    ser("UEFI: drew a gradient on the framebuffer. halting.\r\n");
    for (;;) __asm__ volatile ("hlt");
}
