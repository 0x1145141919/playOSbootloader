#pragma once
#include <Uefi.h>
#define ASCII 0
#define UTF_8 1
typedef struct{ 
    UINT32 horizentalResolution;
    UINT32 verticalResolution;
    EFI_GRAPHICS_PIXEL_FORMAT pixelFormat;
    UINT32 PixelsPerScanLine;
    EFI_PHYSICAL_ADDRESS FrameBufferBase;
    UINT32 FrameBufferSize;
}GlobalBasicGraphicInfoType;

typedef struct{
    UINT32 height;
    UINT32 width;
    UINT32* pixelDataBase;
}BGRR32bitsRawPictureType;
typedef struct{
    UINT32 CharacterWidth;
    UINT32 CharacterHeight;
    BOOLEAN isPreRendered;
    UINT32 CharacterSetType;
    UINT32 BackGroundColor;
    UINT32 CharacterColor;
    UINT8* BitMapBase;
    UINT32* ReanderedCharactersBase;
}
GlobalBitmapControlerType;
typedef struct 
{
    UINT16 WindowHeight;//整个shell窗体宽度分辨率
    UINT16 WindowWidth;
    UINT32 CharacterSetType;//暂时只支持ascii,utf8字符集
    // 将原来的UINT64 InnerMargins改为四个UINT16变量
    UINT16 TopMargin;     // 上边框厚度
    UINT16 BottomMargin;  // 下边框厚度
    UINT16 LeftMargin;    // 左边框厚度
    UINT16 RightMargin;   // 右边框厚度
    UINT8 *InputTextBuffer;
    UINT8 *OutputTextBuffer;
    GlobalBitmapControlerType* BitmapControler;
    UINT32 InputTextBufferSize;
    UINT32 OutputTextBufferSize;
    UINT32 ScreenModeFlag;
    /*
    暂定第一位为滚屏标志位，
    为1的时候若要输出字符则要滚动屏幕
    */
    UINT32 MarginColor;
    UINT32 UnrenderedSpaceColor;
    UINT16 WindowBeginX;
    UINT16 WindowBeginY;
    UINT16 CharacterBeginX;//以(windowbeginX,windowBeginY)+（topmargin，leftmargin）为原点的LCD坐标
    UINT16 CharacterBeginY;
    
}KernelShellControllerType;
extern KernelShellControllerType KernelShellController;
// 声明为extern避免多重定义

// BMP 文件标识符 (BM)
#define BMP_MAGIC 0x4D42

// 压缩类型
#define BI_BITFIELDS 3

#pragma pack(1)  // 严格1字节对齐

// 位图文件头 (14 字节)
typedef struct {
    UINT16  bfType;        // 文件类型，必须是 BMP_MAGIC ("BM")
    UINT32  bfSize;        // 文件总大小（字节）
    UINT16  bfReserved1;   // 保留字段，必须为 0
    UINT16  bfReserved2;   // 保留字段，必须为 0
    UINT32  bfOffBits;     // 像素数据起始偏移量
} EFI_BITMAP_FILE_HEADER;

// 位图信息头 (BITMAPV5HEADER, 124 字节)
typedef struct {
    UINT32  bV5Size;               // 信息头大小 (=124)
    INT32   bV5Width;              // 图像宽度（像素）
    INT32   bV5Height;             // 图像高度（像素）
    UINT16  bV5Planes;             // 颜色平面数（必须为 1）
    UINT16  bV5BitCount;           // 每像素位数（24 或 32）
    UINT32  bV5Compression;        // 压缩方式（必须为 BI_BITFIELDS）
    UINT32  bV5SizeImage;          // 像素数据大小（字节）
    INT32   bV5XPelsPerMeter;      // 水平分辨率（像素/米）
    INT32   bV5YPelsPerMeter;      // 垂直分辨率（像素/米）
    UINT32  bV5ClrUsed;            // 实际使用的调色板颜色数
    UINT32  bV5ClrImportant;       // 重要的颜色索引数
    UINT32  bV5RedMask;            // 红色通道位掩码（0x00FF0000）
    UINT32  bV5GreenMask;          // 绿色通道位掩码（0x0000FF00）
    UINT32  bV5BlueMask;           // 蓝色通道位掩码（0x000000FF）
    UINT32  bV5AlphaMask;          // Alpha通道位掩码（0 或 0xFF000000）
    UINT32  bV5CSType;             // 颜色空间类型（sRGB=0x73524742）
    
    // CIEXYZTRIPLE 结构（简化版）
    struct {
        INT32 ciexyzX;
        INT32 ciexyzY;
        INT32 ciexyzZ;
    } bV5Endpoints;
    
    UINT32  bV5GammaRed;           // 红色Gamma值
    UINT32  bV5GammaGreen;         // 绿色Gamma值
    UINT32  bV5GammaBlue;          // 蓝色Gamma值
    
    // V5 特有字段（在UEFI环境中可忽略）
    UINT32  bV5Intent;
    UINT32  bV5ProfileData;
    UINT32  bV5ProfileSize;
    UINT32  bV5Reserved;
} EFI_BITMAP_V5_HEADER;

// 完整的BMP文件头结构（138 字节）
typedef struct {
    EFI_BITMAP_FILE_HEADER  FileHeader;   // 文件头 (14 字节)
    EFI_BITMAP_V5_HEADER    InfoHeader;   // 信息头 (124 字节)
} EFI_BMP_HEADER;

// 单个像素结构（32位BGRA格式）
typedef union {
    UINT32  Value;          // 整个像素值
    struct {
        UINT8  Blue;        // 蓝色分量
        UINT8  Green;       // 绿色分量
        UINT8  Red;         // 红色分量
        UINT8  Alpha;       // Alpha分量
    } Components;
} EFI_BMP_PIXEL;

#pragma pack()  // 恢复默认对齐

// 文件读取状态码
#define EFI_BMP_SUCCESS     0
#define EFI_BMP_INVALID    -1
#define EFI_BMP_UNSUPPORTED -2

// 外部安全接口
int DrawHorizentalLineSecure(
    UINT32 start_vector_x,
    UINT32 start_vector_y,
    UINT32 length,
    UINT32 PixelData
);
int FillRectangleSecure(int x, int y, int width, int height, UINT32 PixelData);
int DrawPictureSecure(int start_vec_x, int start_vec_y, BGRR32bitsRawPictureType* picture);
int DrawVerticalLineSecure(int x, int y, int length, UINT32 PixelData);
int DrawCharacterWithoutRenderSecure
(
    int start_x, 
    int start_y, 
    CHAR16 ch
);
int InitialGlobalBasicGraphicInfo(
        UINT32 horizentalResolution,
    UINT32 verticalResolution,
    EFI_GRAPHICS_PIXEL_FORMAT pixelFormat,
    UINT32 PixelsPerScanLine,
    EFI_PHYSICAL_ADDRESS FrameBufferBase,
    UINT32 FrameBufferSize
);
int InitialGlobalCharacterSetBitmapControler(
    UINT32 CharacterHeight,
    UINT32 CharacterWidth,
    UINT32 BackGroundColor,
    UINT32 CharacterColor,
    UINT8* BitMapBase,
    BOOLEAN isPreRendered,
    UINT32* ReanderedCharactersBase
);
int InitialKernelShellControler(
    UINT16 WindowHeight,
    UINT16 WindowWidth,
    UINT32 CharacterSetType,
    UINT16 TopMargin,
    UINT16 BottomMargin,
    UINT16 LeftMargin,
    UINT16 RightMargin,
    UINT8 *InputTextBuffer,
    UINT8 *OutputTextBuffer,
    UINT32 InputTextBufferSize,
    GlobalBitmapControlerType *GlobalBitmapControler,
    UINT32 OutputTextBufferSize,
    UINT16 WindowBeginX,
    UINT16 WindowBeginY
);
extern UINT8 GlobalKernelShellInputBuffer[4096];
extern UINT8 GlobalKernelShellOutputBuffer[4096];
int kputsSecure(char*strbuff);
int kputcharSecure(UINT8 ch);
int kernelshellmoveupSecure(int yMovement);
