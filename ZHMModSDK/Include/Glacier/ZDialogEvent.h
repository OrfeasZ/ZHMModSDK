#pragma once

#include "ZResource.h"
#include "ZSpatialEntity.h"

#include <Util/StringUtils.h>

class ZDialogEventItemTypedIndex {
public:
    constexpr ZDialogEventItemTypedIndex() = default;

    constexpr ZDialogEventItemTypedIndex(EDialogEventItemType p_Type, uint16_t p_ArrayIndex)
        : m_nTypedIndex(static_cast<uint16_t>(((static_cast<uint8_t>(p_Type) & 0xF) << 12) | (p_ArrayIndex & 0xFFF))) {
    }

    uint16_t GetArrayIndex() const {
        return m_nTypedIndex & 0x0FFF;
    }

    EDialogEventItemType GetType() const {
        return static_cast<EDialogEventItemType>((m_nTypedIndex & 0xF000) >> 12);
    }

    bool IsValid() const {
        return m_nTypedIndex != 0xFFFF;
    }

    uint16_t m_nTypedIndex = 0xFFFF;

    static const ZDialogEventItemTypedIndex INVALID;
};

inline constexpr ZDialogEventItemTypedIndex ZDialogEventItemTypedIndex::INVALID{};

static_assert(sizeof(ZDialogEventItemTypedIndex) == 0x2);

class ZDialogEventContainerItem {
public:
    struct SChildInfo {
        ZDialogEventItemTypedIndex globalTypedIndex;
        TArray<uint32_t> customData;
    };

    EDialogEventItemType m_Type;
    uint32_t m_CustomDataA;
    uint32_t m_CustomDataB;
    TArray<SChildInfo> m_Children;
};

class ZDialogEventWavFileItem {
public:
    ZString m_sSubtitle;                // 0x00
    ZRuntimeResourceID m_ridWav;        // 0x10
    ZRuntimeResourceID m_ridFaceFX;     // 0x18
    uint32_t m_nSoundTagHash;           // 0x20
    uint32_t m_nWavNameLowercaseHash;   // 0x24
    float32 m_fPreDelaySeconds;         // 0x28
    bool m_bIsInActiveLocale : 1;       // 0x2C
};

class ZCommonAudioEventData {
public:
    float m_fMaxAttenuationDistance; // 0x0
};

static_assert(sizeof(ZCommonAudioEventData) == 0x4);

class ZDialogSoundTemplateListData {
public:
    TArray<uint32_t> m_Hashes;                // 0x00
    TArray<ZResourcePtr> m_SoundTemplates;    // 0x18
};

static_assert(sizeof(ZDialogSoundTemplateListData) == 0x30);

class ZDialogCascadingLanguageDependenciesData {
public:
    TArray<uint32_t> m_ParentLanguageIndices; // 0x0
};

static_assert(sizeof(ZDialogCascadingLanguageDependenciesData) == 0x18);

class ZDialogEventData : public ZCommonAudioEventData {
public:
    ZDialogEventWavFileItem* GetWavFileItem(ZDialogEventItemTypedIndex p_Index) {
        return &m_WavFileItems[p_Index.GetArrayIndex()];
    }

    const ZDialogEventWavFileItem* GetWavFileItem(ZDialogEventItemTypedIndex p_Index) const {
        return &m_WavFileItems[p_Index.GetArrayIndex()];
    }

    ZDialogEventItemTypedIndex GetIndexOfWavFileItemForLabel(const ZString& p_Label) const {
        const auto s_LowercaseLabel = Util::StringUtils::ToLowerCase(p_Label.c_str());
        const uint32_t s_Hash = Hash::Crc32(s_LowercaseLabel.c_str(), s_LowercaseLabel.size());

        for (uint32_t i = 0; i < m_WavFileItems.size(); ++i) {
            if (m_WavFileItems[i].m_nWavNameLowercaseHash == s_Hash) {
                return ZDialogEventItemTypedIndex(EDialogEventItemType::eDEIT_WavFile, i);
            }
        }

        return ZDialogEventItemTypedIndex::INVALID;
    }

    TArray<ZDialogEventContainerItem> m_ContainerItems; // 0x8
    TArray<ZDialogEventWavFileItem> m_WavFileItems; // 0x20
    ZDialogEventItemTypedIndex m_RootTreeItem; // 0x38
    TResourcePtr<ZDialogSoundTemplateListData> m_SoundTemplateList; // 0x3C
    TResourcePtr<ZDialogCascadingLanguageDependenciesData> m_LanguageDependencies; // 0x44
};

static_assert(sizeof(ZDialogEventData) == 0x50);

class ZAudioEventEntityBase {
public:
    virtual ~ZAudioEventEntityBase() = default;

    PAD(0x80); // 0x8
};

static_assert(sizeof(ZAudioEventEntityBase) == 0x88);

class ISubtitledPlayer {
public:
    virtual ~ISubtitledPlayer() = 0;
};

class ZDialogConditionTarget : public IComponentInterface {};

static_assert(sizeof(ZDialogConditionTarget) == 0x8);

struct ZPlayingSoundPtr {
    bool operator==(const ZPlayingSoundPtr& p_Other) const = default;

    uint32_t m_nHandle;
};

static_assert(sizeof(ZPlayingSoundPtr) == 0x4);

class ZDialogEventEntity :
    public ZAudioEventEntityBase,
    public ISubtitledPlayer,
    public ZDialogConditionTarget {
public:
    PAD(0x8); // 0x98
    TResourcePtr<ZDialogEventData> m_pEventResource; // 0xA0
    TEntityRef<ZSpatialEntity> m_pOverrideSubtitleSpeakerIndicatorPosition; // 0xA8
    ESubtitleSpeakerIndicatorType m_eSubtitleSpeakerIndicatorType; // 0xB8
    bool m_bEventEndedOnStop; // 0xB9
    PAD(0xE); // 0xBA
    ZPlayingSoundPtr m_PlayingSound; // 0xC8
};

class IAudioObserver {
    virtual void IAudioObserver_Unk0() = 0;
};

class ZDialogEventPlayer :
    public IAudioObserver,
    public ISubtitledPlayer {
public:
    PAD(0x5C); // 0x10
    ZPlayingSoundPtr m_PlayingSound;                // 0x6C
    TResourcePtr<ZDialogEventData> m_pEventResource; // 0x70
    ZDialogEventData* m_pEventData;                 // 0x78
};

using AudioEmitterID = uintptr_t;
using AudioUniqueID = uint32_t;
using AudioPlayingID = uint32_t;

struct SAudioEventData {
    AudioEmitterID m_EmitterID; // 0x0
    AudioUniqueID m_EventID;    // 0x8
    AudioPlayingID m_PlayingID; // 0xC
};

static_assert(sizeof(SAudioEventData) == 0x10);

struct SAudioMarkerData : SAudioEventData {
    uint32_t m_nId; // 0x10
    uint32_t m_nPos; // 0x14
    const char* m_pLabel; // 0x18
    uint32_t m_nLabelLength; // 0x20
};

static_assert(sizeof(SAudioMarkerData) == 0x28);
