/*
 * GOS - minimal UEFI definitions (written from the UEFI 2.x specification).
 * Only the parts GOS actually uses are declared here.
 */
#ifndef GOS_EFI_H
#define GOS_EFI_H

#include <stdint.h>
#include <stddef.h>

#define EFIAPI __attribute__((ms_abi))

typedef uint64_t UINTN;
typedef int64_t  INTN;
typedef uint64_t EFI_STATUS;
typedef void    *EFI_HANDLE;
typedef void    *EFI_EVENT;
typedef uint16_t CHAR16;
typedef uint8_t  BOOLEAN;
typedef uint64_t EFI_PHYSICAL_ADDRESS;

#define EFI_SUCCESS            0ULL
#define EFI_ERR(x)             (0x8000000000000000ULL | (x))
#define EFI_INVALID_PARAMETER  EFI_ERR(2)
#define EFI_UNSUPPORTED        EFI_ERR(3)
#define EFI_BUFFER_TOO_SMALL   EFI_ERR(5)
#define EFI_NOT_READY          EFI_ERR(6)
#define EFI_DEVICE_ERROR       EFI_ERR(7)
#define EFI_WRITE_PROTECTED    EFI_ERR(8)
#define EFI_NOT_FOUND          EFI_ERR(14)
#define EFI_TIMEOUT            EFI_ERR(18)
#define EFI_ABORTED            EFI_ERR(21)
#define EFI_CONNECTION_FIN     EFI_ERR(104)
#define EFI_ERROR(s)           (((int64_t)(s)) < 0)

typedef struct { uint32_t d1; uint16_t d2; uint16_t d3; uint8_t d4[8]; } EFI_GUID;

typedef struct {
    uint64_t Signature; uint32_t Revision; uint32_t HeaderSize; uint32_t CRC32; uint32_t Reserved;
} EFI_TABLE_HEADER;

typedef struct {
    uint16_t Year; uint8_t Month, Day, Hour, Minute, Second, Pad1;
    uint32_t Nanosecond; int16_t TimeZone; uint8_t Daylight, Pad2;
} EFI_TIME;

/* ---- Text input ---- */
typedef struct { uint16_t ScanCode; CHAR16 UnicodeChar; } EFI_INPUT_KEY;

typedef struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL *, BOOLEAN);
    EFI_STATUS (EFIAPI *ReadKeyStroke)(struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL *, EFI_INPUT_KEY *);
    EFI_EVENT WaitForKey;
} EFI_SIMPLE_TEXT_INPUT_PROTOCOL;

typedef struct { uint32_t KeyShiftState; uint8_t KeyToggleState; } EFI_KEY_STATE;
typedef struct { EFI_INPUT_KEY Key; EFI_KEY_STATE KeyState; } EFI_KEY_DATA;

typedef struct EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(struct EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *, BOOLEAN);
    EFI_STATUS (EFIAPI *ReadKeyStrokeEx)(struct EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *, EFI_KEY_DATA *);
    EFI_EVENT WaitForKeyEx;
    void *SetState, *RegisterKeyNotify, *UnregisterKeyNotify;
} EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL;

#define EFI_SHIFT_STATE_VALID 0x80000000
#define EFI_RIGHT_SHIFT_PRESSED 0x01
#define EFI_LEFT_SHIFT_PRESSED  0x02
#define EFI_RIGHT_CONTROL_PRESSED 0x04
#define EFI_LEFT_CONTROL_PRESSED  0x08
#define EFI_RIGHT_ALT_PRESSED 0x10
#define EFI_LEFT_ALT_PRESSED  0x20
#define EFI_RIGHT_LOGO_PRESSED 0x40
#define EFI_LEFT_LOGO_PRESSED  0x80

typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    void *Reset;
    EFI_STATUS (EFIAPI *OutputString)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *, const CHAR16 *);
    void *TestString, *QueryMode, *SetMode, *SetAttribute;
    EFI_STATUS (EFIAPI *ClearScreen)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *);
    void *SetCursorPosition;
    EFI_STATUS (EFIAPI *EnableCursor)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *, BOOLEAN);
    void *Mode;
} EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

/* ---- Pointers ---- */
typedef struct { int32_t RelativeMovementX, RelativeMovementY, RelativeMovementZ; BOOLEAN LeftButton, RightButton; } EFI_SIMPLE_POINTER_STATE;
typedef struct { uint64_t ResolutionX, ResolutionY, ResolutionZ; BOOLEAN LeftButton, RightButton; } EFI_SIMPLE_POINTER_MODE;
typedef struct EFI_SIMPLE_POINTER_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(struct EFI_SIMPLE_POINTER_PROTOCOL *, BOOLEAN);
    EFI_STATUS (EFIAPI *GetState)(struct EFI_SIMPLE_POINTER_PROTOCOL *, EFI_SIMPLE_POINTER_STATE *);
    EFI_EVENT WaitForInput;
    EFI_SIMPLE_POINTER_MODE *Mode;
} EFI_SIMPLE_POINTER_PROTOCOL;

typedef struct { uint64_t CurrentX, CurrentY, CurrentZ; uint32_t ActiveButtons; } EFI_ABSOLUTE_POINTER_STATE;
typedef struct { uint64_t AbsoluteMinX, AbsoluteMinY, AbsoluteMinZ, AbsoluteMaxX, AbsoluteMaxY, AbsoluteMaxZ; uint32_t Attributes; } EFI_ABSOLUTE_POINTER_MODE;
typedef struct EFI_ABSOLUTE_POINTER_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(struct EFI_ABSOLUTE_POINTER_PROTOCOL *, BOOLEAN);
    EFI_STATUS (EFIAPI *GetState)(struct EFI_ABSOLUTE_POINTER_PROTOCOL *, EFI_ABSOLUTE_POINTER_STATE *);
    EFI_EVENT WaitForInput;
    EFI_ABSOLUTE_POINTER_MODE *Mode;
} EFI_ABSOLUTE_POINTER_PROTOCOL;

/* ---- Graphics output ---- */
typedef struct { uint32_t RedMask, GreenMask, BlueMask, ReservedMask; } EFI_PIXEL_BITMASK;
typedef struct {
    uint32_t Version, HorizontalResolution, VerticalResolution;
    uint32_t PixelFormat; EFI_PIXEL_BITMASK PixelInformation; uint32_t PixelsPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;
typedef struct {
    uint32_t MaxMode, Mode; EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info; UINTN SizeOfInfo;
    EFI_PHYSICAL_ADDRESS FrameBufferBase; UINTN FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;
typedef struct EFI_GRAPHICS_OUTPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *QueryMode)(struct EFI_GRAPHICS_OUTPUT_PROTOCOL *, uint32_t, UINTN *, EFI_GRAPHICS_OUTPUT_MODE_INFORMATION **);
    EFI_STATUS (EFIAPI *SetMode)(struct EFI_GRAPHICS_OUTPUT_PROTOCOL *, uint32_t);
    EFI_STATUS (EFIAPI *Blt)(struct EFI_GRAPHICS_OUTPUT_PROTOCOL *, void *, uint32_t, UINTN, UINTN, UINTN, UINTN, UINTN, UINTN, UINTN);
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *Mode;
} EFI_GRAPHICS_OUTPUT_PROTOCOL;
#define EfiBltVideoFill 0
#define EfiBltBufferToVideo 2

/* ---- Files ---- */
typedef struct EFI_FILE_PROTOCOL {
    uint64_t Revision;
    EFI_STATUS (EFIAPI *Open)(struct EFI_FILE_PROTOCOL *, struct EFI_FILE_PROTOCOL **, const CHAR16 *, uint64_t, uint64_t);
    EFI_STATUS (EFIAPI *Close)(struct EFI_FILE_PROTOCOL *);
    EFI_STATUS (EFIAPI *Delete)(struct EFI_FILE_PROTOCOL *);
    EFI_STATUS (EFIAPI *Read)(struct EFI_FILE_PROTOCOL *, UINTN *, void *);
    EFI_STATUS (EFIAPI *Write)(struct EFI_FILE_PROTOCOL *, UINTN *, const void *);
    EFI_STATUS (EFIAPI *GetPosition)(struct EFI_FILE_PROTOCOL *, uint64_t *);
    EFI_STATUS (EFIAPI *SetPosition)(struct EFI_FILE_PROTOCOL *, uint64_t);
    EFI_STATUS (EFIAPI *GetInfo)(struct EFI_FILE_PROTOCOL *, EFI_GUID *, UINTN *, void *);
    EFI_STATUS (EFIAPI *SetInfo)(struct EFI_FILE_PROTOCOL *, EFI_GUID *, UINTN, void *);
    EFI_STATUS (EFIAPI *Flush)(struct EFI_FILE_PROTOCOL *);
} EFI_FILE_PROTOCOL;
#define EFI_FILE_MODE_READ   0x1ULL
#define EFI_FILE_MODE_WRITE  0x2ULL
#define EFI_FILE_MODE_CREATE 0x8000000000000000ULL
#define EFI_FILE_DIRECTORY   0x10ULL

typedef struct {
    uint64_t Size, FileSize, PhysicalSize;
    EFI_TIME CreateTime, LastAccessTime, ModificationTime;
    uint64_t Attribute;
    CHAR16 FileName[1];
} EFI_FILE_INFO;

typedef struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL {
    uint64_t Revision;
    EFI_STATUS (EFIAPI *OpenVolume)(struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *, EFI_FILE_PROTOCOL **);
} EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;

typedef struct {
    uint32_t Revision; EFI_HANDLE ParentHandle; void *SystemTable;
    EFI_HANDLE DeviceHandle; void *FilePath; void *Reserved;
    uint32_t LoadOptionsSize; void *LoadOptions;
    void *ImageBase; uint64_t ImageSize; uint32_t ImageCodeType, ImageDataType; void *Unload;
} EFI_LOADED_IMAGE_PROTOCOL;

/* ---- HTTP (UEFI 2.5+) ---- */
typedef struct { uint8_t Addr[4]; } EFI_IPv4_ADDRESS;
typedef struct { BOOLEAN UseDefaultAddress; EFI_IPv4_ADDRESS LocalAddress, LocalSubnet; uint16_t LocalPort; } EFI_HTTPv4_ACCESS_POINT;
typedef struct {
    uint32_t HttpVersion; uint32_t TimeOutMillisec; BOOLEAN LocalAddressIsIPv6;
    union { EFI_HTTPv4_ACCESS_POINT *IPv4Node; void *IPv6Node; } AccessPoint;
} EFI_HTTP_CONFIG_DATA;
typedef struct { uint32_t Method; CHAR16 *Url; } EFI_HTTP_REQUEST_DATA;
typedef struct { uint32_t StatusCode; } EFI_HTTP_RESPONSE_DATA;
typedef struct { char *FieldName; char *FieldValue; } EFI_HTTP_HEADER;
typedef struct {
    union { EFI_HTTP_REQUEST_DATA *Request; EFI_HTTP_RESPONSE_DATA *Response; } Data;
    UINTN HeaderCount; EFI_HTTP_HEADER *Headers; UINTN BodyLength; void *Body;
} EFI_HTTP_MESSAGE;
typedef struct { EFI_EVENT Event; EFI_STATUS Status; EFI_HTTP_MESSAGE *Message; } EFI_HTTP_TOKEN;
typedef struct EFI_HTTP_PROTOCOL {
    void *GetModeData;
    EFI_STATUS (EFIAPI *Configure)(struct EFI_HTTP_PROTOCOL *, EFI_HTTP_CONFIG_DATA *);
    EFI_STATUS (EFIAPI *Request)(struct EFI_HTTP_PROTOCOL *, EFI_HTTP_TOKEN *);
    EFI_STATUS (EFIAPI *Cancel)(struct EFI_HTTP_PROTOCOL *, EFI_HTTP_TOKEN *);
    EFI_STATUS (EFIAPI *Response)(struct EFI_HTTP_PROTOCOL *, EFI_HTTP_TOKEN *);
    EFI_STATUS (EFIAPI *Poll)(struct EFI_HTTP_PROTOCOL *);
} EFI_HTTP_PROTOCOL;
typedef struct EFI_SERVICE_BINDING_PROTOCOL {
    EFI_STATUS (EFIAPI *CreateChild)(struct EFI_SERVICE_BINDING_PROTOCOL *, EFI_HANDLE *);
    EFI_STATUS (EFIAPI *DestroyChild)(struct EFI_SERVICE_BINDING_PROTOCOL *, EFI_HANDLE);
} EFI_SERVICE_BINDING_PROTOCOL;

/* ---- Services ---- */
typedef struct {
    EFI_TABLE_HEADER Hdr;
    EFI_STATUS (EFIAPI *GetTime)(EFI_TIME *, void *);
    EFI_STATUS (EFIAPI *SetTime)(EFI_TIME *);
    void *GetWakeupTime, *SetWakeupTime, *SetVirtualAddressMap, *ConvertPointer;
    EFI_STATUS (EFIAPI *GetVariable)(const CHAR16 *, EFI_GUID *, uint32_t *, UINTN *, void *);
    void *GetNextVariableName;
    EFI_STATUS (EFIAPI *SetVariable)(const CHAR16 *, EFI_GUID *, uint32_t, UINTN, void *);
    void *GetNextHighMonotonicCount;
    void (EFIAPI *ResetSystem)(uint32_t, EFI_STATUS, UINTN, void *);
} EFI_RUNTIME_SERVICES;
#define EfiResetCold 0
#define EfiResetShutdown 2

typedef enum { AllocateAnyPages, AllocateMaxAddress, AllocateAddress } EFI_ALLOCATE_TYPE;
#define EfiLoaderData 2
#define EfiConventionalMemory 7
#define ByProtocol 2

typedef struct {
    uint32_t Type; uint32_t Pad; EFI_PHYSICAL_ADDRESS PhysicalStart; uint64_t VirtualStart; uint64_t NumberOfPages; uint64_t Attribute;
} EFI_MEMORY_DESCRIPTOR;

#define EVT_TIMER 0x80000000
#define TimerRelative 2

typedef struct {
    EFI_TABLE_HEADER Hdr;
    void *RaiseTPL, *RestoreTPL;
    EFI_STATUS (EFIAPI *AllocatePages)(EFI_ALLOCATE_TYPE, uint32_t, UINTN, EFI_PHYSICAL_ADDRESS *);
    EFI_STATUS (EFIAPI *FreePages)(EFI_PHYSICAL_ADDRESS, UINTN);
    EFI_STATUS (EFIAPI *GetMemoryMap)(UINTN *, EFI_MEMORY_DESCRIPTOR *, UINTN *, UINTN *, uint32_t *);
    EFI_STATUS (EFIAPI *AllocatePool)(uint32_t, UINTN, void **);
    EFI_STATUS (EFIAPI *FreePool)(void *);
    EFI_STATUS (EFIAPI *CreateEvent)(uint32_t, UINTN, void *, void *, EFI_EVENT *);
    EFI_STATUS (EFIAPI *SetTimer)(EFI_EVENT, uint32_t, uint64_t);
    EFI_STATUS (EFIAPI *WaitForEvent)(UINTN, EFI_EVENT *, UINTN *);
    EFI_STATUS (EFIAPI *SignalEvent)(EFI_EVENT);
    EFI_STATUS (EFIAPI *CloseEvent)(EFI_EVENT);
    EFI_STATUS (EFIAPI *CheckEvent)(EFI_EVENT);
    void *InstallProtocolInterface, *ReinstallProtocolInterface, *UninstallProtocolInterface;
    EFI_STATUS (EFIAPI *HandleProtocol)(EFI_HANDLE, EFI_GUID *, void **);
    void *Reserved, *RegisterProtocolNotify;
    EFI_STATUS (EFIAPI *LocateHandle)(uint32_t, EFI_GUID *, void *, UINTN *, EFI_HANDLE *);
    void *LocateDevicePath, *InstallConfigurationTable;
    void *LoadImage, *StartImage, *Exit, *UnloadImage, *ExitBootServices;
    void *GetNextMonotonicCount;
    EFI_STATUS (EFIAPI *Stall)(UINTN);
    EFI_STATUS (EFIAPI *SetWatchdogTimer)(UINTN, uint64_t, UINTN, CHAR16 *);
    EFI_STATUS (EFIAPI *ConnectController)(EFI_HANDLE, EFI_HANDLE *, void *, BOOLEAN);
    void *DisconnectController;
    void *OpenProtocol, *CloseProtocol, *OpenProtocolInformation;
    void *ProtocolsPerHandle;
    EFI_STATUS (EFIAPI *LocateHandleBuffer)(uint32_t, EFI_GUID *, void *, UINTN *, EFI_HANDLE **);
    EFI_STATUS (EFIAPI *LocateProtocol)(EFI_GUID *, void *, void **);
    void *InstallMultipleProtocolInterfaces, *UninstallMultipleProtocolInterfaces, *CalculateCrc32;
    void *CopyMem, *SetMem, *CreateEventEx;
} EFI_BOOT_SERVICES;

typedef struct {
    EFI_TABLE_HEADER Hdr;
    CHAR16 *FirmwareVendor; uint32_t FirmwareRevision;
    EFI_HANDLE ConsoleInHandle; EFI_SIMPLE_TEXT_INPUT_PROTOCOL *ConIn;
    EFI_HANDLE ConsoleOutHandle; EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;
    EFI_HANDLE StandardErrorHandle; EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *StdErr;
    EFI_RUNTIME_SERVICES *RuntimeServices; EFI_BOOT_SERVICES *BootServices;
    UINTN NumberOfTableEntries; void *ConfigurationTable;
} EFI_SYSTEM_TABLE;

/* GUIDs */
#define GUID_GOP        {0x9042a9de,0x23dc,0x4a38,{0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a}}
#define GUID_LOADED_IMG {0x5b1b31a1,0x9562,0x11d2,{0x8e,0x3f,0x00,0xa0,0xc9,0x69,0x72,0x3b}}
#define GUID_SFS        {0x964e5b22,0x6459,0x11d2,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}}
#define GUID_FILE_INFO  {0x09576e92,0x6d3f,0x11d2,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}}
#define GUID_TEXT_IN_EX {0xdd9e7534,0x7762,0x4698,{0x8c,0x14,0xf5,0x85,0x17,0xa6,0x25,0xaa}}
#define GUID_SPOINTER   {0x31878c87,0x0b75,0x11d5,{0x9a,0x4f,0x00,0x90,0x27,0x3f,0xc1,0x4d}}
#define GUID_APOINTER   {0x8d59d32b,0xc655,0x4ae9,{0x9b,0x15,0xf2,0x59,0x04,0x99,0x2a,0x43}}
#define GUID_HTTP_SB    {0xbdc8e6af,0xd9bc,0x4379,{0xa7,0x2a,0xe0,0xc4,0xe7,0x5d,0xae,0x1c}}
#define GUID_HTTP       {0x7a59b29b,0x910b,0x4171,{0x82,0x42,0xa8,0x5a,0x0d,0xf2,0x5b,0x5b}}
#define GUID_SNP        {0xa19832b9,0xac25,0x11d3,{0x9a,0x2d,0x00,0x90,0x27,0x3f,0xc1,0x4d}}

#endif
