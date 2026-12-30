#pragma once

#include <vector>

#include "Globals.h"

namespace Scaleform {
    using UInt8 = uint8_t;
    using UByte = UInt8;
    using SInt16 = int16_t;
    using UInt16 = uint16_t;
    using SInt32 = int32_t;
    using UInt32 = uint32_t;
    using SPInt = ptrdiff_t;
    using UPInt = size_t;
    using Double = double;

    template <typename T>
    struct Ptr {
        Ptr() = default;

        explicit Ptr(T* p_Object)
            : pObject(p_Object) {
            if (pObject) {
                pObject->AddRef();
            }
        }

        Ptr(const Ptr& p_Other)
            : Ptr(p_Other.pObject) {
        }

        ~Ptr() {
            if (pObject) {
                pObject->Release();
            }
        }

        Ptr& operator=(T* p_Object) {
            if (p_Object) {
                p_Object->AddRef();
            }

            T* s_OldObject = pObject;
            pObject = p_Object;

            if (s_OldObject) {
                s_OldObject->Release();
            }

            return *this;
        }

        Ptr& operator=(const Ptr& p_Other) {
            return operator=(p_Other.pObject);
        }

        T* operator->() const {
            return pObject;
        }

        T* pObject;
    };

    struct RefCountImplCore {
        virtual ~RefCountImplCore() = 0;

        void AddRef() {
            _InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&RefCount), 1);
        }

        void Release() {
            if (_InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&RefCount), -1) == 1) {
                delete this;
            }
        }

        volatile int32_t RefCount;
    };

    class RefCountImpl : public RefCountImplCore {};

    template<class Base, int StatType>
    class RefCountBaseStatImpl : public Base {};

    template<class C, int StatType>
    class RefCountBase : public RefCountBaseStatImpl<RefCountImpl, StatType> {};

    struct RefCountNTSImplCore {
        virtual ~RefCountNTSImplCore() = 0;

        int32_t RefCount;
    };

    class RefCountNTSImpl : public RefCountNTSImplCore {
    public:
        void AddRef() {
            ++RefCount;
        }

        void Release() {
            if (--RefCount == 0) {
                delete this;
            }
        }
    };

    template<class C, int StatType>
    class RefCountBaseNTS : public RefCountBaseStatImpl<RefCountNTSImpl, StatType> {
    };

    class RefCountWeakSupportImpl;

    struct WeakPtrProxy {
        int32_t RefCount;
        RefCountWeakSupportImpl* pObject;
    };

    class RefCountWeakSupportImpl : public RefCountNTSImpl {
        WeakPtrProxy* pWeakProxy;
    };

    template<class C, int StatType>
    class RefCountBaseWeakSupport
        : public RefCountBaseStatImpl<RefCountWeakSupportImpl, StatType> {
    };

    class RefCountVImpl : public RefCountImplCore {};

    template<class C, int StatType>
    class RefCountBaseV : public RefCountBaseStatImpl<RefCountVImpl, StatType> {
    };

    template <typename T>
    struct AtomicValueBase {
        T* volatile Value;
    };

    template <typename T>
    class AtomicInt : public AtomicValueBase<T> {};

    enum class StatBasicValues {
        StatGroup_Default = 0x0,
        StatGroup_Core = 0x10,
        Stat_Mem = 0x1,
        Stat_Default_Mem = 0x2,
        StatHeap_Start = 0x10,
        Stat_MaxId = 0x1000,
        Stat_EntryCount = 0x200,
        HeapId_Default = 0x1
    };

    enum GStatRenderer {
        StatRender_Default = 0x40,
        StatRender_Mem = 0x41,
        StatRender_MeshStaging_Mem = 0x42,
        StatRender_RenderPipeline_Mem = 0x43,
        StatRender_MeshCacheMgmt_Mem = 0x44,
        StatRender_Context_Mem = 0x45,
        StatRender_NodeData_Mem = 0x46,
        StatRender_TreeCache_Mem = 0x47,
        StatRender_TextureManager_Mem = 0x48,
        StatRender_MatrixPool_Mem = 0x49,
        StatRender_Text_Mem = 0x4A,
        StatRender_Font_Mem = 0x4B
    };

    enum class StatGroup {
        StatGroup_Renderer = 0x40,
        StatGroup_RenderGen = 0x80,
        StatGroup_GFxFontCache = 0xC0,
        StatGroup_GFxMovieData = 0x100,
        StatGroup_GFxMovieView = 0x140,
        StatGroup_GFxRenderCache = 0x180,
        StatGroup_GFxPlayer = 0x1C0,
        StatGroup_GFxIME = 0x200,
        StatGroup_GFxAmp = 0x240,
        Stat_Image_Mem = 0x3,
        Stat_Sound_Mem = 0x4,
        Stat_String_Mem = 0x5,
        Stat_Video_Mem = 0x6,
        Stat_Debug_Mem = 0x7,
        Stat_DebugHUD_Mem = 0x8,
        Stat_DebugTracker_Mem = 0x9,
        Stat_StatBag_Mem = 0xA
    };

    template <typename T>
    struct ListNode {
        union {
            T* pPrev;
            void* pVoidPrev;
        };

        union {
            T* pNext;
            void* pVoidNext;
        };
    };

    template <typename T, typename B = T, typename N = ListNode<T>>
    struct ListBase {
        N Root;
    };

    template <typename T, typename B = T, typename N = ListNode<T>>
    class List : public ListBase<T, B, N> {
    };

    struct AllocInfo {
        uint32_t StatId;
    };

    class MemoryHeap : public ListNode<MemoryHeap> {
    public:
        virtual ~MemoryHeap() = 0;
        virtual void MemoryHeap_Unk1() = 0;
        virtual void MemoryHeap_Unk2() = 0;
        virtual void MemoryHeap_Unk3() = 0;
        virtual void MemoryHeap_Unk4() = 0;
        virtual void MemoryHeap_Unk5() = 0;
        virtual void MemoryHeap_Unk6() = 0;
        virtual void MemoryHeap_Unk7() = 0;
        virtual void MemoryHeap_Unk8() = 0;
        virtual void MemoryHeap_Unk9() = 0;
        virtual void MemoryHeap_Unk10() = 0;
        virtual void* Realloc(void* oldPtr, UPInt newSize) = 0;
        virtual void Free(void* ptr) = 0;
        virtual void* AllocAutoHeap(const void* thisPtr, UPInt size, const AllocInfo* info) = 0;
        virtual void* AllocAutoHeap(const void* thisPtr, UPInt size, UPInt align, const AllocInfo* info) = 0;
    };

    struct String {
        ~String() {
            const uintptr_t s_Address = HeapTypeBits & ~uintptr_t{ 3 };

            auto* s_Data = reinterpret_cast<DataDesc*>(s_Address);

            if (InterlockedDecrement(reinterpret_cast<volatile LONG*>(&s_Data->RefCount)) == 0) {
                (*Globals::GlobalHeap)->Free(s_Data);
            }
        }

        struct DataDesc {
            UPInt Size;
            volatile SInt32 RefCount;
            char Data[1];
        };

        union {
            DataDesc* pData;
            UPInt HeapTypeBits;
        };

        const char* ToCStr() const {
            const auto s_Address = HeapTypeBits & ~uintptr_t{ 3 };

            if (!s_Address) {
                return "";
            }

            const auto* s_Data = reinterpret_cast<const DataDesc*>(s_Address);

            return s_Data->Data;
        }
    };

    class StringLH : public String {};

    class StringDH : public String {
    public:
        PAD(0x8); // 0x8
    };

    struct Range {
        SPInt Index;
        UPInt Length;
    };

    template <typename T>
    class RangeData : public Range {
    public:
        T Data;
    };

    template <typename T, typename ArrayType>
    struct RangeDataArray {
        using RangeArrayType = ArrayType;

        RangeArrayType Ranges;
    };

    struct ArrayDefaultPolicy {
        UPInt Capacity;
    };

    template<int StatType>
    struct AllocatorBaseLH {};

    template<class T, int StatType>
    struct AllocatorLH : AllocatorBaseLH<StatType> {};

    template<class T, class Allocator, class SizePolicy>
    class ArrayDataBase {
    public:
        using ValueType = T;

        ValueType* Data;
        UPInt Size;
        SizePolicy Policy;
    };

    template<class T, class Allocator, class SizePolicy>
    class ArrayData : public ArrayDataBase<T, Allocator, SizePolicy> {
    };

    template<class ArrayDataType>
    class ArrayBase {
    public:
        using ValueType = typename ArrayDataType::ValueType;

        ArrayDataType Data;

        ValueType* begin() {
            return Data.Data;
        }

        ValueType* end() {
            return Data.Data ? Data.Data + Data.Size : nullptr;
        }

        const ValueType* begin() const {
            return Data.Data;
        }

        const ValueType* end() const {
            return Data.Data ? Data.Data + Data.Size : nullptr;
        }
    };

    template<class T, int StatType, class SizePolicy = ArrayDefaultPolicy>
    class ArrayLH
        : public ArrayBase<ArrayData<T, AllocatorLH<T, StatType>, SizePolicy>> {
    };

    template<int StatType>
    struct AllocatorBaseGH {};

    template<class T, int StatType>
    class AllocatorGH : public AllocatorBaseGH<StatType> {};

    template<class T, int StatType, class SizePolicy = ArrayDefaultPolicy>
    class Array : public ArrayBase<ArrayData<T, AllocatorGH<T, StatType>, SizePolicy>> {};

    class Log;

    class File {
    public:
        virtual ~File() = default;
        virtual const char* GetFilePath() = 0;
        virtual bool IsValid() = 0;
        virtual bool IsWritable() = 0;
        virtual int32_t Tell() = 0;
        virtual int64_t LTell() = 0;
        virtual int32_t GetLength() = 0;
        virtual int64_t LGetLength() = 0;
        virtual int32_t GetErrorCode() = 0;
        virtual int32_t Write(const uint8_t* p_Buffer, int32_t p_NumBytes) = 0;
        virtual int32_t Read(uint8_t* p_Buffer, int32_t p_NumBytes) = 0;
        virtual int32_t SkipBytes(int32_t p_NumBytes) = 0;
        virtual int32_t BytesAvailable() = 0;
        virtual bool Flush() = 0;
        virtual int32_t Seek(int32_t p_Offset, int32_t p_Origin) = 0;
        virtual int64_t LSeek(int64_t p_Offset, int32_t p_Origin) = 0;
        virtual int32_t SeekStart() = 0;
        virtual bool ChangeSize(int32_t p_NewSize) = 0;
        virtual int32_t CopyFromStream(File* p_Stream, int32_t p_ByteSize) = 0;
        virtual bool Close() = 0;

        int32_t m_nRefCount;
    };

    class MemoryFile : public File {
    public:
        void* m_sFilePath;
        const uint8_t* m_pFileData;
        int32_t m_nFileSize;
        int32_t m_nFileIndex;
        bool m_bValid;

        ZHMSDK_API static File* Create(const char* p_Url, const std::vector<uint8_t>& p_Data);
    };

    template <typename T, typename U = T>
    struct ListNodeSafe {
        union {
            T* pPrev;
            void* pVoidPrev;
        };

        union {
            U* pNext;
            void* pVoidNext;
        };
    };

    namespace Render {
        template <typename T>
        struct RectData {
            T x1;
            T y1;
            T x2;
            T y2;
        };

        template <typename T>
        class Rect : public RectData<T> {};

        template <typename T>
        struct Matrix2x4Data {
            T M[2][4];
        };

        template <typename T>
        class Matrix2x4 : public Matrix2x4Data<T> {};

        template <typename T>
        struct Matrix3x4Data {
            T M[3][4];
        };

        template <typename T>
        class Matrix3x4 : public Matrix3x4Data<T> {};

        template <typename T>
        struct Matrix4x4Data {
            T M[4][4];
        };

        template <typename T>
        class Matrix4x4 : public Matrix4x4Data<T> {};

        using Matrix2F = Matrix2x4<float>;
        using Matrix3F = Matrix3x4<float>;
        using Matrix4F = Matrix4x4<float>;

        using RectF = Rect<float>;

        namespace ContextImpl {
            struct Context;

            class Entry : ListNodeSafe<Entry, Entry> {};

            struct EntryData {
                virtual ~EntryData() = 0;

                UInt16 Type;
                UInt16 Flags;
            };
        }

        class TreeNode : public ContextImpl::Entry {};

        enum class BlendMode {
            Blend_None = 0x0,
            Blend_Normal = 0x1,
            Blend_Layer = 0x2,
            Blend_Multiply = 0x3,
            Blend_Screen = 0x4,
            Blend_Lighten = 0x5,
            Blend_Darken = 0x6,
            Blend_Difference = 0x7,
            Blend_Add = 0x8,
            Blend_Subtract = 0x9,
            Blend_Invert = 0xA,
            Blend_Alpha = 0xB,
            Blend_Erase = 0xC,
            Blend_Overlay = 0xD,
            Blend_HardLight = 0xE,
            Blend_Overwrite = 0xF,
            Blend_OverwriteAll = 0x10,
            Blend_FullAdditive = 0x11,
            Blend_FilterBlend = 0x12,
            Blend_Ignore = 0x13,
            Blend_Count = 0x14,
            Blend_Invalid = 0x15
        };

        template <typename T>
        struct Point {
            T x;
            T y;
        };

        using PointF = Point<float>;

        class TreeContainer;

        struct Cxform {
            float M[2][4];
        };

        struct MeshProvider {
            virtual ~MeshProvider() = 0;
        };

        class MeshProvider_RCImpl :
            public RefCountBase<MeshProvider_RCImpl, static_cast<int32_t>(StatBasicValues::Stat_Default_Mem)>,
            public MeshProvider {
        };

        class MeshProvider_KeySupport : public MeshProvider_RCImpl {
        public:
            PAD(0x10); // 0x18
        };

        class ComplexFill :
            public RefCountBase<ComplexFill, static_cast<int32_t>(GStatRenderer::StatRender_TreeCache_Mem)> {
        public:
            PAD(0x34); // 0x10
            uint32_t BindIndex; // 0x44
        };

        struct FillStyleType {
            UInt32 Color;
            Ptr<ComplexFill> pFill;
        };

        class ShapeDataInterface :
            public RefCountBase<ShapeDataInterface, static_cast<int32_t>(GStatRenderer::StatRender_TreeCache_Mem)> {
        public:
            virtual void ShapeDataInterface_Unk1() = 0;
            virtual uint32_t GetFillStyleCount() = 0;
            virtual void ShapeDataInterface_Unk2() = 0;
            virtual void GetFillStyle(uint32_t idx, FillStyleType* p) = 0;
        };

        class ShapeMeshProvider : public MeshProvider_KeySupport {
        public:
            PAD(0x30); // 0x28
            Ptr<ShapeDataInterface> pShapeData; // 0x58
        };

        struct Viewport {
            int32_t BufferWidth;
            int32_t BufferHeight;
            int32_t Left;
            int32_t Top;
            int32_t Width;
            int32_t Height;
            int32_t ScissorLeft;
            int32_t ScissorTop;
            int32_t ScissorWidth;
            int32_t ScissorHeight;
            uint32_t Flags;
        };

        class Image;

        class ImageBase : public RefCountBaseV<Image, static_cast<int32_t>(StatGroup::Stat_Image_Mem)> {
        };

        class Image : public ImageBase {};

        class GradientData :public RefCountBase<GradientData, 257> {
        };

        struct Color {
            struct Rgb32 {
                UByte Blue;
                UByte Green;
                UByte Red;
                UByte Alpha;
            };

            union {
                Rgb32 Channels;
                UInt32 Raw;
            };
        };

        struct BlurFilterParams {
            uint32_t Mode;
            uint32_t Passes;
            float BlurX;
            float BlurY;
            PointF Offset;
            float Strength;
            Color Colors[2];
            Ptr<GradientData> Gradient;
        };

        enum class FilterType {
            Filter_Blur = 0x0,
            Filter_Shadow = 0x1,
            Filter_Glow = 0x2,
            Filter_Bevel = 0x3,
            Filter_GradientGlow = 0x4,
            Filter_GradientBevel = 0x5,
            Filter_Blur_End = 0x5,
            Filter_ColorMatrix = 0x8,
            Filter_Convolution = 0x9,
            Filter_DisplacementMap = 0xA,
            Filter_CacheAsBitmap = 0xB
        };

        class Filter : public RefCountBase<Filter, static_cast<int32_t>(StatBasicValues::Stat_Default_Mem)> {
        public:
            FilterType Type;
            bool Frozen;
        };

        class BlurFilterImpl : public Filter {
        public:
            BlurFilterParams Params;
            float Distance;
            float Angle;
        };

        class ShadowFilter : public BlurFilterImpl {};

        class CacheAsBitmapFilter : public Filter {};

        class FilterSet : public RefCountBase<FilterSet, static_cast<int32_t>(StatBasicValues::Stat_Default_Mem)> {
        public:
            Array<Ptr<Filter>, 2, ArrayDefaultPolicy> Filters;
            bool Frozen;
            bool CacheAsBitmap;
            Ptr<CacheAsBitmapFilter> pCacheAsBitmapFilter;
        };

        namespace Text {
            class Allocator : RefCountBaseNTS<Allocator, static_cast<int32_t>(GStatRenderer::StatRender_Text_Mem)> {};

            class FontHandle : RefCountBase<FontHandle, static_cast<int32_t>(GStatRenderer::StatRender_Text_Mem)> {
            public:
                PAD(0x10); // 0x10
                StringLH FontName; // 0x20
                float FontScaleFactor; // 0x28
            };

            struct ImageDesc;

            struct TextFormat {
                enum {
                    Format_Bold = 1,
                    Format_Italic = 2,
                    Format_Underline = 4,
                    Format_Kerning = 8
                };

                enum {
                    PresentMask_Color = 1,
                    PresentMask_LetterSpacing = 2,
                    PresentMask_FontList = 4,
                    PresentMask_FontSize = 8,
                    PresentMask_Bold = 16,
                    PresentMask_Italic = 32,
                    PresentMask_Underline = 64,
                    PresentMask_Kerning = 128,
                    PresentMask_Url = 256,
                    PresentMask_ImageDesc = 512,
                    PresentMask_Alpha = 1024,
                    PresentMask_FontHandle = 2048,
                    PresentMask_SingleFontName = 4096
                };

                Allocator* pAllocator;
                uint32_t RefCount;            // 0x08
                PAD(0x4);                     // 0x0C

                StringDH FontList;            // 0x10
                StringDH Url;                 // 0x20

                Ptr<ImageDesc> pImageDesc;    // 0x30
                Ptr<FontHandle> pFontHandle;  // 0x38

                uint32_t ColorV;              // 0x40
                float LetterSpacing;         // 0x44
                uint16_t FontSize;            // 0x48
                uint8_t FormatFlags;          // 0x4A
                PAD(0x1);                     // 0x4B
                uint16_t PresentMask;         // 0x4C
                PAD(0x2);                     // 0x4E
            }; // Size: 0x50

            struct ParagraphFormat {
                Allocator* pAllocator; // 0x0
                uint32_t RefCount; // 0x8
                uint32_t* pTabStops; // 0x10
                UInt16 BlockIndent; // 0x18
                SInt16 Indent; // 0x1A
                SInt16 Leading; // 0x1C
                UInt16 LeftMargin; // 0x1E
                UInt16 RightMargin; // 0x20
                UInt16 Unknown1; // 0x22
                UInt16 Unknown2; // 0x24
                UInt16 PresentMask; // 0x26
            };

            struct Paragraph {
                using TextFormatArrayType = RangeDataArray<
                    Ptr<TextFormat>,
                    ArrayLH<
                    RangeData<Ptr<TextFormat>>,
                    static_cast<int32_t>(StatBasicValues::Stat_Default_Mem),
                    ArrayDefaultPolicy>
                >;

                struct TextBuffer {
                    char16_t* pText;
                    Scaleform::UPInt Size;
                    Scaleform::UPInt Allocated;
                };

                UPInt GetLength() const {
                    if (Text.Size) {
                        return Text.Size - (Text.pText[Text.Size - 1] == 0);
                    }

                    return 0;
                }

                TextBuffer Text;
                Ptr<ParagraphFormat> pFormat;
                TextFormatArrayType FormatInfo;
                UPInt StartIndex;
            };

            class StyledText :
                public RefCountBaseNTS<StyledText, static_cast<int32_t>(GStatRenderer::StatRender_Text_Mem)> {
            public:
                struct ParagraphPtrWrapper {
                    Paragraph* pPara;
                };

                using ParagraphArrayType = ArrayLH<
                    ParagraphPtrWrapper,
                    static_cast<int32_t>(StatBasicValues::Stat_Default_Mem),
                    ArrayDefaultPolicy
                >;

                Ptr<Allocator> pTextAllocator; // 0x10
                ParagraphArrayType Paragraphs; // 0x18
                PAD(0x8); // 0x30
                Ptr<TextFormat> pDefaultTextFormat; // 0x38
            };

            class FontManagerBase :
                public RefCountBase<FontManagerBase, static_cast<int32_t>(GStatRenderer::StatRender_Text_Mem)> {
            };

            class TextFilter : RefCountBaseNTS<TextFilter, static_cast<int32_t>(GStatRenderer::StatRender_Text_Mem)> {
            public:
                float BlurX;
                float BlurY;
                float BlurStrength;
                BlurFilterParams ShadowParams;
                uint32_t ShadowFlags;
                float ShadowAngle;
                float ShadowDistance;
                UInt8 ShadowAlpha;
            };

            class EditorKitBase :
                public RefCountBase<EditorKitBase, static_cast<int32_t>(GStatRenderer::StatRender_Text_Mem)> {
            };

            class DocView : public RefCountBase<DocView, static_cast<int32_t>(GStatRenderer::StatRender_Text_Mem)> {
            public:
                class DocumentText : public StyledText {
                public:
                    DocView* pDocument;
                };

                Ptr<DocumentText> pDocument; // 0x10
                Ptr<FontManagerBase> pFontManager; // 0x18
                PAD(0xA0); // 0x20
                uint32_t TextWidth; // 0xC0
                uint32_t TextHeight; // 0xC4
                uint32_t MaxLength; // 0xC8
                PAD(0xC); // 0xCC
                Ptr<EditorKitBase> pEditorKit; // 0xD8
                TextFilter Filter; // 0xE0
                PAD(0x8); // 0x140
                UInt32 BorderColor; // 0x148
                UInt32 BackgroundColor; // 0x14C
                PAD(0x9); // 0x150
                Scaleform::UInt8 AlignProps; // 0x159
                Scaleform::UInt8 FlagsEx; // 0x15A
            };
        }

        class TreeText : public TreeNode {
        public:
            enum Alignment {
                Align_Left_3 = 0,
                Align_Default = 0,
                Align_Right_3 = 1,
                Align_Center_3 = 2,
                Align_Justify_0 = 3
            };

            enum VAlignment {
                VAlign_Top_0 = 0,
                VAlign_Default = 0,
                VAlign_Center_0 = 1,
                VAlign_Bottom_0 = 2
            };
        };
    }

    namespace GFx {
        using Double = Scaleform::Double;

        enum class StatMovieView {
            StatMV_Default = 0x140,
            StatMV_Mem = 0x141,
            StatMV_MovieClip_Mem = 0x142,
            StatMV_ActionScript_Mem = 0x143,
            StatMV_ASString_Mem = 0x144,
            StatMV_Text_Mem = 0x145,
            StatMV_XML_Mem = 0x146,
            StatMV_Other_Mem = 0x147,
            StatMV_VM = 0x148,
            StatMV_VM_VM_Mem = 0x149,
            StatMV_VM_CallFrame_Mem = 0x14A,
            StatMV_VM_VTable_Mem = 0x14B,
            StatMV_VM_DynAttrHash_Mem = 0x14C,
            StatMV_VM_SlotInfo_Mem = 0x14D,
            StatMV_VM_SlotInfoHash_Mem = 0x14E,
            StatMV_VM_CTraits_Mem = 0x14F,
            StatMV_VM_Class_Mem = 0x150,
            StatMV_VM_ITraits_Mem = 0x151,
            StatMV_VM_Instance_Mem = 0x152,
            StatMV_VM_AbcFile_Mem = 0x153,
            StatMV_VM_AbcConstPool_Mem = 0x154,
            StatMV_VM_VMAbcFile_Mem = 0x155,
            StatMV_VM_VMAbcFileIntNs_Mem = 0x156,
            StatMV_VM_VMAbcFileIntNsSet_Mem = 0x157,
            StatMV_VM_VMAbcFileIntStr_Mem = 0x158,
            StatMV_VM_VMAbcFileBubble_Mem = 0x159,
            StatMV_VM_VMAbcFileMBIArray_Mem = 0x15A,
            StatMV_VM_VMAbcFileWordCode_Mem = 0x15B,
            StatMV_VM_Tracer_Mem = 0x15C,
            StatMV_VM_DebugInfo_Mem = 0x15D,
            StatMV_Tks = 0x15E,
            StatMV_Advance_Tks = 0x15F,
            StatMV_Action_Tks = 0x160,
            StatMV_Seek_Tks = 0x161,
            StatMV_Timeline_Tks = 0x162,
            StatMV_Input_Tks = 0x163,
            StatMV_Mouse_Tks = 0x164,
            StatMV_ScriptCommunication_Tks = 0x165,
            StatMV_GetVariable_Tks = 0x166,
            StatMV_SetVariable_Tks = 0x167,
            StatMV_Invoke_Tks = 0x168,
            StatMV_InvokeAction_Tks = 0x169,
            StatMV_Display_Tks = 0x16A,
            StatMV_FontThrash_Tks = 0x16B,
            StatMV_GradientGen_Tks = 0x16C,
            StatMV_FontMiss_Tks = 0x16D,
            StatMV_Counters = 0x16E,
            StatMV_Invoke_Cnt = 0x16F,
            StatMV_MCAdvance_Cnt = 0x170,
            StatMV_Tessellate_Cnt = 0x171
        };

        struct StateBag {
            virtual StateBag* GetStateBagImpl() const = 0;
        };

        class ResourceLibBase;

        struct ResourceKey {
            using KeyHandle = void*;

            struct KeyInterface {
                virtual ~KeyInterface() = 0;
            };

            KeyInterface* pKeyInterface;
            KeyHandle hKeyData;
        };

        struct ResourceReport {
            virtual  ~ResourceReport() = 0;
        };

        struct Resource {
            enum class ResourceType {
                RT_CharacterDef_Bit = 0x80,
                RT_None = 0x0,
                RT_Image = 0x1,
                RT_Font = 0x2,
                RT_MovieDef = 0x3,
                RT_SoundSample = 0x4,
                RT_MovieDataDef = 0x80,
                RT_ButtonDef = 0x81,
                RT_TextDef = 0x82,
                RT_EditTextDef = 0x83,
                RT_SpriteDef = 0x84,
                RT_ShapeDef = 0x85,
                RT_VideoDef = 0x86,
                RT_TypeCode_Mask = 0xFF00,
                RT_TypeCode_Shift = 0x8
            };

            enum class ResourceUse {
                Use_None = 0x0,
                Use_Bitmap = 0x1,
                Use_Gradient = 0x2,
                Use_FontTexture = 0x3,
                Use_SoundSample = 0x4,
                Use_TypeCode_Mask = 0xFF
            };

            virtual ~Resource() = 0;
            virtual ResourceKey* GetKey(ResourceKey& result) const = 0;
            virtual uint32_t GetResourceTypeCode() const = 0;
            virtual ResourceReport* GetResourceReport() const = 0;

            AtomicInt<int32_t> RefCount;
            ResourceLibBase* pLib;
        };

        struct FileTypeConstants {
            enum class FileFormatType {
                File_Unopened = 0x0,
                File_Unknown = 0x1,
                File_SWF = 0x2,
                File_GFX = 0x3,
                File_JPEG = 0xA,
                File_PNG = 0xB,
                File_GIF = 0xC,
                File_TGA = 0xD,
                File_DDS = 0xE,
                File_HDR = 0xF,
                File_BMP = 0x10,
                File_DIB = 0x11,
                File_PFM = 0x12,
                File_TIFF = 0x13,
                File_WAVE = 0x14,
                File_PVR = 0x15,
                File_ETC = 0x16,
                File_SIF = 0x17,
                File_GXT = 0x18,
                File_GTX = 0x19,
                File_GNF = 0x1A,
                File_KTX = 0x1B,
                File_NextAvail = 0x1C,
                File_DDSBC = 0xFFFD,
                File_MultiFormat = 0xFFFE,
                File_Original = 0xFFFF
            };
        };

        struct ExporterInfo {
            PAD(0x10); // 0x0
            const char* pSWFName; // 0x10
        };

        struct ExporterInfoImpl {
            ExporterInfo SI; // 0x0
        };

        struct MovieHeaderData {
            PAD(0x30); // 0x0
            ExporterInfoImpl mExporterInfo; // 0x30
        };

        class ResourceFileInfo :
            public RefCountBaseNTS<ResourceFileInfo, static_cast<int32_t>(StatBasicValues::Stat_Default_Mem)> {
        public:
            FileTypeConstants::FileFormatType Format;
            const ExporterInfo* pExporterInfo;
            String FileName;
        };

        class ImageFileInfo : public ResourceFileInfo {
            UInt16 TargetWidth;
            UInt16 TargetHeight;
            GFx::Resource::ResourceUse Use;
            String ExportName;
        };

        class ImageFileInfoKeyData :
            public RefCountBase<ImageFileInfoKeyData, static_cast<int32_t>(StatBasicValues::Stat_Default_Mem)> {
        public:
            PAD(0x18); // 0x10
            Ptr<ImageFileInfo> pFileInfo;
        };

        class MovieDef : public Resource, public StateBag {
        public:
            virtual uint32_t GetVersion() const = 0;
            virtual uint32_t GetLoadingFrame() const = 0;
            virtual float GetWidth() const = 0;
            virtual float GetHeight() const = 0;
            virtual uint32_t GetFrameCount() const = 0;
            virtual float GetFrameRate() const = 0;
            virtual Render::Rect<float>* GetFrameRect(Render::Rect<float>& result) = 0;
            virtual uint32_t GetSWFFlags() const = 0;
            virtual const char* GetFileURL() const = 0;
        };

        class State : RefCountBase<State, static_cast<int32_t>(StatBasicValues::Stat_Default_Mem)> {
        public:
            enum class StateType {
                State_None = 0x0,
                State_Translator = 0x1,
                State_Log = 0x2,
                State_ActionControl = 0x3,
                State_UserEventHandler = 0x4,
                State_FSCommandHandler = 0x5,
                State_ExternalInterface = 0x6,
                State_MultitouchInterface = 0x7,
                State_ExtensionContextInterface = 0x8,
                State_VirtualKeyboardInterface = 0x9,
                State_AccelerometerInterface = 0xA,
                State_GeolocationInterface = 0xB,
                State_FileOpener = 0xC,
                State_URLBuilder = 0xD,
                State_ImageCreator = 0xE,
                State_ImageFileHandlerRegistry = 0xF,
                State_ParseControl = 0x10,
                State_ProgressHandler = 0x11,
                State_ImportVisitor = 0x12,
                State_FontPackParams = 0x13,
                State_FontLib = 0x14,
                State_DefaultFontLibName = 0x15,
                State_FontProvider = 0x16,
                State_FontMap = 0x17,
                State_TaskManager = 0x18,
                State_Clipboard = 0x19,
                State_TextKeyMap = 0x1A,
                State_IMEManager = 0x1B,
                State_XMLSupport = 0x1C,
                State_ZlibSupport = 0x1D,
                State_FontCompactorParams = 0x1E,
                State_ImagePackerParams = 0x1F,
                State_Audio = 0x20,
                State_Video = 0x21,
                State_TestStream = 0x22,
                State_SharedObject = 0x23,
                State_SharedObject3 = 0x24,
                State_UrlNavigator = 0x25,
                State_LocSupport = 0x26,
                State_AS2Support = 0x27,
                State_AS3Support = 0x28
            };

            StateType SType;
        };

        class ASSupport : public State {};

        class Viewport : public Render::Viewport {
        public:
            float Scale;
            float AspectRatio;
        };

        class MovieImpl;

        class ASMovieRootBase :
            public RefCountBase<ASMovieRootBase, static_cast<int32_t>(StatMovieView::StatMV_Other_Mem)> {
        public:
            MovieImpl* pMovieImpl;
            Ptr<ASSupport> pASSupport;
            UByte AVMVersion;
        };

        class KeyboardState {
        public:
            struct IListener {
                virtual ~IListener() = 0;
            };
        };

        class CharacterDef : public Resource {
        public:
            enum class CharacterDefType {
                Unknown_0 = 0x0,
                Shape = 0x1,
                MovieData = 0x2,
                Sprite = 0x3,
                TextField = 0x4,
                StaticText = 0x5,
                Button = 0x6,
                Video = 0x7,
                Bitmap = 0x8,
                EmptySprite = 0x9
            };

            PAD(0x8); // 0x18
        };

        class TimelineDef : public CharacterDef {};

        enum StatMovieData {
            StatMD_Default = 0x100,
            StatMD_Mem = 0x101,
            StatMD_CharDefs_Mem = 0x102,
            StatMD_ShapeData_Mem = 0x103,
            StatMD_Tags_Mem = 0x104,
            StatMD_Fonts_Mem = 0x105,
            StatMD_Images_Mem = 0x106,
            StatMD_Sounds_Mem = 0x107,
            StatMD_ASBinaryData_Mem = 0x108,
            StatMD_Other_Mem = 0x109,
            StatMD_Time = 0x10A,
            StatMD_Load_Tks = 0x10B,
            StatMD_Bind_Tks = 0x10C
        };

        class MovieDataDef : public TimelineDef, public ResourceReport {
        public:
            class LoadTaskDataBase :
                public RefCountBase<LoadTaskDataBase, static_cast<int32_t>(StatMovieData::StatMD_Other_Mem)> {
            public:
                PAD(0x28); // 0x10
            };

            class LoadTaskData : public LoadTaskDataBase {
            public:
                PAD(0x18); // 0x38
                MovieHeaderData Header; // 0x50
            };

            PAD(0x18); // 0x28
            Ptr<LoadTaskData> pData; // 0x40
        };

        struct ResourceBinding;

        struct ResourceBindData {
            Ptr<Resource> pResource;
            ResourceBinding* pBinding;
        };

        struct ResourceBinding {
            PAD(0x8); // 0x0
            volatile uint32_t ResourceCount; // 0x8
            ResourceBindData* volatile pResources; // 0x10
            PAD(0x48); // 0x18
        };

        class MovieDefImpl : public MovieDef {
        public:
            struct ReleaseNotifier {
                virtual ~ReleaseNotifier() = 0;
            };

            class BindTaskData :
                public RefCountBase<BindTaskData, static_cast<int32_t>(StatBasicValues::Stat_Default_Mem)> {
            public:
                PAD(0x8); // 0x10
                Ptr<MovieDataDef> pDataDef; // 0x18
                PAD(0x10); // 0x20
                ResourceBinding ResourceBinding; // 0x30
            };

            virtual void MovieDefImpl_Unk13() = 0;
            virtual void MovieDefImpl_Unk14() = 0;
            virtual void MovieDefImpl_Unk15() = 0;
            virtual void MovieDefImpl_Unk16() = 0;
            virtual void MovieDefImpl_Unk17() = 0;
            virtual void MovieDefImpl_Unk18() = 0;
            virtual void MovieDefImpl_Unk19() = 0;
            virtual void MovieDefImpl_Unk20() = 0;
            virtual const ExporterInfo* GetExporterInfo() const = 0;

            PAD(0x50); // 0x20
            Ptr<BindTaskData> pBindData; // 0x70
        };

        template <typename T>
        struct LogBase {
            virtual ~LogBase() = 0;
        };

        class FontManager;
        struct EventId;
        class InteractiveObject;

        class DisplayObjectBase :
            public RefCountBaseWeakSupport<DisplayObjectBase, static_cast<int32_t>(StatMovieView::StatMV_MovieClip_Mem)>,
            public LogBase<DisplayObjectBase> {
        public:
            using Matrix = Render::Matrix2F;

            struct GeomDataType {
                int32_t X;
                int32_t Y;
                Double XScale;
                Double YScale;
                Double Rotation;
                Matrix OrigMatrix;
                Double Z;
                Double ZScale;
                Double XRotation;
                Double YRotation;
            };

            enum class TopMostResult {
                TopMost_Found = 0x1,
                TopMost_FoundNothing = 0x2,
                TopMost_Continue = 0x3
            };

            struct TopMostDescr;

            virtual void DisplayObjectBase_Unk1() = 0;
            virtual void DisplayObjectBase_Unk2() = 0;
            virtual void DisplayObjectBase_Unk3() = 0;
            virtual void DisplayObjectBase_Unk4() = 0;
            virtual void DisplayObjectBase_Unk5() = 0;
            virtual void DisplayObjectBase_Unk6() = 0;
            virtual void DisplayObjectBase_Unk7() = 0;
            virtual void DisplayObjectBase_Unk8() = 0;
            virtual void DisplayObjectBase_Unk9() = 0;
            virtual void DisplayObjectBase_Unk10() = 0;
            virtual void DisplayObjectBase_Unk11() = 0;
            virtual void DisplayObjectBase_Unk12() = 0;
            virtual void DisplayObjectBase_Unk13() = 0;
            virtual void DisplayObjectBase_Unk14() = 0;
            virtual void DisplayObjectBase_Unk15() = 0;
            virtual void DisplayObjectBase_Unk16() = 0;
            virtual void DisplayObjectBase_Unk17() = 0;
            virtual void DisplayObjectBase_Unk18() = 0;
            virtual void DisplayObjectBase_Unk19() = 0;
            virtual void DisplayObjectBase_Unk20() = 0;
            virtual void DisplayObjectBase_Unk21() = 0;
            virtual void DisplayObjectBase_Unk22() = 0;
            virtual void SetX(long double) = 0;
            virtual long double GetX() const = 0;
            virtual void SetY(long double) = 0;
            virtual long double GetY() const = 0;
            virtual void SetZ(long double) = 0;
            virtual long double GetZ() const = 0;
            virtual void SetXScale(long double) = 0;
            virtual long double GetXScale() const = 0;
            virtual void SetYScale(long double) = 0;
            virtual long double GetYScale() const = 0;
            virtual void SetZScale(long double) = 0;
            virtual long double GetZScale() const = 0;
            virtual void SetRotation(long double) = 0;
            virtual long double GetRotation() const = 0;
            virtual void SetXRotation(long double) = 0;
            virtual long double GetXRotation() const = 0;
            virtual void SetYRotation(long double) = 0;
            virtual long double GetYRotation() const = 0;
            virtual void DisplayObjectBase_Unk41() = 0;
            virtual void DisplayObjectBase_Unk42() = 0;
            virtual void DisplayObjectBase_Unk43() = 0;
            virtual void DisplayObjectBase_Unk44() = 0;
            virtual void DisplayObjectBase_Unk45() = 0;
            virtual void DisplayObjectBase_Unk46() = 0;
            virtual void SetWidth(Scaleform::GFx::Double width) = 0;
            virtual Scaleform::GFx::Double GetWidth() const = 0;
            virtual void SetHeight(Scaleform::GFx::Double height) = 0;
            virtual Scaleform::GFx::Double GetHeight() const = 0;
            virtual void DisplayObjectBase_Unk51() = 0;
            virtual void DisplayObjectBase_Unk52() = 0;
            virtual void DisplayObjectBase_Unk53() = 0;
            virtual void DisplayObjectBase_Unk54() = 0;
            virtual void DisplayObjectBase_Unk55() = 0;
            virtual void DisplayObjectBase_Unk56() = 0;
            virtual void DisplayObjectBase_Unk57() = 0;
            virtual void SetFilters(const Render::FilterSet* filters) = 0;
            virtual const Render::FilterSet* GetFilters() const = 0;
            virtual void SetVisible(bool) = 0;
            virtual bool GetVisible() const = 0;
            virtual void DisplayObjectBase_Unk62() = 0;
            virtual void DisplayObjectBase_Unk63() = 0;
            virtual void GetWorldMatrix(Matrix* pmat) const = 0;
            virtual Render::Rect<float>* GetBounds(
                Render::Rect<float>* result,
                const Render::Matrix2x4<float>*
            ) const = 0;
            virtual void DisplayObjectBase_Unk66() = 0;
            virtual bool PointTestLocal(const Render::PointF& pt, UInt8 hitTestMask)const = 0;
            virtual void DisplayObjectBase_Unk68() = 0;
            virtual void DisplayObjectBase_Unk69() = 0;
            virtual CharacterDef* GetCharacterDef() const = 0;
            virtual MovieDefImpl* GetResourceMovieDef() const = 0;
            virtual void DisplayObjectBase_Unk72() = 0;
            virtual void DisplayObjectBase_Unk73() = 0;
            virtual void DisplayObjectBase_Unk74() = 0;
            virtual void DisplayObjectBase_Unk75() = 0;
            virtual void DisplayObjectBase_Unk76() = 0;
            virtual void DisplayObjectBase_Unk77() = 0;
            virtual void DisplayObjectBase_Unk78() = 0;
            virtual void DisplayObjectBase_Unk79() = 0;
            virtual void DisplayObjectBase_Unk80() = 0;
            virtual void DisplayObjectBase_Unk81() = 0;
            virtual void DisplayObjectBase_Unk82() = 0;
            virtual void DisplayObjectBase_Unk83() = 0;
            virtual void DisplayObjectBase_Unk84() = 0;
            virtual void DisplayObjectBase_Unk85() = 0;
            virtual CharacterDef::CharacterDefType GetType() const = 0;

            PAD(0xC); // 0x20
            int32_t Depth; // 0x2C
            uint32_t CreateFrame; // 0x30
            PAD(0x4); // 0x34

            union {
                InteractiveObject* pParent;
                DisplayObjectBase* pParentChar;
            }; // 0x38

            PAD(0x28); // 0x40
            UInt16 ClipDepth; // 0x68
            UInt16 Flags; // 0x6A
            UInt8 BlendMode; // 0x6C
        };

        class DisplayObject : public DisplayObjectBase {
        public:
            PAD(0x20); // 0x70
        };

        class InteractiveObject : public DisplayObject {
        public:
            PAD(0x48); // 0x90
        };

        struct DisplayList {
            struct DisplayEntry {
                DisplayObjectBase* pCharacter;
                uint32_t TreeIndex;
                uint32_t MaskTreeIndex;
            };

            struct DepthToIndexContainer;

            ArrayLH<
                DisplayEntry,
                static_cast<int32_t>(StatBasicValues::Stat_Default_Mem),
                ArrayDefaultPolicy
            > DisplayObjectArray;
            DepthToIndexContainer* DepthToIndexMap;
            DisplayObject* pCachedChar;
            UInt16 ModId;
            UInt8 Flags;
        };

        class MovieDefRootNode;

        class DisplayObjContainer : public InteractiveObject {
        public:
            DisplayObjectBase* GetChildAt(uint32_t index) const {
                if (index < mDisplayList.DisplayObjectArray.Data.Size) {
                    return mDisplayList.DisplayObjectArray.Data.Data[index].pCharacter;
                }

                return nullptr;
            }

            DisplayList mDisplayList;
            MovieDefRootNode* pRootNode;
        };

        class ASStringManager;

        struct ASStringNode {
            const char* pData;
            ASStringManager* pManager;

            union {
                ASStringNode* pLower;
                ASStringNode* pNextAlloc;
            };

            UInt32 RefCount;
            UInt32 HashFlags;
            uint32_t Size;
            uint32_t LastLength;
            uint32_t LastIndexAccessed;
            const char* LastBufferPosAccessed;
        };

        struct ASStringNodeHolder {
            ASStringNode* pNode;
        };

        class ASConstString : public ASStringNodeHolder {};

        class ASString : public ASConstString {};

        class ASStringManager :
            public RefCountBase<ASStringManager, static_cast<int32_t>(StatMovieView::StatMV_ASString_Mem)> {
        public:
            PAD(0x38); // 0x10
            ASStringNode EmptyStringNode; // 0x48
        };

        struct AvmDisplayObjBase {
            virtual ~AvmDisplayObjBase() = 0;
        };

        class ShapeBaseCharacterDef : public CharacterDef {
        public:
            Ptr<Render::ShapeMeshProvider> pShapeMeshProvider;
        };

        class ShapeDataBase : public Render::ShapeDataInterface {
        public:
            const UByte* Paths;
            UByte Flags;
        };

        class ConstShapeWithStyles : public ShapeDataBase {
        public:
            bool SetFillStyleColor(uint32_t p_Index, uint32_t p_Color) {
                if (!Styles || p_Index == 0 || p_Index > FillStylesNum) {
                    return false;
                }

                auto* s_Style = reinterpret_cast<Render::FillStyleType*>(
                    Styles + (p_Index - 1) * sizeof(Render::FillStyleType)
                    );

                if (s_Style->pFill.pObject) {
                    return false;
                }

                s_Style->Color = p_Color;

                return true;
            }

            UByte* Styles;
            uint32_t FillStylesNum;
            uint32_t StrokeStylesNum;
            Render::RectF Bound;
            Render::RectF RectBound;
        };

        class ImageResource : public Resource {
        public:
            Render::ImageBase* pImage; // 0x18
            PAD(0x30); // 0x20
            ResourceKey Key; // 0x50
            PAD(0x8); // 0x60
        };

        class Value : public ListNode<Value> {
        public:
            struct ObjectInterface {
                virtual ~ObjectInterface() = 0;

                MovieImpl* pMovieRoot;
                List<Value, Value, ListNode<Value>> ExternalObjRefs;
            };

            enum class ValueType {
                VT_Undefined = 0x0,
                VT_Null = 0x1,
                VT_Boolean = 0x2,
                VT_Int = 0x3,
                VT_UInt = 0x4,
                VT_Number = 0x5,
                VT_String = 0x6,
                VT_StringW = 0x7,
                VT_Object = 0x8,
                VT_Array = 0x9,
                VT_DisplayObject = 0xA,
                VT_Closure = 0xB,
                VT_ConvertBoolean = 0x82,
                VT_ConvertInt = 0x83,
                VT_ConvertUInt = 0x84,
                VT_ConvertNumber = 0x85,
                VT_ConvertString = 0x86,
                VT_ConvertStringW = 0x87
            };

            union ValueUnion {
                SInt32 IValue;
                UInt32 UIValue;
                double NValue;
                bool BValue;
                const char* pString;
                const char** pStringManaged;
                const char16_t* pStringW;
                void* pData;
            };

            ObjectInterface* pObjectInterface;
            ValueType Type;
            ValueUnion mValue;
            UPInt DataAux;
        };

        namespace AS3 {
            class FlashUI {
            public:
                enum class OutputMessageType {
                    Output_Message = 0,
                    Output_Error = 1,
                    Output_Warning = 2,
                    Output_Action = 3
                };
            };

            class Stage : public DisplayObjContainer {
                Ptr<DisplayObjContainer> pRoot;
                Ptr<InteractiveObject> FrameCounterObj;
                ASString CurrentStageOrientation;
                uint32_t MouseCursorEventCnt;
            };

            class MovieRoot :
                public ASMovieRootBase,
                public FlashUI,
                public KeyboardState::IListener,
                public MovieDefImpl::ReleaseNotifier {
            public:
                PAD(0x178); // 0x38
                Ptr<Stage> pStage; // 0x1B0
            };

            class AvmDisplayObj : public AvmDisplayObjBase {
                PAD(0x30); // 0x8
            };

            class ShapeObject : public DisplayObject, public AvmDisplayObj {
            public:
                Ptr<ShapeBaseCharacterDef> pDef;
            };

            class AvmBitmap : public DisplayObject, public AvmDisplayObj {
            public:
                Ptr<MovieDefImpl> pDefImpl;
                Ptr<ImageResource> pImage;
            };
        }

        class Movie :
            public RefCountBase<Movie, static_cast<int32_t>(StatMovieView::StatMV_Other_Mem)>,
            public StateBag {
        public:
            virtual MovieDef* GetMovieDef() = 0;

            Ptr<ASMovieRootBase> pASMovieRoot;
        };

        class MovieImpl : public Movie {
        public:
            using Matrix = Render::Matrix2F;

            PAD(0x88); // 0x20
            Viewport mViewport; // 0xA8
            PAD(0x24); // 0xDC
            Render::RectF VisibleFrameRect; // 0x100
            PAD(0x10); // 0x110
            Matrix ViewportMatrix; // 0x120
        };

        class TextFieldDef : public CharacterDef {
        public:
            enum class alignment {
                ALIGN_LEFT = 0x0,
                ALIGN_RIGHT = 0x1,
                ALIGN_CENTER = 0x2,
                ALIGN_JUSTIFY = 0x3,
            };

            PAD(0x18); // 0x20
            StringLH FontClass;
            Render::RectF TextRect;
            float TextHeight;
            Render::Color ColorV;
            int32_t MaxLength;
            float LeftMargin;
            float RightMargin;
            float Indent;
            float Leading;
            StringLH DefaultText;
            StringLH VariableName;
            UInt16 Flags;
            alignment Alignment;
        };

        class TextField : public InteractiveObject {
        public:
            enum {
                Flags_AutoSize = 0x1,
                Flags_Html = 0x2,
                Flags_Password = 0x4,
                Flags_NoTranslate = 0x8,
                Flags_CondenseWhite = 0x10,
                Flags_HandCursor = 0x20,
                Flags_NextFrame = 0x40,
                Flags_MouseWheelEnabled = 0x80,
                Flags_UseRichClipboard = 0x100,
                Flags_AlwaysShowSelection = 0x200,
                Flags_NoAutoSelection = 0x400,
                Flags_IMEDisabled = 0x800,
                Flags_OriginalIsHtml = 0x1000,
                Flags_NeedUpdateGeomData = 0x2000,
                Flags_ForceOneTimeAdvance = 0x4000,
                Flags_ForceAdvance = 0x8000,
                Flags_NeedUpdateLayout = 0x10000
            };

            struct ShadowParams {
                Render::Color ShadowColor;
                GFx::ASString ShadowStyleStr;
                ArrayLH<
                    Render::Point<float>,
                    static_cast<int32_t>(StatBasicValues::Stat_Default_Mem),
                    ArrayDefaultPolicy
                > ShadowOffsets;
                ArrayLH<
                    Render::Point<float>,
                    static_cast<int32_t>(StatBasicValues::Stat_Default_Mem),
                    ArrayDefaultPolicy
                > TextOffsets;
            };

            Ptr<TextFieldDef> pDef; // 0xD8
            Ptr<Render::Text::DocView> pDocument; // 0xE0
            PAD(0x10); // 0xE8
            TextFieldDef::alignment Alignment; // 0xF8
            PAD(0x1C); // 0xFC
            ShadowParams* pShadow; // 0x118
        };

        class FontMap : public State {
        public:
            enum class MapFontFlags {
                MFF_Original = 0x10,
                MFF_NoAutoFit = 0x20,
                MFF_Normal = 0x0,
                MFF_Italic = 0x1,
                MFF_Bold = 0x2,
                MFF_BoldItalic = 0x3,
                MFF_FauxItalic = 0x4,
                MFF_FauxBold = 0x8,
                MFF_FauxBoldItalic = 0xC
            };

            struct MapEntry {
                String Name; // 0x0
                float ScaleFactor; // 0x8
                MapFontFlags Flags; // 0xC
                uint32_t Unknown; // 0x10
            };
        };

        class FontManagerStates :
            public RefCountBaseNTS<FontManagerStates, static_cast<int>(GFx::StatMovieView::StatMV_Other_Mem)>,
            public GFx::StateBag {
        public:
            PAD(0x8); // 0x18
            Ptr<FontMap> pFontMap; // 0x20
        };

        class FontManager : public Render::Text::FontManagerBase {
        public:
            PAD(0x30); // 0x10
            FontManagerStates* pState; // 0x40
        };

        namespace Text {
            class EditorKit : public Render::Text::EditorKitBase {
            public:
                PAD(0x90); // 0x10
                Scaleform::UInt16 Flags; // 0xA0
            };
        }
    }
}