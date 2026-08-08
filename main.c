#include <stdint.h>

// Define bare-minimum types required by UEFI
typedef void* EFI_HANDLE;
typedef uint64_t EFI_STATUS;
typedef uint16_t CHAR16;

// Define the Simple Text Output Protocol struct
typedef struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    void* Reset;
    EFI_STATUS (*OutputString)(struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This, CHAR16 *String);
    void* TestString;
    void* QueryMode;
    void* SetMode;
    void* SetAttribute;
    EFI_STATUS (*ClearScreen)(struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This);
} EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

// Define the absolute bare-minimum UEFI System Table structure
typedef struct {
    char Header[24];
    CHAR16 *FirmwareVendor;
    uint32_t FirmwareRevision;
    EFI_HANDLE ConsoleInHandle;
    void *ConIn;
    EFI_HANDLE ConsoleOutHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;
} EFI_SYSTEM_TABLE;

// Native UEFI entry point function
EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
    // Clear the screen using the firmware function pointer
    SystemTable->ConOut->ClearScreen(SystemTable->ConOut);

    // Print string directly (L defines a wide UTF-16 string)
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Hello from my pure native UEFI C Bootloader!\r\n");
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Halted. Power off your PC to exit.\r\n");

    // Infinite loop to halt the system safely
    while (1) {
        __asm__ __volatile__("hlt");
    }

    return 0;
}

