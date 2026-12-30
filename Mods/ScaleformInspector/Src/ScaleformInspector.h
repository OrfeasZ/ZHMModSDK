#pragma once

#include <unordered_map>
#include <unordered_set>

#include "IPluginInterface.h"

#include <Glacier/ZUIControlsManager.h>
#include <Glacier/ZLocalization.h>
#include <Glacier/ZDialogEvent.h>
#include <Glacier/ZVideoPageControllerEntity.h>

class ScaleformInspector : public IPluginInterface {
public:
    void Init() override;
    void OnDrawMenu() override;
    void OnDrawUI(bool p_HasFocus) override;

private:
    struct HitTestCandidate {
        Scaleform::GFx::MovieImpl* m_pMovie;
        Scaleform::GFx::DisplayObjectBase* m_pObject;
    };

    struct TextListEntry {
        TResourcePtr<ZTextListData> m_Resource;
        std::vector<int32_t> m_Hashes;
    };

    struct LocalizationMatch {
        std::string m_LocalizationKey;
        ZRuntimeResourceID m_LocalizedTextListRuntimeResourceID;
    };

    struct SubtitleMatch {
        bool operator==(const SubtitleMatch& p_Other) const = default;

        ZRuntimeResourceID m_DialogEventRuntimeResourceID;
        ZRuntimeResourceID m_WavRuntimeResourceID;
        ZRuntimeResourceID m_FaceFXRuntimeResourceID;
    };

    struct VideoSubtitleMatch {
        ZRuntimeResourceID m_RuntimeLocalizedVideoRuntimeResourceID;
        ZRuntimeResourceID m_VideoRuntimeResourceID;
    };

    struct TextFieldInfo {
        std::string m_Text;
        std::vector<LocalizationMatch> m_LocalizationMatches;
        std::optional<SubtitleMatch> m_SubtitleMatch;
        std::optional<VideoSubtitleMatch> m_VideoSubtitleMatch;
    };

    struct DialogPlaybackInfo {
        ZPlayingSoundPtr m_PlayingSound;
        ZRuntimeResourceID m_WavRuntimeResourceID;
        ZRuntimeResourceID m_FaceFXRuntimeResourceID;
    };

    enum class TextFormatProperty {
        None,
        FontSize,
        Color,
        Bold,
        Italic,
        Underline
    };

    struct PendingTextFormatUpdate {
        enum class Property {
            None,
            FontSize,
            Color,
            LetterSpacing,
            Bold,
            Italic,
            Underline,
            Kerning
        };

        bool HasUpdate() const {
            return m_Property != Property::None;
        }

        Property m_Property = Property::None;

        Scaleform::Render::Text::Paragraph* m_Paragraph = nullptr;

        Scaleform::UPInt m_StartPos = 0;
        Scaleform::UPInt m_EndPos = 0;

        uint16_t m_FontSize = 0;
        uint32_t m_Color = 0;
        float m_LetterSpacing = 0.f;
        bool m_Enabled = false;
    };

    struct PendingParagraphFormatUpdate {
        bool m_HasUpdate = false;

        Scaleform::Render::Text::ParagraphFormat m_Format{};

        Scaleform::UPInt m_StartPos = 0;
        Scaleform::UPInt m_EndPos = 0;
    };

    void RenderDisplayObjectTree(
        Scaleform::GFx::MovieImpl* p_Movie,
        Scaleform::GFx::DisplayObjContainer* p_Container,
        bool& p_SelectedObjectFound
    );

    void RenderMovie(const ZScaleformMovie& p_ScaleformMovie, bool& p_IsSelectedObjectFound);
    void RenderSelectedObjectProperties();

    static void RenderDisplayObjectHighlight(
        Scaleform::GFx::MovieImpl* p_Movie,
        Scaleform::GFx::DisplayObjectBase* p_Object,
        bool p_IsSelected
    );

    static void RenderShapeProperties(Scaleform::GFx::AS3::ShapeObject* p_ShapeObject);
    static void RenderShapeImageResources(
        Scaleform::GFx::AS3::ShapeObject* p_ShapeObject,
        Scaleform::GFx::ConstShapeWithStyles* p_ShapeData
    );
    static void RenderShapeFillColors(Scaleform::GFx::ConstShapeWithStyles* p_ShapeData);

    void UpdateSelectedTextFieldLocalization(
        Scaleform::GFx::TextField* p_TextField,
        ZUIControlEntity* p_UIControlEntity
    );
    void FindLOCRTextMatches();
    void UpdateDLGESubtitleMatch();
    void UpdateRTLVSubtitleMatch();
    static ZVideoPageControllerEntity* FindVideoPageControllerEntity();
    static TResourcePtr<ZDialogEventData> GetCurrentDialogResource();
    void RenderTextFieldLocalization();
    void RenderLOCRMatches();
    void RenderDLGEMatch();
    void RenderRTLVMatch();
    void RenderTextFieldProperties(Scaleform::GFx::TextField* p_TextField);
    static bool RenderTextFormatProperties(
        Scaleform::Render::Text::TextFormat* p_Format,
        Scaleform::GFx::FontManager* p_FontManager,
        Scaleform::GFx::TextField* p_TextField,
        Scaleform::Render::Text::StyledText* p_StyledText,
        Scaleform::Render::Text::Paragraph* p_Paragraph,
        Scaleform::UPInt p_StartPos,
        Scaleform::UPInt p_EndPos,
        PendingTextFormatUpdate& p_PendingUpdate
    );
    static bool RenderParagraphFormatProperties(
        const Scaleform::Render::Text::ParagraphFormat* p_Format,
        Scaleform::UPInt p_StartPos,
        Scaleform::UPInt p_EndPos,
        PendingParagraphFormatUpdate& p_PendingUpdate
    );
    void RenderTextRangeSelector(
        Scaleform::Render::Text::Paragraph* p_Paragraph,
        Scaleform::UPInt p_ParagraphLength,
        Scaleform::UPInt& p_StartPos,
        Scaleform::UPInt& p_EndPos
    );

    template <typename T>
    static void ApplyTextFormat(
        Scaleform::GFx::TextField* p_TextField,
        Scaleform::Render::Text::Paragraph* p_Paragraph,
        Scaleform::UPInt p_StartPos,
        Scaleform::UPInt p_EndPos,
        T&& p_Update
    );
    static void ApplyPendingTextFormatUpdate(Scaleform::GFx::TextField* p_TextField, const PendingTextFormatUpdate& p_Update);

    static Scaleform::Render::Text::TextFormat* GetTextFormatAtPosition(
        Scaleform::Render::Text::Paragraph* p_Paragraph,
        Scaleform::UPInt p_Position
    );

    static void SetBackground(Scaleform::GFx::TextField* p_TextField, bool p_Enabled);
    static void SetBackgroundColor(Scaleform::GFx::TextField* p_TextField, uint32_t p_RGB);
    static void SetBackgroundColor(Scaleform::GFx::TextField* p_TextField, const Scaleform::Render::Color* p_Color);

    static void SetBorder(Scaleform::GFx::TextField* p_TextField, bool p_Enabled);
    static void SetBorderColor(Scaleform::GFx::TextField* p_TextField, uint32_t p_RGB);
    static void SetBorderColor(Scaleform::GFx::TextField* p_TextField, const Scaleform::Render::Color* p_Color);

    static bool GetDropShadow(
        Scaleform::GFx::TextField* p_TextField,
        float& p_Distance,
        float& p_Angle,
        float& p_BlurX,
        float& p_BlurY,
        float& p_Strength,
        uint32_t& p_Color
    );
    static bool SetDropShadow(
        Scaleform::GFx::TextField* p_TextField,
        float p_Distance,
        float p_Angle,
        float p_BlurX,
        float p_BlurY,
        float p_Strength,
        uint32_t p_Color
    );
    static bool ClearDropShadow(Scaleform::GFx::TextField* p_TextField);

    static bool IsSelectable(Scaleform::GFx::TextField* p_TextField);

    static bool IsDisplayObjectInTree(
        Scaleform::GFx::DisplayObjContainer* p_Container,
        const Scaleform::GFx::DisplayObjectBase* p_Object
    );

    static bool HitTestDisplayObject(
        Scaleform::GFx::MovieImpl* p_Movie,
        Scaleform::GFx::DisplayObjectBase* p_Object,
        const ImVec2& p_MousePosition
    );
    void CollectHoveredDisplayObjects(
        Scaleform::GFx::MovieImpl* p_Movie,
        Scaleform::GFx::DisplayObjContainer* p_Container,
        const ImVec2& p_MousePosition
    );
    void UpdateMouseHover();

    static ZUIControlEntity* FindOwningUIControlEntity(Scaleform::GFx::DisplayObjectBase* p_DisplayObject);
    static ZUIControlEntity* FindUIControlEntity(Scaleform::GFx::DisplayObjectBase* p_DisplayObject);
    static void VisitAllUIControls(const std::function<void(ZUIControlEntity*)>& p_Visitor);
    static void VisitUIControl(
        ZUIControlEntity* p_Control,
        const std::function<void(ZUIControlEntity*)>& p_Visitor,
        std::unordered_set<ZUIControlEntity*>& p_Visited
    );
    static Scaleform::GFx::DisplayObjectBase* ResolveDisplayObject(const Scaleform::GFx::Value& p_Value);

    void CacheDialogPlaybackInfo(
        ISubtitledPlayer* p_Player,
        ZDialogEventData* p_EventData,
        const ZPlayingSoundPtr& p_PlayingSound,
        const SAudioMarkerData& p_MarkerData
    );

    DECLARE_PLUGIN_DETOUR(
        ScaleformInspector,
        bool, OnLoadScene,
        ZEntitySceneContext*,
        SSceneInitParameters& parameters
    );

    DECLARE_PLUGIN_DETOUR(ScaleformInspector, void, OnClearScene, ZEntitySceneContext* th, bool p_FullyUnloadScene);

    DECLARE_PLUGIN_DETOUR(ScaleformInspector, void, ZLevelManager_StartGame, ZLevelManager* th);

    DECLARE_PLUGIN_DETOUR(
        ScaleformInspector,
        void,
        ZDialogEventEntity_OnWavFilenameMarker,
        ZDialogEventEntity* th,
        const SAudioMarkerData& data
    );

    DECLARE_PLUGIN_DETOUR(
        ScaleformInspector,
        void,
        ZDialogEventPlayer_OnMarker,
        ZDialogEventPlayer* th,
        const SAudioMarkerData& data
    );

    bool m_ShowScaleformInspectorWindow = false;

    std::atomic_bool m_IsSceneLoading = false;

    Scaleform::GFx::DisplayObjectBase* m_SelectedObject = nullptr;
    Scaleform::GFx::DisplayObjectBase* m_HoveredObject = nullptr;
    Scaleform::GFx::MovieImpl* m_HoveredMovie = nullptr;
    Scaleform::GFx::MovieImpl* m_SelectedMovie = nullptr;

    bool m_ScrollToSelectedObject = false;

    bool m_InspectWithMouse = false;

    std::vector<HitTestCandidate> m_HitTestCandidates;
    size_t m_HitTestIndex = 0;
    ImVec2 m_LastHitTestPosition{};
    ImVec2 m_PreviousHitTestMousePosition{};

    bool m_UseCustomTextRange = false;
    int m_TextRangeStart = 0;
    int m_TextRangeEnd = 0;
    Scaleform::Render::Text::Paragraph* m_RangeParagraph = nullptr;

    TextFieldInfo m_SelectedTextFieldInfo;
    Scaleform::GFx::DisplayObjectBase* m_LastLocalizationObject = nullptr;

    Scaleform::GFx::TextField* m_PreviousTextField = nullptr;
    bool m_HasShadow = false;

    std::unordered_map<uint32_t, std::string> m_LocalizationKeys;

    std::unordered_map<ISubtitledPlayer*, DialogPlaybackInfo> m_DialogPlaybackInfo;
};

DECLARE_ZHM_PLUGIN(ScaleformInspector)
