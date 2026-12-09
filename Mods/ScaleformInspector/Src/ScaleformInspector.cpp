#include "ScaleformInspector.h"

#include <unordered_set>
#include <numbers>

#include "IconsMaterialDesign.h"

#include <Glacier/ZScaleform.h>
#include <Glacier/ZGameUIManager.h>
#include <Glacier/ZSubtitleManager.h>

#include <Functions.h>

namespace GFx = Scaleform::GFx;
namespace Render = Scaleform::Render;
namespace Text = Scaleform::Render::Text;

namespace UI {
    std::string GetResourceIDDisplayString(const ZRuntimeResourceID& p_RuntimeResourceID) {
        ZString s_ResourceID;

        if (SDK()->GetResourceID(p_RuntimeResourceID, s_ResourceID)) {
            return s_ResourceID.c_str();
        }

        return fmt::format("{:016X}", p_RuntimeResourceID.GetID());
    }

    void CopyButton(const char* p_ID, const char* p_Text, const char* p_Tooltip = "Copy to clipboard") {
        ImGui::SameLine();
        ImGui::PushID(p_ID);

        if (ImGui::SmallButton(ICON_MD_CONTENT_COPY)) {
            ImGui::SetClipboardText(p_Text);
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", p_Tooltip);
        }

        ImGui::PopID();
    }
}

void ScaleformInspector::Init() {
    Hooks::ZEntitySceneContext_LoadScene->AddDetour(this, &ScaleformInspector::OnLoadScene);
    Hooks::ZEntitySceneContext_ClearScene->AddDetour(this, &ScaleformInspector::OnClearScene);
    Hooks::ZLevelManager_StartGame->AddDetour(this, &ScaleformInspector::ZLevelManager_StartGame);

    Hooks::ZDialogEventPlayer_OnMarker->AddDetour(this, &ScaleformInspector::ZDialogEventPlayer_OnMarker);
    Hooks::ZDialogEventEntity_OnWavFilenameMarker->AddDetour(
        this,
        &ScaleformInspector::ZDialogEventEntity_OnWavFilenameMarker
    );
}

void ScaleformInspector::OnDrawMenu() {
    if (ImGui::Button(ICON_MD_SELECT_ALL " SCALEFORM INSPECTOR")) {
        m_ShowScaleformInspectorWindow = !m_ShowScaleformInspectorWindow;
    }
}

void ScaleformInspector::OnDrawUI(bool p_HasFocus) {
    if (!Globals::ScaleformGFxManager) {
        return;
    }

    if (!p_HasFocus || !m_ShowScaleformInspectorWindow) {
        return;
    }

    ImGui::PushFont(SDK()->GetImGuiBlackFont());
    const auto s_IsWindowExpanded = ImGui::Begin("Scaleform inspector", &m_ShowScaleformInspectorWindow);
    ImGui::PushFont(SDK()->GetImGuiRegularFont());

    if (!s_IsWindowExpanded) {
        ImGui::PopFont();
        ImGui::End();
        ImGui::PopFont();
        return;
    }

    if (m_SelectedObject &&
        ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
        ImGui::IsKeyPressed(ImGuiKey_Escape) &&
        !ImGui::IsAnyItemActive()) {
        m_SelectedObject = nullptr;
        m_SelectedMovie = nullptr;
    }

    ImGui::Checkbox("Inspect with mouse", &m_InspectWithMouse);

    const bool s_HasHoveredObject = m_InspectWithMouse && !m_HitTestCandidates.empty();

    ImGui::BeginDisabled(!s_HasHoveredObject);
    ImGui::Text(
        "Hovered object: %zu / %zu",
        s_HasHoveredObject ? m_HitTestIndex + 1 : 0,
        s_HasHoveredObject ? m_HitTestCandidates.size() : 0
    );
    ImGui::EndDisabled();

    ImGui::TextDisabled("Ctrl + mouse wheel to cycle");

    ImGui::Separator();

    if (m_IsSceneLoading.load()) {
        ImGui::PopFont();
        ImGui::End();
        ImGui::PopFont();
        return;
    }

    bool s_IsSelectedObjectFound = false;

    const float s_Width = ImGui::GetContentRegionAvail().x;

    if (ImGui::BeginChild(
        "DisplayObjectTree",
        ImVec2(s_Width * 0.5f, 0),
        ImGuiChildFlags_Borders,
        ImGuiWindowFlags_HorizontalScrollbar)) {
        Globals::ScaleformValueMutex->Lock();

        for (const auto& s_PlayingMovie : Globals::ScaleformGFxManager->m_aPlayingMovies) {
            RenderMovie(s_PlayingMovie.m_pMovie, s_IsSelectedObjectFound);
        }

        Globals::ScaleformValueMutex->Unlock();
    }

    ImGui::EndChild();

    if (m_SelectedObject && !s_IsSelectedObjectFound) {
        m_SelectedObject = nullptr;
        m_SelectedMovie = nullptr;
    }

    ImGui::SameLine();

    if (ImGui::BeginChild("Properties", ImVec2(0, 0), ImGuiChildFlags_Borders)) {
        RenderSelectedObjectProperties();
    }

    ImGui::EndChild();

    ImGui::PopFont();
    ImGui::End();
    ImGui::PopFont();

    UpdateMouseHover();

    Globals::ScaleformValueMutex->Lock();

    auto* s_Object = m_HoveredObject ? m_HoveredObject : m_SelectedObject;
    auto* s_Movie = m_HoveredObject ? m_HoveredMovie : m_SelectedMovie;

    if (s_Object && s_Movie) {
        const bool s_IsSelected = s_Object == m_SelectedObject && s_Movie == m_SelectedMovie;

        RenderDisplayObjectHighlight(s_Movie, s_Object, s_IsSelected);
    }

    Globals::ScaleformValueMutex->Unlock();
}

void ScaleformInspector::RenderDisplayObjectTree(
    GFx::MovieImpl* p_Movie,
    GFx::DisplayObjContainer* p_Container,
    bool& p_SelectedObjectFound
) {
    const auto& s_DisplayList = p_Container->mDisplayList;
    const auto s_Count = s_DisplayList.DisplayObjectArray.Data.Size;

    for (size_t s_Index = 0; s_Index < s_Count; ++s_Index) {
        auto* s_Object = static_cast<GFx::DisplayObject*>(p_Container->GetChildAt(
            static_cast<uint32_t>(s_Index)
        ));

        if (!s_Object) {
            continue;
        }

        if (s_Object == m_SelectedObject) {
            p_SelectedObjectFound = true;
        }

        const bool s_IsContainer = (s_Object->Flags & 0x200) != 0;

        GFx::ASString s_String;
        Functions::Scaleform_GFx_DisplayObject_GetName->Call(s_Object, s_String);

        ImGuiTreeNodeFlags s_Flags = ImGuiTreeNodeFlags_OpenOnArrow;

        if (!s_IsContainer) {
            s_Flags |= ImGuiTreeNodeFlags_Leaf;
        }

        if (s_Object == m_SelectedObject) {
            s_Flags |= ImGuiTreeNodeFlags_Selected;
        }

        ImGui::PushID(s_Object);

        const bool s_ContainsSelectedObject =
            m_ScrollToSelectedObject && m_SelectedMovie == p_Movie &&
            s_IsContainer &&
            IsDisplayObjectInTree(
                static_cast<GFx::DisplayObjContainer*>(s_Object),
                m_SelectedObject
            );

        if (s_ContainsSelectedObject) {
            ImGui::SetNextItemOpen(true);
        }

        const bool s_Open = ImGui::TreeNodeEx(s_String.pNode->pData, s_Flags);

        if (s_Object == m_SelectedObject && m_ScrollToSelectedObject) {
            ImGui::SetScrollHereY(0.5f);
            m_ScrollToSelectedObject = false;
        }

        if (ImGui::IsItemHovered()) {
            m_HoveredObject = s_Object;
            m_HoveredMovie = p_Movie;
        }

        if (ImGui::IsItemClicked()) {
            m_SelectedObject = s_Object;
            m_SelectedMovie = p_Movie;
            p_SelectedObjectFound = true;
        }

        if (s_Open) {
            if (s_IsContainer) {
                RenderDisplayObjectTree(
                    p_Movie,
                    static_cast<GFx::DisplayObjContainer*>(s_Object),
                    p_SelectedObjectFound
                );
            }

            ImGui::TreePop();
        }

        ImGui::PopID();
    }
}

void ScaleformInspector::RenderMovie(const ZScaleformMovie& p_ScaleformMovie, bool& p_IsSelectedObjectFound) {
    auto* s_Movie = p_ScaleformMovie.m_pMovie.pObject;

    if (!s_Movie) {
        return;
    }

    auto* s_MovieDef = s_Movie->GetMovieDef();

    if (!s_MovieDef) {
        return;
    }

    const char* s_FileURL = s_MovieDef->GetFileURL();

    if (!s_FileURL) {
        return;
    }

    const uint64_t s_RuntimeResourceID = std::strtoull(s_FileURL, nullptr, 10);

    auto* s_ExporterInfo = static_cast<GFx::MovieDefImpl*>(s_MovieDef)->GetExporterInfo();
    const char* s_Name = nullptr;

    if (s_ExporterInfo && s_ExporterInfo->pSWFName) {
        s_Name = s_ExporterInfo->pSWFName;
    }

    auto* s_MovieRoot = s_Movie->pASMovieRoot.pObject;

    if (!s_MovieRoot) {
        return;
    }

    auto* s_AS3MovieRoot = static_cast<GFx::AS3::MovieRoot*>(s_MovieRoot);
    auto* s_Stage = s_AS3MovieRoot->pStage.pObject;

    if (!s_Stage) {
        return;
    }

    const std::string s_MovieName = fmt::format(
        "{} ({})",
        s_Name,
        UI::GetResourceIDDisplayString(s_RuntimeResourceID)
    );

    if (m_SelectedObject && m_SelectedMovie == s_Movie && IsDisplayObjectInTree(s_Stage, m_SelectedObject)) {
        p_IsSelectedObjectFound = true;
    }

    ImGui::PushID(s_Movie);

    if (m_ScrollToSelectedObject && m_SelectedMovie == s_Movie && p_IsSelectedObjectFound) {
        ImGui::SetNextItemOpen(true);
    }

    if (ImGui::TreeNode(s_MovieName.c_str())) {
        RenderDisplayObjectTree(static_cast<GFx::MovieImpl*>(s_Movie), s_Stage, p_IsSelectedObjectFound);
        ImGui::TreePop();
    }

    ImGui::PopID();
}

void ScaleformInspector::RenderSelectedObjectProperties() {
    if (!m_SelectedObject) {
        ImGui::TextDisabled("No display object selected.");
        return;
    }

    const float s_ButtonWidth =
        ImGui::CalcTextSize(ICON_MD_DESELECT " Deselect").x +
        ImGui::GetStyle().FramePadding.x * 2.0f;

    ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - s_ButtonWidth);

    if (ImGui::Button(ICON_MD_DESELECT " Deselect")) {
        m_SelectedObject = nullptr;
        m_SelectedMovie = nullptr;
        return;
    }

    Globals::ScaleformValueMutex->Lock();

    auto* s_Object = m_SelectedObject;

    auto* s_MovieDefImpl = s_Object->GetResourceMovieDef();

    if (s_MovieDefImpl) {
        auto* s_ExporterInfo = s_MovieDefImpl->GetExporterInfo();

        const char* s_FileURL = s_MovieDefImpl->GetFileURL();
        uint64_t s_ResourceID = 0;

        if (s_FileURL) {
            const char* s_LastSlash = std::strrchr(s_FileURL, '/');
            const char* s_IDString = s_LastSlash ? s_LastSlash + 1 : s_FileURL;

            s_ResourceID = std::strtoull(s_IDString, nullptr, 10);
        }

        std::string s_SWFName;
        uint32_t s_ResourceType = 0;

        if (s_ExporterInfo && s_ExporterInfo->pSWFName) {
            s_SWFName = s_ExporterInfo->pSWFName;
        }

        TResourcePtr<SGFxMovieResource> s_ResourcePtr;
        Globals::ResourceManager->GetResourcePtr(s_ResourcePtr, s_ResourceID, 0);

        if (s_ResourcePtr) {
            s_ResourceType = s_ResourcePtr.GetResourceInfo().resourceType;

            if (s_SWFName.empty() && s_ResourceType == 'GFXF') {
                if (s_ResourcePtr->gfxData && s_ResourcePtr->gfxDataLength > 0x21) {
                    const char* s_Name = reinterpret_cast<const char*>(s_ResourcePtr->gfxData + 0x21);

                    const size_t s_MaxLength = static_cast<size_t>(s_ResourcePtr->gfxDataLength) - 0x21;
                    const char* s_End = static_cast<const char*>(std::memchr(s_Name, '\0', s_MaxLength));

                    if (s_End) {
                        s_SWFName.assign(s_Name, s_End);
                    }
                }
            }
        }

        if (!s_SWFName.empty()) {
            ImGui::Text("SWF name: %s", s_SWFName.c_str());

            UI::CopyButton("SWFName", s_SWFName.c_str(), "Copy SWF name");
        }

        if (s_ResourceType == 'GFXF' || s_ResourceType == 'GFXI') {
            const auto s_ResourceIDString = UI::GetResourceIDDisplayString(s_ResourceID);

            ImGui::TextWrapped(
                "%s: %s",
                s_ResourceType == 'GFXF' ? "GFXF" : "GFXI",
                s_ResourceIDString.c_str()
            );

            UI::CopyButton("GFXResourceID", s_ResourceIDString.c_str(), "Copy resource ID");
        }
    }

    auto* s_UIControlEntity = FindOwningUIControlEntity(s_Object);

    if (s_UIControlEntity) {
        const std::string s_EntityID = std::format("{:016X}", s_UIControlEntity->GetType()->m_nEntityID);

        ImGui::Text("UICT entity ID: %s", s_EntityID.c_str());

        UI::CopyButton("UICTEntityID", s_EntityID.c_str(), "Copy UICT entity ID");
    }

    ImGui::Separator();

    constexpr ImGuiTableFlags s_TableFlags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_BordersInnerV;

    const auto s_BeginPropertyTable = [](const char* p_ID) {
        if (!ImGui::BeginTable(p_ID, 2, s_TableFlags)) {
            return false;
        }

        ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthStretch, 0.4f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.6f);

        return true;
        };

    const auto s_NextProperty = [](const char* p_Name) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(p_Name);
        ImGui::TableSetColumnIndex(1);
        ImGui::SetNextItemWidth(-FLT_MIN);
        };

    if (ImGui::CollapsingHeader("General", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (s_BeginPropertyTable("GeneralProperties")) {
            s_NextProperty("Depth");
            ImGui::Text("%d", s_Object->Depth);

            s_NextProperty("Creation frame");
            ImGui::Text("%u", s_Object->CreateFrame);

            s_NextProperty("Clip depth");
            ImGui::Text("%u", s_Object->ClipDepth);

            s_NextProperty("Visible");
            bool s_Visible = s_Object->GetVisible();

            if (ImGui::Checkbox("##Visible", &s_Visible)) {
                s_Object->SetVisible(s_Visible);
            }

            s_NextProperty("Flags");

            const auto s_Flags = s_Object->Flags;

            static constexpr struct {
                uint16_t m_Mask;
                const char* m_Name;
            } s_FlagNames[] = {
                {0x0001, "Scale9GridExists"}, {0x0002, "TopmostLevel"},
                {0x0004, "HitTestNegative"},  {0x0008, "HitTestPositive"},
                {0x0010, "Unloaded"},         {0x0020, "JustLoaded"},
                {0x0040, "MarkedForRemove"},  {0x0080, "InteractiveObject"},
                {0x0100, "ScriptableObject"}, {0x0200, "DisplayObjContainer"},
                {0x0400, "Sprite"},           {0x0800, "MovieClip"},
                {0x1000, "Unloading"},        {0x2000, "Loaded"},
                {0x4000, "Visible"},          {0x8000, "IndirectTransform"}
            };

            std::string s_FlagsText;

            for (const auto& s_Flag : s_FlagNames) {
                if (s_Flags & s_Flag.m_Mask) {
                    if (!s_FlagsText.empty()) {
                        s_FlagsText += ", ";
                    }

                    s_FlagsText += s_Flag.m_Name;
                }
            }

            if (!s_FlagsText.empty()) {
                ImGui::TextWrapped("%s", s_FlagsText.c_str());
            }
            else {
                ImGui::TextDisabled("None");
            }

            s_NextProperty("Blend mode");
            ImGui::Text("%u", s_Object->BlendMode);

            ImGui::EndTable();
        }
    }

    if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (s_BeginPropertyTable("TransformProperties")) {
            s_NextProperty("X");
            double s_X = s_Object->GetX();

            if (ImGui::DragScalar("##X", ImGuiDataType_Double, &s_X, 1.0f,
                nullptr, nullptr, "%.2f")) {
                s_Object->SetX(s_X);
            }

            s_NextProperty("Y");
            double s_Y = s_Object->GetY();

            if (ImGui::DragScalar("##Y", ImGuiDataType_Double, &s_Y, 1.0f,
                nullptr, nullptr, "%.2f")) {
                s_Object->SetY(s_Y);
            }

            s_NextProperty("Width");
            double s_Width = s_Object->GetWidth();

            if (ImGui::DragScalar("##Width", ImGuiDataType_Double, &s_Width, 1.0f, nullptr, nullptr, "%.2f")) {
                s_Object->SetWidth(s_Width);
            }

            s_NextProperty("Height");
            double s_Height = s_Object->GetHeight();

            if (ImGui::DragScalar("##Height", ImGuiDataType_Double, &s_Height, 1.0f, nullptr, nullptr, "%.2f")) {
                s_Object->SetHeight(s_Height);
            }

            s_NextProperty("X scale");
            double s_XScale = s_Object->GetXScale();

            if (ImGui::DragScalar("##XScale", ImGuiDataType_Double, &s_XScale,
                0.5f, nullptr, nullptr, "%.2f%%")) {
                s_Object->SetXScale(s_XScale);
            }

            s_NextProperty("Y scale");
            double s_YScale = s_Object->GetYScale();

            if (ImGui::DragScalar("##YScale", ImGuiDataType_Double, &s_YScale,
                0.5f, nullptr, nullptr, "%.2f%%")) {
                s_Object->SetYScale(s_YScale);
            }

            s_NextProperty("Rotation");
            double s_Rotation = s_Object->GetRotation();

            if (ImGui::DragScalar("##Rotation", ImGuiDataType_Double,
                &s_Rotation, 0.5f, nullptr, nullptr,
                "%.2f deg")) {
                s_Object->SetRotation(s_Rotation);
            }

            ImGui::EndTable();
        }
    }

    if (ImGui::CollapsingHeader("Rendering", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (s_BeginPropertyTable("RenderingProperties")) {
            s_NextProperty("Alpha");
            double s_Alpha = Functions::Scaleform_GFx_DisplayObjectBase_GetAlpha->Call(s_Object);

            if (ImGui::DragScalar("##Alpha", ImGuiDataType_Double, &s_Alpha, 0.5f, nullptr, nullptr, "%.2f%%")) {
                Functions::Scaleform_GFx_DisplayObjectBase_SetAlpha->Call(s_Object, s_Alpha);
            }

            ImGui::EndTable();
        }
    }

    if (m_SelectedObject->GetType() == GFx::CharacterDef::CharacterDefType::TextField) {
        auto* s_TextField = static_cast<GFx::TextField*>(m_SelectedObject);

        UpdateSelectedTextFieldLocalization(s_TextField, s_UIControlEntity);
        RenderTextFieldLocalization();
        RenderTextFieldProperties(s_TextField);
    }

    if (!s_Object->GetCharacterDef()) {
        Globals::ScaleformValueMutex->Unlock();
        return;
    }

    const auto s_Type = static_cast<GFx::Resource::ResourceType>(
        (s_Object->GetCharacterDef()->GetResourceTypeCode() & 0xFF00) >> 8
        );

    if (s_Type == GFx::Resource::ResourceType::RT_ShapeDef) {
        RenderShapeProperties(static_cast<GFx::AS3::ShapeObject*>(s_Object));
    }

    Globals::ScaleformValueMutex->Unlock();
}

static ImVec2 TransformPoint(const Render::Matrix2F& p_Matrix, float p_X, float p_Y) {
    return ImVec2(
        p_Matrix.M[0][0] * p_X + p_Matrix.M[0][1] * p_Y + p_Matrix.M[0][3],
        p_Matrix.M[1][0] * p_X + p_Matrix.M[1][1] * p_Y + p_Matrix.M[1][3]
    );
}

void ScaleformInspector::RenderDisplayObjectHighlight(
    GFx::MovieImpl* p_Movie,
    GFx::DisplayObjectBase* p_Object,
    bool p_IsSelected
) {
    if (!p_Movie || !p_Object) {
        return;
    }

    using Matrix = Render::Matrix2F;
    using Rect = Render::RectF;

    Matrix s_IdentityMatrix{};

    s_IdentityMatrix.M[0][0] = 1.0f;
    s_IdentityMatrix.M[1][1] = 1.0f;

    Rect s_Bounds{};
    p_Object->GetBounds(&s_Bounds, &s_IdentityMatrix);

    if (s_Bounds.x1 >= s_Bounds.x2 || s_Bounds.y1 >= s_Bounds.y2) {
        return;
    }

    Matrix s_WorldMatrix{};
    p_Object->GetWorldMatrix(&s_WorldMatrix);

    const auto& s_ViewportMatrix = p_Movie->ViewportMatrix;
    const auto& s_Viewport = p_Movie->mViewport;
    const ImVec2 s_ViewportPosition = ImGui::GetMainViewport()->Pos;

    const auto s_Transform = [&](float p_X, float p_Y) {
        const ImVec2 s_WorldPoint = TransformPoint(s_WorldMatrix, p_X, p_Y);

        ImVec2 s_ScreenPoint = TransformPoint(
            s_ViewportMatrix,
            s_WorldPoint.x,
            s_WorldPoint.y
        );

        s_ScreenPoint.x += s_Viewport.Left + s_ViewportPosition.x;
        s_ScreenPoint.y += s_Viewport.Top + s_ViewportPosition.y;

        return s_ScreenPoint;
        };

    const ImVec2 s_P1 = s_Transform(s_Bounds.x1, s_Bounds.y1);
    const ImVec2 s_P2 = s_Transform(s_Bounds.x2, s_Bounds.y1);
    const ImVec2 s_P3 = s_Transform(s_Bounds.x2, s_Bounds.y2);
    const ImVec2 s_P4 = s_Transform(s_Bounds.x1, s_Bounds.y2);

    auto* s_DrawList = ImGui::GetForegroundDrawList();

    if (p_IsSelected) {
        s_DrawList->AddQuadFilled(s_P1, s_P2, s_P3, s_P4, IM_COL32(0, 150, 255, 40));
    }

    s_DrawList->AddQuad(s_P1, s_P2, s_P3, s_P4, IM_COL32(0, 150, 255, 255), 2.0f);
}

void ScaleformInspector::RenderShapeProperties(GFx::AS3::ShapeObject* p_ShapeObject) {
    auto* s_ShapeDef = p_ShapeObject->pDef.pObject;

    if (!s_ShapeDef) {
        return;
    }

    auto* s_MeshProvider = s_ShapeDef->pShapeMeshProvider.pObject;

    if (!s_MeshProvider || !s_MeshProvider->pShapeData.pObject) {
        return;
    }

    auto* s_ShapeData = s_MeshProvider->pShapeData.pObject;

    if (*reinterpret_cast<void**>(s_ShapeData) !=
        reinterpret_cast<void*>(Globals::Scaleform_GFx_ConstShapeWithStyles_vtbl)) {
        return;
    }

    auto* s_ConstShapeData = static_cast<GFx::ConstShapeWithStyles*>(s_ShapeData);

    if (ImGui::CollapsingHeader("Image resources", ImGuiTreeNodeFlags_DefaultOpen)) {
        RenderShapeImageResources(p_ShapeObject, s_ConstShapeData);
    }

    if (ImGui::CollapsingHeader("Fill colors", ImGuiTreeNodeFlags_DefaultOpen)) {
        RenderShapeFillColors(s_ConstShapeData);
    }
}

void ScaleformInspector::RenderShapeImageResources(
    GFx::AS3::ShapeObject* p_ShapeObject,
    GFx::ConstShapeWithStyles* p_ShapeData
) {
    for (uint32_t s_Index = 1; s_Index <= p_ShapeData->FillStylesNum; ++s_Index) {
        Render::FillStyleType s_Style{};

        p_ShapeData->GetFillStyle(s_Index, &s_Style);

        auto* s_Fill = s_Style.pFill.pObject;

        if (!s_Fill) {
            continue;
        }

        ImGui::PushID(static_cast<int32_t>(s_Index));

        const auto s_BindIndex = s_Fill->BindIndex;
        auto* s_MovieDef = p_ShapeObject->GetResourceMovieDef();

        if (s_BindIndex >= 0 &&
            s_MovieDef->pBindData.pObject->ResourceBinding.pResources &&
            s_BindIndex < s_MovieDef->pBindData.pObject->ResourceBinding.ResourceCount) {
            auto* s_BindData = &s_MovieDef->pBindData.pObject->ResourceBinding.pResources[s_BindIndex];

            if (s_BindData && s_BindData->pResource.pObject) {
                auto* s_Resource = s_BindData->pResource.pObject;
                const auto s_Type = static_cast<GFx::Resource::ResourceType>(
                    s_Resource->GetResourceTypeCode() & 0xFF
                    );

                if (s_Type == GFx::Resource::ResourceType::RT_Image) {
                    auto* s_ImageResource = static_cast<GFx::ImageResource*>(s_Resource);
                    auto* s_ImageFileInfoKeyData = static_cast<GFx::ImageFileInfoKeyData*>(
                        s_ImageResource->Key.hKeyData
                        );

                    ImGui::Text(
                        "File name: %s",
                        s_ImageFileInfoKeyData->pFileInfo.pObject->FileName.pData->Data
                    );
                }
            }
        }

        ImGui::PopID();
    }
}

void ScaleformInspector::RenderShapeFillColors(GFx::ConstShapeWithStyles* p_ShapeData) {
    for (uint32_t s_Index = 1; s_Index <= p_ShapeData->FillStylesNum; ++s_Index) {
        Render::FillStyleType s_Style{};

        p_ShapeData->GetFillStyle(s_Index, &s_Style);

        if (s_Style.pFill.pObject) {
            continue;
        }

        const uint32_t s_Color = s_Style.Color;

        float s_RGBA[4] = {
            ((s_Color >> 16) & 0xFF) / 255.0f,
            ((s_Color >> 8) & 0xFF) / 255.0f,
            (s_Color & 0xFF) / 255.0f,
            ((s_Color >> 24) & 0xFF) / 255.0f
        };

        ImGui::PushID(static_cast<int32_t>(s_Index));

        if (ImGui::ColorEdit4("##Color", s_RGBA)) {
            const uint32_t s_NewColor =
                (static_cast<uint32_t>(s_RGBA[3] * 255.0f) << 24) |
                (static_cast<uint32_t>(s_RGBA[0] * 255.0f) << 16) |
                (static_cast<uint32_t>(s_RGBA[1] * 255.0f) << 8) |
                static_cast<uint32_t>(s_RGBA[2] * 255.0f);

            p_ShapeData->SetFillStyleColor(s_Index, s_NewColor);
        }

        ImGui::PopID();
    }
}

bool ScaleformInspector::IsDisplayObjectInTree(
    GFx::DisplayObjContainer* p_Container,
    const GFx::DisplayObjectBase* p_Object) {
    if (!p_Container || !p_Object) {
        return false;
    }

    if (p_Container == p_Object) {
        return true;
    }

    const auto s_Count = p_Container->mDisplayList.DisplayObjectArray.Data.Size;

    for (size_t s_Index = 0; s_Index < s_Count; ++s_Index) {
        auto* s_Child = p_Container->GetChildAt(static_cast<uint32_t>(s_Index));

        if (!s_Child) {
            continue;
        }

        if (s_Child == p_Object) {
            return true;
        }

        if (s_Child->Flags & 0x200) {
            if (IsDisplayObjectInTree(
                static_cast<GFx::DisplayObjContainer*>(s_Child),
                p_Object)) {
                return true;
            }
        }
    }

    return false;
}

bool ScaleformInspector::HitTestDisplayObject(
    GFx::MovieImpl* p_Movie,
    GFx::DisplayObjectBase* p_Object,
    const ImVec2& p_MousePosition) {
    using Matrix = Render::Matrix2F;
    using Rect = Render::RectF;

    if (!p_Movie || !p_Object || !p_Object->GetVisible()) {
        return false;
    }

    Matrix s_IdentityMatrix{};
    s_IdentityMatrix.M[0][0] = 1.0f;
    s_IdentityMatrix.M[1][1] = 1.0f;

    Rect s_Bounds{};
    p_Object->GetBounds(&s_Bounds, &s_IdentityMatrix);

    if (s_Bounds.x1 >= s_Bounds.x2 || s_Bounds.y1 >= s_Bounds.y2) {
        return false;
    }

    Matrix s_WorldMatrix{};
    p_Object->GetWorldMatrix(&s_WorldMatrix);

    const auto& s_ViewportMatrix = p_Movie->ViewportMatrix;
    const auto& s_Viewport = p_Movie->mViewport;

    // Convert screen pixels to viewport-relative coordinates.
    const float s_ScreenX = p_MousePosition.x - s_Viewport.Left;
    const float s_ScreenY = p_MousePosition.y - s_Viewport.Top;

    // Invert the viewport transformation.
    const float s_ViewportScaleX = s_ViewportMatrix.M[0][0];
    const float s_ViewportScaleY = s_ViewportMatrix.M[1][1];

    if (std::abs(s_ViewportScaleX) < 0.000001f ||
        std::abs(s_ViewportScaleY) < 0.000001f) {
        return false;
    }

    const float s_WorldX = (s_ScreenX - s_ViewportMatrix.M[0][3]) / s_ViewportScaleX;
    const float s_WorldY = (s_ScreenY - s_ViewportMatrix.M[1][3]) / s_ViewportScaleY;

    // Invert the object's affine world transformation.
    const float s_A = s_WorldMatrix.M[0][0];
    const float s_B = s_WorldMatrix.M[0][1];
    const float s_C = s_WorldMatrix.M[1][0];
    const float s_D = s_WorldMatrix.M[1][1];

    const float s_Determinant = s_A * s_D - s_B * s_C;

    if (std::abs(s_Determinant) < 0.000001f) {
        return false;
    }

    const float s_X = s_WorldX - s_WorldMatrix.M[0][3];
    const float s_Y = s_WorldY - s_WorldMatrix.M[1][3];

    const float s_LocalX = (s_D * s_X - s_B * s_Y) / s_Determinant;
    const float s_LocalY = (-s_C * s_X + s_A * s_Y) / s_Determinant;

    return s_LocalX >= s_Bounds.x1 && s_LocalX <= s_Bounds.x2 &&
        s_LocalY >= s_Bounds.y1 && s_LocalY <= s_Bounds.y2;

    /*Render::PointF s_Point{
        s_LocalX,
        s_LocalY
    };

    return p_Object->PointTestLocal(s_Point, 1);*/
}

void ScaleformInspector::CollectHoveredDisplayObjects(
    GFx::MovieImpl* p_Movie,
    GFx::DisplayObjContainer* p_Container,
    const ImVec2& p_MousePosition) {
    if (!p_Movie || !p_Container || !p_Container->GetVisible()) {
        return;
    }

    const auto s_Count = p_Container->mDisplayList.DisplayObjectArray.Data.Size;

    for (size_t s_Index = s_Count; s_Index > 0; --s_Index) {
        auto* s_Object = static_cast<GFx::DisplayObject*>(
            p_Container->GetChildAt(static_cast<uint32_t>(s_Index - 1))
            );

        if (!s_Object || !s_Object->GetVisible()) {
            continue;
        }

        const bool s_IsContainer = (s_Object->Flags & 0x200) != 0;

        if (s_IsContainer) {
            CollectHoveredDisplayObjects(
                p_Movie,
                static_cast<GFx::DisplayObjContainer*>(s_Object),
                p_MousePosition
            );
        }

        if (HitTestDisplayObject(p_Movie, s_Object, p_MousePosition)) {
            m_HitTestCandidates.push_back({ p_Movie, s_Object });
        }
    }
}

void ScaleformInspector::UpdateMouseHover() {
    if (!m_InspectWithMouse || ImGui::GetIO().WantCaptureMouse || !Globals::ScaleformGFxManager) {
        m_HitTestCandidates.clear();
        m_HitTestIndex = 0;
        m_HoveredObject = nullptr;
        m_HoveredMovie = nullptr;
        return;
    }

    auto& s_IO = ImGui::GetIO();
    const ImVec2 s_MousePosition = ImGui::GetMousePos();

    const auto* s_PreviousHoveredObject = m_HoveredObject;
    const auto* s_PreviousHoveredMovie = m_HoveredMovie;

    const bool s_MouseMoved =
        s_MousePosition.x != m_PreviousHitTestMousePosition.x ||
        s_MousePosition.y != m_PreviousHitTestMousePosition.y;

    m_HitTestCandidates.clear();

    Globals::ScaleformValueMutex->Lock();

    std::unordered_set<GFx::Movie*> s_SeenMovies;

    const auto& s_PlayingMovies = Globals::ScaleformGFxManager->m_aPlayingMovies;

    for (size_t s_Index = s_PlayingMovies.size(); s_Index > 0; --s_Index) {
        auto* s_Movie = s_PlayingMovies[s_Index - 1].m_pMovie.m_pMovie.pObject;

        if (!s_Movie || !s_SeenMovies.insert(s_Movie).second) {
            continue;
        }

        auto* s_MovieRoot = s_Movie->pASMovieRoot.pObject;

        if (!s_MovieRoot) {
            continue;
        }

        auto* s_AS3MovieRoot = static_cast<GFx::AS3::MovieRoot*>(s_MovieRoot);
        auto* s_Stage = s_AS3MovieRoot->pStage.pObject;

        if (!s_Stage) {
            continue;
        }

        CollectHoveredDisplayObjects(
            static_cast<GFx::MovieImpl*>(s_Movie),
            s_Stage,
            s_MousePosition
        );
    }

    // Prefer leaf objects over containers while preserving display-list order.
    std::stable_partition(
        m_HitTestCandidates.begin(),
        m_HitTestCandidates.end(),
        [](const HitTestCandidate& p_Candidate) {
            return (p_Candidate.m_pObject->Flags & 0x200) == 0;
        }
    );

    Globals::ScaleformValueMutex->Unlock();

    m_PreviousHitTestMousePosition = s_MousePosition;

    if (m_HitTestCandidates.empty()) {
        m_HoveredObject = nullptr;
        m_HoveredMovie = nullptr;
        m_HitTestIndex = 0;
        return;
    }

    if (s_MouseMoved) {
        m_HitTestIndex = 0;
    }
    else {
        const auto s_It = std::find_if(
            m_HitTestCandidates.begin(),
            m_HitTestCandidates.end(),
            [&](const HitTestCandidate& p_Candidate) {
                return p_Candidate.m_pObject == s_PreviousHoveredObject &&
                    p_Candidate.m_pMovie == s_PreviousHoveredMovie;
            }
        );

        m_HitTestIndex = s_It != m_HitTestCandidates.end()
            ? static_cast<size_t>(std::distance(m_HitTestCandidates.begin(), s_It))
            : 0;
    }

    // Ctrl + mouse wheel cycles through overlapping objects.
    if (s_IO.KeyCtrl && s_IO.MouseWheel != 0.0f) {
        if (s_IO.MouseWheel < 0.0f) {
            m_HitTestIndex = (m_HitTestIndex + 1) % m_HitTestCandidates.size();
        }
        else {
            m_HitTestIndex = (m_HitTestIndex + m_HitTestCandidates.size() - 1) % m_HitTestCandidates.size();
        }
    }

    const auto& s_Candidate = m_HitTestCandidates[m_HitTestIndex];

    m_HoveredObject = s_Candidate.m_pObject;
    m_HoveredMovie = s_Candidate.m_pMovie;

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        m_SelectedObject = m_HoveredObject;
        m_SelectedMovie = m_HoveredMovie;
        m_ScrollToSelectedObject = true;
    }
}

ZUIControlEntity* ScaleformInspector::FindOwningUIControlEntity(GFx::DisplayObjectBase* p_DisplayObject) {
    for (auto* s_Current = p_DisplayObject; s_Current; s_Current = s_Current->pParent) {
        if (auto* s_Control = FindUIControlEntity(s_Current)) {
            return s_Control;
        }
    }

    return nullptr;
}

ZUIControlEntity* ScaleformInspector::FindUIControlEntity(GFx::DisplayObjectBase* p_DisplayObject) {
    if (!p_DisplayObject) {
        return nullptr;
    }

    ZUIControlEntity* s_Result = nullptr;

    VisitAllUIControls([&](ZUIControlEntity* p_Control) {
        if (s_Result || !p_Control->m_pImpl) {
            return;
        }

        const auto& s_Impl = *p_Control->m_pImpl;

        if (ResolveDisplayObject(s_Impl.m_DisplayObject.m_Value) == p_DisplayObject ||
            ResolveDisplayObject(s_Impl.m_Container.m_Value) == p_DisplayObject ||
            ResolveDisplayObject(s_Impl.m_AttachContainer.m_Value) == p_DisplayObject) {
            s_Result = p_Control;
        }
        });

    return s_Result;
}

void ScaleformInspector::VisitAllUIControls(const std::function<void(ZUIControlEntity*)>& p_Visitor) {
    if (!Globals::UIControlsManager) {
        return;
    }

    std::unordered_set<ZUIControlEntity*> s_Visited;

    for (const auto& s_TreeRef : Globals::UIControlsManager->m_aControlTrees) {
        auto* s_Tree = s_TreeRef.m_pInterfaceRef;

        if (!s_Tree) {
            continue;
        }

        VisitUIControl(s_Tree->m_pRootControlEntity.m_pInterfaceRef, p_Visitor, s_Visited);
    }
}

void ScaleformInspector::VisitUIControl(
    ZUIControlEntity* p_Control,
    const std::function<void(ZUIControlEntity*)>& p_Visitor,
    std::unordered_set<ZUIControlEntity*>& p_Visited
) {
    if (!p_Control || !p_Visited.insert(p_Control).second) {
        return;
    }

    p_Visitor(p_Control);

    for (const auto& s_Child : p_Control->m_aChildren) {
        VisitUIControl(s_Child.m_pInterfaceRef, p_Visitor, p_Visited);
    }

    if (p_Control->m_aRuntimeChildren) {
        for (const auto& s_Child : *p_Control->m_aRuntimeChildren) {
            VisitUIControl(s_Child.m_pInterfaceRef, p_Visitor, p_Visited);
        }
    }
}

GFx::DisplayObjectBase* ScaleformInspector::ResolveDisplayObject(const GFx::Value& p_Value) {
    if ((static_cast<uint32_t>(p_Value.Type) & ~0x40u) !=
        static_cast<uint32_t>(GFx::Value::ValueType::VT_DisplayObject)) {
        return nullptr;
    }

    if (!p_Value.mValue.pData) {
        return nullptr;
    }

    return *reinterpret_cast<GFx::DisplayObjectBase* const*>(
        reinterpret_cast<const uint8_t*>(p_Value.mValue.pData) + 0x88
        );
}

void ScaleformInspector::UpdateSelectedTextFieldLocalization(
    GFx::TextField* p_TextField,
    ZUIControlEntity* p_UIControlEntity
) {
    GFx::ASString s_Text;
    Functions::Scaleform_GFx_TextField_GetText->Call(p_TextField, s_Text, false);

    const std::string s_TextValue = s_Text.pNode->pData ? s_Text.pNode->pData : "";

    const bool s_ObjectChanged = m_LastLocalizationObject != p_TextField;
    const bool s_TextChanged = m_SelectedTextFieldInfo.m_Text != s_TextValue;

    if (s_ObjectChanged) {
        m_LastLocalizationObject = p_TextField;
        m_SelectedTextFieldInfo = {};
    }

    m_SelectedTextFieldInfo.m_Text = s_TextValue;

    if (p_UIControlEntity) {
        if (p_UIControlEntity->m_sClassName == "basic.Subtitle") {
            UpdateDLGESubtitleMatch();
            return;
        }

        if (p_UIControlEntity->m_sClassName == "menu3.MenuVideoBox") {
            UpdateRTLVSubtitleMatch();
            return;
        }
    }

    if (!s_ObjectChanged && !s_TextChanged) {
        return;
    }

    m_SelectedTextFieldInfo.m_LocalizationMatches.clear();
    m_SelectedTextFieldInfo.m_SubtitleMatch.reset();
    m_SelectedTextFieldInfo.m_VideoSubtitleMatch.reset();

    if (!s_TextValue.empty()) {
        FindLOCRTextMatches();
    }
}

void ScaleformInspector::FindLOCRTextMatches() {
    for (const auto& s_ResourceInfo : (*Globals::ResourceContainer)->m_resources) {
        if (s_ResourceInfo.resourceType != 'LOCR') {
            continue;
        }

        const auto* s_TextListData = static_cast<const ZTextListData*>(s_ResourceInfo.resourceData);

        if (!s_TextListData) {
            continue;
        }

        for (const auto& s_Pair : s_TextListData->m_Map) {
            ZString s_LocalizedText;
            int32_t s_OutMarkupResult = 0;

            if (!Functions::ZTextListData_TryGetText->Call(
                s_TextListData,
                s_Pair.first,
                s_LocalizedText,
                s_OutMarkupResult
            )) {
                continue;
            }

            if (!std::ranges::equal(
                m_SelectedTextFieldInfo.m_Text,
                std::string_view(s_LocalizedText.c_str()),
                [](unsigned char p_Left, unsigned char p_Right) {
                    return std::tolower(p_Left) == std::tolower(p_Right);
                }
            )) {
                continue;
            }

            LocalizationMatch s_Match;
            s_Match.m_LocalizedTextListRuntimeResourceID = s_ResourceInfo.rid;

            ZString s_LocalizationKey;

            if (SDK()->GetLocalizationKey(static_cast<uint32_t>(s_Pair.first), s_LocalizationKey)) {
                s_Match.m_LocalizationKey = s_LocalizationKey.c_str();
            }

            m_SelectedTextFieldInfo.m_LocalizationMatches.push_back(std::move(s_Match));
        }
    }
}

void ScaleformInspector::UpdateDLGESubtitleMatch() {
    auto& s_PreviousMatch = m_SelectedTextFieldInfo.m_SubtitleMatch;
    auto* s_Player = Globals::SubtitleManager->m_pPlayer;

    if (!s_Player) {
        return;
    }

    const auto s_Resource = GetCurrentDialogResource();

    if (!s_Resource.GetResource()) {
        return;
    }

    SubtitleMatch s_Match{
        .m_DialogEventRuntimeResourceID = s_Resource.GetResourceInfo().rid,
        .m_WavRuntimeResourceID = ZRuntimeResourceID(),
        .m_FaceFXRuntimeResourceID = ZRuntimeResourceID(),
    };

    const auto s_Iterator = m_DialogPlaybackInfo.find(s_Player);

    if (s_Iterator != m_DialogPlaybackInfo.end()) {
        const auto s_VTable = *reinterpret_cast<void* const*>(s_Player);

        const ZPlayingSoundPtr* s_PlayingSound = nullptr;

        if (s_VTable == Globals::ZDialogEventPlayer_ISubtitledPlayer_vtbl) {
            s_PlayingSound = &static_cast<ZDialogEventPlayer*>(s_Player)->m_PlayingSound;
        }
        else if (s_VTable == Globals::ZDialogEventEntity_ISubtitledPlayer_vtbl) {
            s_PlayingSound = &static_cast<ZDialogEventEntity*>(s_Player)->m_PlayingSound;
        }

        const auto& s_PlaybackInfo = s_Iterator->second;

        if (s_PlayingSound && *s_PlayingSound == s_PlaybackInfo.m_PlayingSound) {
            s_Match.m_WavRuntimeResourceID = s_PlaybackInfo.m_WavRuntimeResourceID;
            s_Match.m_FaceFXRuntimeResourceID = s_PlaybackInfo.m_FaceFXRuntimeResourceID;
        }
    }

    if (!s_PreviousMatch || *s_PreviousMatch != s_Match) {
        s_PreviousMatch = s_Match;
    }
}

void ScaleformInspector::UpdateRTLVSubtitleMatch() {
    const auto* s_Controller = FindVideoPageControllerEntity();

    auto& s_PreviousMatch = m_SelectedTextFieldInfo.m_VideoSubtitleMatch;

    if (!s_Controller) {
        return;
    }

    const auto& s_Resource = s_Controller->m_Subtitler.m_pRTLocalizedVideoResource;
    const auto* s_LocalizedVideoData = s_Resource.GetResource();

    if (!s_LocalizedVideoData) {
        return;
    }

    const auto s_ResourceID = s_Resource.GetResourceInfo().rid;

    if (s_PreviousMatch &&
        s_PreviousMatch->m_RuntimeLocalizedVideoRuntimeResourceID == s_ResourceID) {
        return;
    }

    VideoSubtitleMatch s_Match{
        .m_RuntimeLocalizedVideoRuntimeResourceID = s_Resource.GetResourceInfo().rid,
        .m_VideoRuntimeResourceID = ZRuntimeResourceID(),
    };

    const int32_t s_ActiveAudioLocaleIndex = Globals::ResourceManager->m_activeLocaleIndex;
    const auto& s_Locales = Globals::ResourceManager->m_aAllLocales;

    if (s_ActiveAudioLocaleIndex >= 0 && s_ActiveAudioLocaleIndex < s_Locales.size()) {
        const auto& s_AudioLocale = s_Locales[s_ActiveAudioLocaleIndex];

        for (size_t i = 0; i < s_LocalizedVideoData->AudioLanguages.size(); ++i) {
            if (s_LocalizedVideoData->AudioLanguages[i] != s_AudioLocale) {
                continue;
            }

            if (i < s_LocalizedVideoData->VideoRidsPerAudioLanguage.size()) {
                s_Match.m_VideoRuntimeResourceID = s_LocalizedVideoData->VideoRidsPerAudioLanguage[i];
            }

            break;
        }
    }

    m_SelectedTextFieldInfo.m_VideoSubtitleMatch = s_Match;
}

ZVideoPageControllerEntity* ScaleformInspector::FindVideoPageControllerEntity() {
    for (auto* s_DisplayController : Globals::GameUIManager->m_DisplayControllers) {
        if (!s_DisplayController) {
            continue;
        }

        if (*reinterpret_cast<void**>(s_DisplayController) ==
            Globals::ZVideoPageControllerEntity_IDisplayControllerBase_vtbl) {
            return static_cast<ZVideoPageControllerEntity*>(s_DisplayController);
        }
    }

    return nullptr;
}

TResourcePtr<ZDialogEventData> ScaleformInspector::GetCurrentDialogResource() {
    auto* s_Player = Globals::SubtitleManager->m_pPlayer;

    if (!s_Player) {
        return {};
    }

    const auto s_VTable = *reinterpret_cast<void* const*>(s_Player);

    if (s_VTable == Globals::ZDialogEventEntity_ISubtitledPlayer_vtbl) {
        return static_cast<ZDialogEventEntity*>(s_Player)->m_pEventResource;
    }

    if (s_VTable == Globals::ZDialogEventPlayer_ISubtitledPlayer_vtbl) {
        return static_cast<ZDialogEventPlayer*>(s_Player)->m_pEventResource;
    }

    return {};
}

void ScaleformInspector::RenderTextFieldLocalization() {
    if (!ImGui::CollapsingHeader("Localization", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::TextWrapped("Text: %s", m_SelectedTextFieldInfo.m_Text.c_str());

    if (!m_SelectedTextFieldInfo.m_Text.empty()) {
        UI::CopyButton("LocalizationText", m_SelectedTextFieldInfo.m_Text.c_str(), "Copy localization text");
    }

    const auto& s_LocalizationMatches = m_SelectedTextFieldInfo.m_LocalizationMatches;
    const auto& s_SubtitleMatch = m_SelectedTextFieldInfo.m_SubtitleMatch;
    const auto& s_VideoSubtitleMatch = m_SelectedTextFieldInfo.m_VideoSubtitleMatch;

    if (s_LocalizationMatches.empty() && !s_SubtitleMatch && !s_VideoSubtitleMatch) {
        ImGui::TextDisabled("No localization matches found.");
        return;
    }

    if (!s_LocalizationMatches.empty()) {
        RenderLOCRMatches();
    }

    if (s_SubtitleMatch) {
        RenderDLGEMatch();
    }

    if (s_VideoSubtitleMatch) {
        RenderRTLVMatch();
    }
}

void ScaleformInspector::RenderLOCRMatches() {
    const auto& s_Matches = m_SelectedTextFieldInfo.m_LocalizationMatches;

    if (!ImGui::TreeNodeEx(
        "LOCRMatches",
        ImGuiTreeNodeFlags_DefaultOpen,
        "LOCR matches (%zu)",
        s_Matches.size()
    )) {
        return;
    }

    for (size_t s_Index = 0; s_Index < s_Matches.size(); ++s_Index) {
        const auto& s_Match = s_Matches[s_Index];

        ImGui::PushID(static_cast<int32_t>(s_Index));

        if (s_Index > 0) {
            ImGui::Separator();
        }

        ImGui::Text(
            "Localization key: %s",
            s_Match.m_LocalizationKey.empty()
            ? "Unknown"
            : s_Match.m_LocalizationKey.c_str()
        );

        if (!s_Match.m_LocalizationKey.empty()) {
            UI::CopyButton("LocalizationKey", s_Match.m_LocalizationKey.c_str(), "Copy localization key");
        }

        if (s_Match.m_LocalizedTextListRuntimeResourceID.GetID() != -1) {
            const std::string s_ResourceID = UI::GetResourceIDDisplayString(
                s_Match.m_LocalizedTextListRuntimeResourceID
            );

            ImGui::TextWrapped("LOCR: %s", s_ResourceID.c_str());

            UI::CopyButton("LOCR", s_ResourceID.c_str(), "Copy LOCR resource ID");
        }
        else {
            ImGui::TextDisabled("LOCR: Unknown");
        }

        ImGui::PopID();
    }

    ImGui::TreePop();
}

void ScaleformInspector::RenderDLGEMatch() {
    if (!m_SelectedTextFieldInfo.m_SubtitleMatch) {
        return;
    }

    if (!ImGui::TreeNodeEx("DLGEMatch", ImGuiTreeNodeFlags_DefaultOpen, "DLGE match")) {
        return;
    }

    const auto& s_Match = *m_SelectedTextFieldInfo.m_SubtitleMatch;

    if (s_Match.m_DialogEventRuntimeResourceID.GetID() != -1) {
        const std::string s_ResourceID = UI::GetResourceIDDisplayString(
            s_Match.m_DialogEventRuntimeResourceID
        );

        ImGui::TextWrapped("DLGE: %s", s_ResourceID.c_str());

        UI::CopyButton("DLGE", s_ResourceID.c_str(), "Copy DLGE resource ID");
    }
    else {
        ImGui::TextDisabled("DLGE: Unknown");
    }

    if (s_Match.m_WavRuntimeResourceID.GetID() != -1) {
        const std::string s_ResourceID = UI::GetResourceIDDisplayString(
            s_Match.m_WavRuntimeResourceID
        );

        ImGui::TextWrapped("WAV: %s", s_ResourceID.c_str());

        UI::CopyButton("WAV", s_ResourceID.c_str(), "Copy WAV resource ID");
    }
    else {
        ImGui::TextDisabled("WAV: Unknown");
    }

    if (s_Match.m_FaceFXRuntimeResourceID.GetID() != -1) {
        const std::string s_ResourceID = UI::GetResourceIDDisplayString(
            s_Match.m_FaceFXRuntimeResourceID
        );

        ImGui::TextWrapped("FaceFX: %s", s_ResourceID.c_str());

        UI::CopyButton("FaceFX", s_ResourceID.c_str(), "Copy FaceFX resource ID");
    }
    else {
        ImGui::TextDisabled("FaceFX: Unknown");
    }

    ImGui::TreePop();
}

void ScaleformInspector::RenderRTLVMatch() {
    const auto& s_Match = *m_SelectedTextFieldInfo.m_VideoSubtitleMatch;

    if (!ImGui::TreeNodeEx("RTLVMatch", ImGuiTreeNodeFlags_DefaultOpen, "RTLV match")) {
        return;
    }

    if (s_Match.m_RuntimeLocalizedVideoRuntimeResourceID.GetID() != -1) {
        const auto s_ResourceID = UI::GetResourceIDDisplayString(
            s_Match.m_RuntimeLocalizedVideoRuntimeResourceID
        );

        ImGui::TextWrapped("RTLV: %s", s_ResourceID.c_str());
        UI::CopyButton("RTLV", s_ResourceID.c_str(), "Copy RTLV resource ID");
    }
    else {
        ImGui::TextDisabled("RTLV: Unknown");
    }

    if (s_Match.m_VideoRuntimeResourceID.GetID() != -1) {
        const auto s_ResourceID = UI::GetResourceIDDisplayString(
            s_Match.m_VideoRuntimeResourceID
        );

        ImGui::TextWrapped("Video: %s", s_ResourceID.c_str());
        UI::CopyButton("Video", s_ResourceID.c_str(), "Copy video resource ID");
    }
    else {
        ImGui::TextDisabled("Video: Unknown");
    }

    ImGui::TreePop();
}

void ScaleformInspector::RenderTextFieldProperties(GFx::TextField* p_TextField) {
    if (!p_TextField) {
        return;
    }

    if (!ImGui::CollapsingHeader("Text properties", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    auto* s_DocView = p_TextField->pDocument.pObject;

    GFx::FontManager* s_FontManager = nullptr;

    if (s_DocView && s_DocView->pFontManager.pObject) {
        s_FontManager = static_cast<GFx::FontManager*>(s_DocView->pFontManager.pObject);
    }

    if (s_DocView) {
        ImGui::Text("Text width: %u", s_DocView->TextWidth / 20);
        ImGui::Text("Text height: %u", s_DocView->TextHeight / 20);
        ImGui::Text("Max length: %u", s_DocView->MaxLength);

        auto* s_Document = s_DocView->pDocument.pObject;

        if (s_Document) {
            PendingTextFormatUpdate s_PendingTextUpdate{};
            PendingParagraphFormatUpdate s_PendingParagraphUpdate{};

            if (ImGui::TreeNode("Paragraph formatting")) {
                const auto& s_Paragraphs = s_Document->Paragraphs;

                Scaleform::UPInt s_ParagraphStart = 0;

                for (size_t s_Index = 0; s_Index < s_Paragraphs.Data.Size; ++s_Index) {
                    auto* s_Paragraph = s_Paragraphs.Data.Data[s_Index].pPara;

                    if (!s_Paragraph) {
                        continue;
                    }

                    const Scaleform::UPInt s_ParagraphLength = s_Paragraph->GetLength();
                    const Scaleform::UPInt s_ParagraphEnd = s_ParagraphStart + s_ParagraphLength;

                    ImGui::PushID(static_cast<int32_t>(s_Index));

                    if (ImGui::TreeNodeEx("Paragraph", 0, "Paragraph %zu", s_Index)) {
                        const auto& s_Ranges = s_Paragraph->FormatInfo.Ranges;

                        Scaleform::UPInt s_RangeStart = 0;
                        Scaleform::UPInt s_RangeEnd = 0;

                        RenderTextRangeSelector(
                            s_Paragraph,
                            s_ParagraphLength,
                            s_RangeStart,
                            s_RangeEnd
                        );

                        if (m_UseCustomTextRange) {
                            if (s_RangeStart < s_RangeEnd) {
                                auto* s_SelectedFormat = GetTextFormatAtPosition(
                                    s_Paragraph,
                                    s_RangeStart
                                );

                                if (s_SelectedFormat) {
                                    RenderTextFormatProperties(
                                        s_SelectedFormat,
                                        s_FontManager,
                                        p_TextField,
                                        s_Document,
                                        s_Paragraph,
                                        s_RangeStart,
                                        s_RangeEnd,
                                        s_PendingTextUpdate
                                    );
                                }
                                else {
                                    ImGui::TextDisabled("No text format available for selected range.");
                                }
                            }
                            else {
                                ImGui::TextDisabled("Select a non-empty text range.");
                            }
                        }
                        else
                        {
                            for (size_t s_RangeIndex = 0; s_RangeIndex < s_Ranges.Data.Size; ++s_RangeIndex) {
                                const auto& s_Range = s_Ranges.Data.Data[s_RangeIndex];

                                ImGui::PushID(static_cast<int32_t>(s_RangeIndex));

                                if (ImGui::TreeNode("Range", "Range %zu", s_RangeIndex)) {
                                    RenderTextFormatProperties(
                                        s_Range.Data.pObject,
                                        s_FontManager,
                                        p_TextField,
                                        s_Document,
                                        s_Paragraph,
                                        s_Range.Index,
                                        s_Range.Index + s_Range.Length,
                                        s_PendingTextUpdate
                                    );

                                    ImGui::TreePop();
                                }

                                ImGui::PopID();
                            }
                        }

                        if (s_Paragraph->pFormat.pObject) {
                            if (ImGui::TreeNode("Paragraph format")) {
                                RenderParagraphFormatProperties(
                                    s_Paragraph->pFormat.pObject,
                                    s_ParagraphStart,
                                    s_ParagraphEnd,
                                    s_PendingParagraphUpdate
                                );

                                ImGui::TreePop();
                            }
                        }

                        ImGui::TreePop();
                    }

                    ImGui::PopID();

                    s_ParagraphStart = s_ParagraphEnd;
                }

                ImGui::TreePop();
            }

            // Apply updates after rendering all paragraphs.
            // Text format first, because it may invalidate paragraph pointers.

            if (s_PendingTextUpdate.HasUpdate()) {
                ApplyPendingTextFormatUpdate(
                    p_TextField,
                    s_PendingTextUpdate
                );
            }

            if (s_PendingParagraphUpdate.m_HasUpdate) {
                Functions::Scaleform_Render_Text_DocView_SetParagraphFormat->Call(
                    s_DocView,
                    &s_PendingParagraphUpdate.m_Format,
                    s_PendingParagraphUpdate.m_StartPos,
                    s_PendingParagraphUpdate.m_EndPos
                );
            }
        }

        bool s_Selectable = IsSelectable(p_TextField);

        if (ImGui::Checkbox("Selectable", &s_Selectable))
        {
            Functions::Scaleform_GFx_TextField_SetSelectable->Call(
                p_TextField,
                s_Selectable
            );
        }

        bool s_HasBackground = (s_DocView->BackgroundColor & 0xFF000000) != 0;

        if (ImGui::Checkbox("Background", &s_HasBackground)) {
            SetBackground(p_TextField, s_HasBackground);
        }

        const uint32_t s_BackgroundColor = s_DocView->BackgroundColor;

        float s_BackgroundRGB[3] = {
            ((s_BackgroundColor >> 16) & 0xFF) / 255.f,
            ((s_BackgroundColor >> 8) & 0xFF) / 255.f,
            (s_BackgroundColor & 0xFF) / 255.f
        };

        if (ImGui::ColorEdit3("Background color", s_BackgroundRGB)) {
            const uint32_t s_NewColor =
                (static_cast<uint32_t>(s_BackgroundRGB[0] * 255.f) << 16) |
                (static_cast<uint32_t>(s_BackgroundRGB[1] * 255.f) << 8) |
                static_cast<uint32_t>(s_BackgroundRGB[2] * 255.f);

            SetBackgroundColor(p_TextField, s_NewColor);
        }

        bool s_HasBorder = (s_DocView->BorderColor & 0xFF000000) != 0;

        if (ImGui::Checkbox("Border", &s_HasBorder)) {
            SetBorder(p_TextField, s_HasBorder);
        }

        const uint32_t s_BorderColor = s_DocView->BorderColor;

        float s_BorderRGB[3] = {
            ((s_BorderColor >> 16) & 0xFF) / 255.f,
            ((s_BorderColor >> 8) & 0xFF) / 255.f,
            (s_BorderColor & 0xFF) / 255.f
        };

        if (ImGui::ColorEdit3("Border color", s_BorderRGB)) {
            const uint32_t s_NewColor =
                (static_cast<uint32_t>(s_BorderRGB[0] * 255.f) << 16) |
                (static_cast<uint32_t>(s_BorderRGB[1] * 255.f) << 8) |
                static_cast<uint32_t>(s_BorderRGB[2] * 255.f);

            SetBorderColor(p_TextField, s_NewColor);
        }

        if (ImGui::CollapsingHeader("Drop Shadow", ImGuiTreeNodeFlags_DefaultOpen)) {
            static bool s_HasShadow = false;
            static float s_Distance = 2.0f;
            static float s_Angle = 45.0f;
            static float s_BlurX = 2.0f;
            static float s_BlurY = 2.0f;
            static float s_Strength = 0.75f;
            static ImVec4 s_Color(0.f, 0.f, 0.f, 1.f);

            if (m_PreviousTextField != p_TextField) {
                m_PreviousTextField = p_TextField;

                float s_AngleRadians = 0.0f;
                uint32_t s_ColorValue = 0xFF000000;

                s_HasShadow = GetDropShadow(
                    p_TextField,
                    s_Distance,
                    s_AngleRadians,
                    s_BlurX,
                    s_BlurY,
                    s_Strength,
                    s_ColorValue
                );

                if (s_HasShadow) {
                    s_Angle = s_AngleRadians * (180.0f / std::numbers::pi_v<float>);
                    s_Color = ImGui::ColorConvertU32ToFloat4(s_ColorValue);
                }
                else {
                    s_Distance = 2.0f;
                    s_Angle = 45.0f;
                    s_BlurX = 2.0f;
                    s_BlurY = 2.0f;
                    s_Strength = 0.75f;
                    s_Color = ImVec4(0.f, 0.f, 0.f, 1.f);
                }
            }

            if (ImGui::Checkbox("Enabled##DropShadow", &s_HasShadow)) {
                if (s_HasShadow) {
                    SetDropShadow(
                        p_TextField,
                        s_Distance,
                        s_Angle * (std::numbers::pi_v<float> / 180.0f),
                        s_BlurX,
                        s_BlurY,
                        s_Strength,
                        ImGui::ColorConvertFloat4ToU32(s_Color)
                    );
                }
                else {
                    ClearDropShadow(p_TextField);
                }
            }

            ImGui::BeginDisabled(!s_HasShadow);

            bool s_Changed = false;

            s_Changed |= ImGui::DragFloat("Distance", &s_Distance, 0.1f, 0.f, 100.f);
            s_Changed |= ImGui::DragFloat("Angle", &s_Angle, 1.f, 0.f, 360.f);
            s_Changed |= ImGui::DragFloat("Blur X", &s_BlurX, 0.1f, 0.f, 100.f);
            s_Changed |= ImGui::DragFloat("Blur Y", &s_BlurY, 0.1f, 0.f, 100.f);
            s_Changed |= ImGui::DragFloat("Strength", &s_Strength, 0.01f, 0.f, 10.f);
            s_Changed |= ImGui::ColorEdit4("Color", &s_Color.x);

            ImGui::EndDisabled();

            if (s_Changed) {
                SetDropShadow(
                    p_TextField,
                    s_Distance,
                    s_Angle * (std::numbers::pi_v<float> / 180.0f),
                    s_BlurX,
                    s_BlurY,
                    s_Strength,
                    ImGui::ColorConvertFloat4ToU32(s_Color)
                );
            }
        }
    }
}

bool ScaleformInspector::RenderTextFormatProperties(
    Text::TextFormat* p_Format,
    GFx::FontManager* p_FontManager,
    GFx::TextField* p_TextField,
    Text::StyledText* p_StyledText,
    Text::Paragraph* p_Paragraph,
    Scaleform::UPInt p_StartPos,
    Scaleform::UPInt p_EndPos,
    PendingTextFormatUpdate& p_PendingUpdate
) {
    using TextFormat = Text::TextFormat;
    using Property = PendingTextFormatUpdate::Property;

    if (!p_Format) {
        ImGui::TextDisabled("No text format available.");
        return false;
    }

    const char* s_FontName = p_Format->FontList.ToCStr();

    if (p_FontManager && p_FontManager->pState) {
        auto* s_FontMap = p_FontManager->pState->pFontMap.pObject;

        if (s_FontMap && s_FontName && s_FontName[0]) {
            GFx::FontMap::MapEntry s_MapEntry{};

            Functions::Scaleform_String_String2->Call(&s_MapEntry.Name);

            if (Functions::Scaleform_GFx_FontMap_GetFontMapping->Call(
                s_FontMap,
                &s_MapEntry,
                s_FontName
            )) {
                ImGui::Text("Mapped font: %s", s_MapEntry.Name.ToCStr());
                ImGui::Text("Font scale factor: %.2f", s_MapEntry.ScaleFactor);
            }
        }
    }

    const uint8_t s_Flags = p_Format->FormatFlags;
    const uint16_t s_Mask = p_Format->PresentMask;

    const bool s_CanEdit =
        p_TextField &&
        p_Paragraph &&
        p_StyledText &&
        p_StyledText->pTextAllocator.pObject &&
        p_StartPos < p_EndPos;

    auto s_QueueUpdate = [&](Property p_Property) -> PendingTextFormatUpdate& {
        p_PendingUpdate.m_Property = p_Property;
        p_PendingUpdate.m_Paragraph = p_Paragraph;
        p_PendingUpdate.m_StartPos = p_StartPos;
        p_PendingUpdate.m_EndPos = p_EndPos;

        return p_PendingUpdate;
        };

    bool s_AnyChanged = false;

    if (s_Mask & TextFormat::PresentMask_FontList) {
        ImGui::Text("Font: %s", s_FontName ? s_FontName : "");
    }

    if (s_Mask & TextFormat::PresentMask_FontSize) {
        float s_FontSize = p_Format->FontSize / 20.f;

        ImGui::BeginDisabled(!s_CanEdit);

        const bool s_Changed = ImGui::DragFloat(
            "Font size",
            &s_FontSize,
            0.1f,
            0.f,
            3276.75f,
            "%.1f"
        );

        ImGui::EndDisabled();

        if (s_Changed && s_CanEdit) {
            s_FontSize = std::clamp(s_FontSize, 0.f, 3276.75f);

            auto& s_Update = s_QueueUpdate(Property::FontSize);

            s_Update.m_FontSize = static_cast<uint16_t>(s_FontSize * 20.f);

            s_AnyChanged = true;
        }
    }

    if (s_Mask & TextFormat::PresentMask_Color) {
        const uint32_t s_Color = p_Format->ColorV;

        float s_RGBA[4] = {
            ((s_Color >> 16) & 0xFF) / 255.f,
            ((s_Color >> 8) & 0xFF) / 255.f,
            (s_Color & 0xFF) / 255.f,
            ((s_Color >> 24) & 0xFF) / 255.f
        };

        ImGui::BeginDisabled(!s_CanEdit);

        const bool s_Changed = ImGui::ColorEdit4("Text color", s_RGBA);

        ImGui::EndDisabled();

        if (s_Changed && s_CanEdit) {
            const auto s_ToByte = [](float p_Value) -> uint32_t {
                return static_cast<uint32_t>(std::clamp(p_Value, 0.f, 1.f) * 255.f + 0.5f);
                };

            const uint32_t s_NewColor =
                (s_ToByte(s_RGBA[3]) << 24) |
                (s_ToByte(s_RGBA[0]) << 16) |
                (s_ToByte(s_RGBA[1]) << 8) |
                s_ToByte(s_RGBA[2]);

            auto& s_Update = s_QueueUpdate(Property::Color);

            s_Update.m_Color = s_NewColor;

            s_AnyChanged = true;
        }
    }

    if (s_Mask & TextFormat::PresentMask_LetterSpacing) {
        float s_LetterSpacing = p_Format->LetterSpacing / 20.f;

        ImGui::BeginDisabled(!s_CanEdit);

        const bool s_Changed = ImGui::DragFloat(
            "Letter spacing",
            &s_LetterSpacing,
            0.05f,
            -100.f,
            100.f
        );

        ImGui::EndDisabled();

        if (s_Changed && s_CanEdit) {
            s_LetterSpacing = std::clamp(s_LetterSpacing, -100.f, 100.f);

            auto& s_Update = s_QueueUpdate(Property::LetterSpacing);

            s_Update.m_LetterSpacing = s_LetterSpacing * 20.f;

            s_AnyChanged = true;
        }
    }

    auto s_DrawFlag = [&](
        const char* p_Label,
        uint16_t p_Mask,
        uint8_t p_Flag,
        Property p_Property
        ) {
            if (!(s_Mask & p_Mask)) {
                return;
            }

            bool s_Enabled = (s_Flags & p_Flag) != 0;

            ImGui::BeginDisabled(!s_CanEdit);

            const bool s_Changed = ImGui::Checkbox(p_Label, &s_Enabled);

            ImGui::EndDisabled();

            if (s_Changed && s_CanEdit) {
                auto& s_Update = s_QueueUpdate(p_Property);

                s_Update.m_Enabled = s_Enabled;

                s_AnyChanged = true;
            }
        };

    s_DrawFlag(
        "Bold",
        TextFormat::PresentMask_Bold,
        TextFormat::Format_Bold,
        Property::Bold
    );

    s_DrawFlag(
        "Italic",
        TextFormat::PresentMask_Italic,
        TextFormat::Format_Italic,
        Property::Italic
    );

    s_DrawFlag(
        "Underline",
        TextFormat::PresentMask_Underline,
        TextFormat::Format_Underline,
        Property::Underline
    );

    s_DrawFlag(
        "Kerning",
        TextFormat::PresentMask_Kerning,
        TextFormat::Format_Kerning,
        Property::Kerning
    );

    return s_AnyChanged;
}

bool ScaleformInspector::RenderParagraphFormatProperties(
    const Text::ParagraphFormat* p_Format,
    Scaleform::UPInt p_StartPos,
    Scaleform::UPInt p_EndPos,
    PendingParagraphFormatUpdate& p_PendingUpdate
) {
    if (!p_Format) {
        return false;
    }

    Text::ParagraphFormat s_Format{};
    s_Format.RefCount = 1;

    bool s_Changed = false;

    int s_Alignment = (p_Format->PresentMask >> 9) & 3;

    if (ImGui::Combo("Alignment", &s_Alignment, "Left\0Right\0Justify\0Center\0")) {
        s_Format.PresentMask = static_cast<uint16_t>(0x0001 | ((s_Alignment & 3) << 9));
        s_Changed = true;
    }

    int s_LeftMargin = p_Format->LeftMargin;

    if (ImGui::InputInt("Left Margin", &s_LeftMargin) && !s_Changed) {
        s_Format.LeftMargin = static_cast<uint16_t>(std::clamp(s_LeftMargin, 0, 65535));
        s_Format.PresentMask = 0x0010;
        s_Changed = true;
    }

    int s_RightMargin = p_Format->RightMargin;

    if (ImGui::InputInt("Right Margin", &s_RightMargin) && !s_Changed) {
        s_Format.RightMargin = static_cast<uint16_t>(std::clamp(s_RightMargin, 0, 65535));
        s_Format.PresentMask = 0x0020;
        s_Changed = true;
    }

    int s_Indent = p_Format->Indent;

    if (ImGui::InputInt("Indent", &s_Indent) && !s_Changed) {
        s_Format.Indent = static_cast<int16_t>(std::clamp(s_Indent, -32768, 32767));
        s_Format.PresentMask = 0x0004;
        s_Changed = true;
    }

    int s_BlockIndent = p_Format->BlockIndent;

    if (ImGui::InputInt("Block Indent", &s_BlockIndent) && !s_Changed) {
        s_Format.BlockIndent = static_cast<uint16_t>(std::clamp(s_BlockIndent, 0, 65535));
        s_Format.PresentMask = 0x0002;
        s_Changed = true;
    }

    int s_Leading = p_Format->Leading;

    if (ImGui::InputInt("Leading", &s_Leading) && !s_Changed) {
        s_Format.Leading = static_cast<int16_t>(std::clamp(s_Leading, -32768, 32767));
        s_Format.PresentMask = 0x0008;
        s_Changed = true;
    }

    if (s_Changed) {
        p_PendingUpdate.m_Format = s_Format;
        p_PendingUpdate.m_StartPos = p_StartPos;
        p_PendingUpdate.m_EndPos = p_EndPos;
        p_PendingUpdate.m_HasUpdate = true;
    }

    return s_Changed;
}

void ScaleformInspector::RenderTextRangeSelector(
    Text::Paragraph* p_Paragraph,
    Scaleform::UPInt p_ParagraphLength,
    Scaleform::UPInt& p_StartPos,
    Scaleform::UPInt& p_EndPos
) {
    const int s_Length = static_cast<int32_t>(std::min(p_ParagraphLength, static_cast<Scaleform::UPInt>(INT_MAX)));

    if (m_RangeParagraph != p_Paragraph) {
        m_RangeParagraph = p_Paragraph;
        m_UseCustomTextRange = false;
        m_TextRangeStart = 0;
        m_TextRangeEnd = s_Length;
    }

    ImGui::Checkbox("Custom range", &m_UseCustomTextRange);

    if (m_UseCustomTextRange) {
        ImGui::SetNextItemWidth(160.f);
        ImGui::InputInt("Start", &m_TextRangeStart);

        ImGui::SetNextItemWidth(160.f);
        ImGui::InputInt("End", &m_TextRangeEnd);

        m_TextRangeStart = std::clamp(m_TextRangeStart, 0, s_Length);
        m_TextRangeEnd = std::clamp(m_TextRangeEnd, m_TextRangeStart, s_Length);
    }

    p_StartPos = m_UseCustomTextRange ? static_cast<Scaleform::UPInt>(m_TextRangeStart) : 0;
    p_EndPos = m_UseCustomTextRange ? static_cast<Scaleform::UPInt>(m_TextRangeEnd) : p_ParagraphLength;
}

template <typename T>
void ScaleformInspector::ApplyTextFormat(
    GFx::TextField* p_TextField,
    Text::Paragraph* p_Paragraph,
    Scaleform::UPInt p_StartPos,
    Scaleform::UPInt p_EndPos,
    T&& p_Update
) {
    if (!p_TextField || !p_Paragraph || p_StartPos >= p_EndPos) {
        return;
    }

    auto* s_DocView = p_TextField->pDocument.pObject;

    if (!s_DocView) {
        return;
    }

    alignas(Text::TextFormat) std::byte s_Storage[sizeof(Text::TextFormat)];
    auto* s_Format = reinterpret_cast<Text::TextFormat*>(s_Storage);

    Functions::Scaleform_Render_Text_TextFormat_TextFormat->Call(s_Format, nullptr);

    p_Update(s_Format);

    Functions::Scaleform_Render_Text_DocView_SetTextFormat->Call(
        s_DocView,
        s_Format,
        p_Paragraph->StartIndex + p_StartPos,
        p_Paragraph->StartIndex + p_EndPos
    );

    p_TextField->Flags |= GFx::TextField::Flags_NeedUpdateLayout;

    auto* s_RenderNode = Functions::Scaleform_GFx_DisplayObjectBase_GetRenderNode->Call(p_TextField);

    if (s_RenderNode) {
        Functions::Scaleform_Render_TreeText_NotifyLayoutChanged->Call(
            static_cast<Render::TreeText*>(s_RenderNode)
        );
    }

    Functions::Scaleform_Render_Text_TextFormat_Dtor->Call(s_Format);
}

void ScaleformInspector::ApplyPendingTextFormatUpdate(
    GFx::TextField* p_TextField,
    const PendingTextFormatUpdate& p_Update
) {
    using Property = PendingTextFormatUpdate::Property;

    if (!p_TextField ||
        !p_Update.HasUpdate() ||
        !p_Update.m_Paragraph) {
        return;
    }

    const auto s_Property = p_Update.m_Property;

    ApplyTextFormat(
        p_TextField,
        p_Update.m_Paragraph,
        p_Update.m_StartPos,
        p_Update.m_EndPos,
        [&](auto* p_NewFormat) {
            switch (s_Property) {
                case Property::FontSize:
                    p_NewFormat->FontSize = p_Update.m_FontSize;
                    p_NewFormat->PresentMask = 0x8;
                    break;

                case Property::Color:
                    p_NewFormat->ColorV = p_Update.m_Color;
                    p_NewFormat->PresentMask = 0x1;
                    break;

                case Property::LetterSpacing:
                    p_NewFormat->LetterSpacing = p_Update.m_LetterSpacing;
                    p_NewFormat->PresentMask = 0x2;
                    break;

                case Property::Bold:
                    p_NewFormat->FormatFlags = p_Update.m_Enabled ? 0x1 : 0;
                    p_NewFormat->PresentMask = 0x10;
                    break;

                case Property::Italic:
                    p_NewFormat->FormatFlags = p_Update.m_Enabled ? 0x2 : 0;
                    p_NewFormat->PresentMask = 0x20;
                    break;

                case Property::Underline:
                    p_NewFormat->FormatFlags = p_Update.m_Enabled ? 0x4 : 0;
                    p_NewFormat->PresentMask = 0x40;
                    break;

                case Property::Kerning:
                    p_NewFormat->FormatFlags = p_Update.m_Enabled ? 0x8 : 0;
                    p_NewFormat->PresentMask = 0x80;
                    break;

                case Property::None:
                    break;
            }
        }
    );
}

Text::TextFormat* ScaleformInspector::GetTextFormatAtPosition(
    Text::Paragraph* p_Paragraph,
    Scaleform::UPInt p_Position
) {
    if (!p_Paragraph) {
        return nullptr;
    }

    const auto& s_Ranges = p_Paragraph->FormatInfo.Ranges;

    for (size_t s_Index = 0; s_Index < s_Ranges.Data.Size; ++s_Index) {
        const auto& s_Range = s_Ranges.Data.Data[s_Index];

        const Scaleform::UPInt s_Start = s_Range.Index;
        const Scaleform::UPInt s_End = s_Start + s_Range.Length;

        if (p_Position >= s_Start && p_Position < s_End) {
            return s_Range.Data.pObject;
        }
    }

    return nullptr;
}

void ScaleformInspector::SetBackground(GFx::TextField* p_TextField, bool p_Enabled) {
    auto* s_DocView = p_TextField->pDocument.pObject;

    s_DocView->BackgroundColor =
        (s_DocView->BackgroundColor & 0x00FFFFFF) |
        (p_Enabled ? 0xFF000000 : 0);

    auto* s_RenderNode = static_cast<Render::TreeText*>(
        Functions::Scaleform_GFx_DisplayObjectBase_GetRenderNode->Call(p_TextField)
        );

    Functions::Scaleform_Render_TreeText_NotifyLayoutChanged->Call(s_RenderNode);
}

void ScaleformInspector::SetBackgroundColor(GFx::TextField* p_TextField, uint32_t p_RGB) {
    auto* s_DocView = p_TextField->pDocument.pObject;

    s_DocView->BackgroundColor =
        (s_DocView->BackgroundColor & 0xFF000000) |
        (p_RGB & 0x00FFFFFF);

    auto* s_RenderNode = static_cast<Render::TreeText*>(
        Functions::Scaleform_GFx_DisplayObjectBase_GetRenderNode->Call(p_TextField)
        );

    Functions::Scaleform_Render_TreeText_NotifyLayoutChanged->Call(s_RenderNode);
}

void ScaleformInspector::SetBackgroundColor(GFx::TextField* p_TextField, const Render::Color* p_Color) {
    p_TextField->pDocument.pObject->BackgroundColor = p_Color->Raw;

    auto* s_RenderNode = static_cast<Render::TreeText*>(
        Functions::Scaleform_GFx_DisplayObjectBase_GetRenderNode->Call(p_TextField)
        );

    Functions::Scaleform_Render_TreeText_NotifyLayoutChanged->Call(s_RenderNode);
}

void ScaleformInspector::SetBorder(GFx::TextField* p_TextField, bool p_Enabled) {
    auto* s_DocView = p_TextField->pDocument.pObject;

    s_DocView->BorderColor =
        (s_DocView->BorderColor & 0x00FFFFFF) |
        (p_Enabled ? 0xFF000000 : 0);

    auto* s_RenderNode = static_cast<Render::TreeText*>(
        Functions::Scaleform_GFx_DisplayObjectBase_GetRenderNode->Call(p_TextField)
        );

    Functions::Scaleform_Render_TreeText_NotifyLayoutChanged->Call(s_RenderNode);
}

void ScaleformInspector::SetBorderColor(GFx::TextField* p_TextField, uint32_t p_RGB) {
    auto* s_DocView = p_TextField->pDocument.pObject;

    s_DocView->BorderColor =
        (s_DocView->BorderColor & 0xFF000000) |
        (p_RGB & 0x00FFFFFF);

    auto* s_RenderNode = static_cast<Render::TreeText*>(
        Functions::Scaleform_GFx_DisplayObjectBase_GetRenderNode->Call(p_TextField)
        );

    Functions::Scaleform_Render_TreeText_NotifyLayoutChanged->Call(s_RenderNode);
}

void ScaleformInspector::SetBorderColor(GFx::TextField* p_TextField, const Render::Color* p_Color) {
    p_TextField->pDocument.pObject->BorderColor = p_Color->Raw;

    auto* s_RenderNode = static_cast<Render::TreeText*>(
        Functions::Scaleform_GFx_DisplayObjectBase_GetRenderNode->Call(p_TextField)
        );

    Functions::Scaleform_Render_TreeText_NotifyLayoutChanged->Call(s_RenderNode);
}

bool ScaleformInspector::GetDropShadow(
    GFx::TextField* p_TextField,
    float& p_Distance,
    float& p_Angle,
    float& p_BlurX,
    float& p_BlurY,
    float& p_Strength,
    uint32_t& p_Color
) {
    if (!p_TextField) {
        return false;
    }

    const auto* s_Filters = p_TextField->GetFilters();

    if (!s_Filters) {
        return false;
    }

    for (const auto& s_Filter : s_Filters->Filters) {
        if (!s_Filter.pObject || s_Filter.pObject->Type != Render::FilterType::Filter_Shadow) {
            continue;
        }

        const auto* s_Shadow = static_cast<const Render::ShadowFilter*>(s_Filter.pObject);

        p_Distance = s_Shadow->Distance / 20.0f;
        p_Angle = s_Shadow->Angle;
        p_BlurX = s_Shadow->Params.BlurX / 20.0f;
        p_BlurY = s_Shadow->Params.BlurY / 20.0f;
        p_Strength = s_Shadow->Params.Strength;
        p_Color = s_Shadow->Params.Colors[0].Raw;

        return true;
    }

    return false;
}


bool ScaleformInspector::SetDropShadow(
    GFx::TextField* p_TextField,
    float p_Distance,
    float p_Angle,
    float p_BlurX,
    float p_BlurY,
    float p_Strength,
    uint32_t p_Color
) {
    if (!p_TextField) {
        return false;
    }

    const auto* s_ExistingFilters = p_TextField->GetFilters();
    auto* s_Heap = *Globals::GlobalHeap;

    if (!s_Heap) {
        return false;
    }

    const Scaleform::AllocInfo s_AllocInfo{ static_cast<int32_t>(Scaleform::StatBasicValues::Stat_Default_Mem) };

    auto* s_NewFilters = static_cast<Render::FilterSet*>(s_Heap->AllocAutoHeap(
        p_TextField,
        sizeof(Render::FilterSet),
        &s_AllocInfo
    ));

    if (!s_NewFilters) {
        return false;
    }

    Functions::Scaleform_Render_FilterSet_FilterSet->Call(s_NewFilters, nullptr);

    Render::BlurFilterParams s_Params{};
    s_Params.Mode = 1;
    s_Params.Passes = 1;
    s_Params.BlurX = p_BlurX * 20.0f;
    s_Params.BlurY = p_BlurY * 20.0f;
    s_Params.Strength = p_Strength;
    s_Params.Colors[0].Raw = p_Color;

    if (s_ExistingFilters) {
        for (const auto& s_Filter : s_ExistingFilters->Filters) {
            if (!s_Filter.pObject || s_Filter.pObject->Type != Render::FilterType::Filter_Shadow) {
                continue;
            }

            const auto* s_ExistingShadow = static_cast<const Render::ShadowFilter*>(s_Filter.pObject);

            s_Params.Mode = s_ExistingShadow->Params.Mode;
            s_Params.Passes = s_ExistingShadow->Params.Passes;
            s_Params.Colors[1] = s_ExistingShadow->Params.Colors[1];
            s_Params.Gradient = s_ExistingShadow->Params.Gradient;

            break;
        }
    }

    auto* s_Shadow = static_cast<Render::ShadowFilter*>(s_Heap->AllocAutoHeap(
        p_TextField,
        sizeof(Render::ShadowFilter),
        &s_AllocInfo
    ));

    if (!s_Shadow) {
        s_NewFilters->Release();
        return false;
    }

    Functions::Scaleform_Render_BlurFilterImpl_BlurFilterImpl->Call(
        s_Shadow,
        Render::FilterType::Filter_Shadow,
        &s_Params
    );

    *reinterpret_cast<void**>(s_Shadow) = Globals::Scaleform_Render_ShadowFilter_vtbl;

    s_Shadow->Angle = p_Angle;
    s_Shadow->Distance = p_Distance * 20.0f;

    s_Shadow->Params.Offset.x = std::cos(p_Angle) * s_Shadow->Distance;
    s_Shadow->Params.Offset.y = std::sin(p_Angle) * s_Shadow->Distance;

    bool s_ReplacedShadow = false;

    if (s_ExistingFilters) {
        for (const auto& s_Filter : s_ExistingFilters->Filters) {
            if (!s_Filter.pObject) {
                continue;
            }

            if (s_Filter.pObject->Type == Render::FilterType::Filter_Shadow && !s_ReplacedShadow) {
                Functions::Scaleform_Render_FilterSet_AddFilter->Call(s_NewFilters, s_Shadow);
                s_ReplacedShadow = true;
            }
            else {
                Functions::Scaleform_Render_FilterSet_AddFilter->Call(s_NewFilters, s_Filter.pObject);
            }
        }
    }

    if (!s_ReplacedShadow) {
        Functions::Scaleform_Render_FilterSet_AddFilter->Call(s_NewFilters, s_Shadow);
    }

    p_TextField->SetFilters(s_NewFilters);

    s_Shadow->Release();
    s_NewFilters->Release();

    return true;
}


bool ScaleformInspector::ClearDropShadow(GFx::TextField* p_TextField) {
    if (!p_TextField) {
        return false;
    }

    const auto* s_ExistingFilters = p_TextField->GetFilters();

    if (!s_ExistingFilters) {
        return false;
    }

    bool s_HasShadow = false;

    for (const auto& s_Filter : s_ExistingFilters->Filters) {
        if (s_Filter.pObject && s_Filter.pObject->Type == Render::FilterType::Filter_Shadow) {
            s_HasShadow = true;
            break;
        }
    }

    if (!s_HasShadow) {
        return false;
    }

    auto* s_Heap = *Globals::GlobalHeap;

    if (!s_Heap) {
        return false;
    }

    const Scaleform::AllocInfo s_AllocInfo{ static_cast<int32_t>(Scaleform::StatBasicValues::Stat_Default_Mem) };

    auto* s_NewFilters = static_cast<Render::FilterSet*>(s_Heap->AllocAutoHeap(
        p_TextField,
        sizeof(Render::FilterSet),
        &s_AllocInfo
    ));

    if (!s_NewFilters) {
        return false;
    }

    Functions::Scaleform_Render_FilterSet_FilterSet->Call(s_NewFilters, nullptr);

    for (const auto& s_Filter : s_ExistingFilters->Filters) {
        if (s_Filter.pObject && s_Filter.pObject->Type != Render::FilterType::Filter_Shadow) {
            Functions::Scaleform_Render_FilterSet_AddFilter->Call(s_NewFilters, s_Filter.pObject);
        }
    }

    p_TextField->SetFilters(s_NewFilters);
    s_NewFilters->Release();

    return true;
}

bool ScaleformInspector::IsSelectable(GFx::TextField* p_TextField) {
    if (p_TextField->pDocument.pObject->pEditorKit.pObject) {
        return (
            static_cast<GFx::Text::EditorKit*>(p_TextField->pDocument.pObject->pEditorKit.pObject)->Flags & 0x02
            ) != 0;
    }

    return (p_TextField->pDef.pObject->Flags & 0x20) != 0;
}

void ScaleformInspector::CacheDialogPlaybackInfo(
    ISubtitledPlayer* p_Player,
    ZDialogEventData* p_EventData,
    const ZPlayingSoundPtr& p_PlayingSound,
    const SAudioMarkerData& p_MarkerData
) {
    if (!p_EventData ||
        p_PlayingSound.m_nHandle != p_MarkerData.m_PlayingID ||
        p_MarkerData.m_nPos != 0 ||
        !p_MarkerData.m_pLabel ||
        p_MarkerData.m_nLabelLength == 0) {
        return;
    }

    const auto s_ItemIndex = p_EventData->GetIndexOfWavFileItemForLabel(
        ZString::AllocateFromCStr(p_MarkerData.m_pLabel)
    );

    if (!s_ItemIndex.IsValid()) {
        return;
    }

    const auto* s_WavFileItem = p_EventData->GetWavFileItem(s_ItemIndex);

    m_DialogPlaybackInfo.insert_or_assign(
        p_Player,
        DialogPlaybackInfo{
            .m_PlayingSound = p_PlayingSound,
            .m_WavRuntimeResourceID = s_WavFileItem->m_ridWav,
            .m_FaceFXRuntimeResourceID = s_WavFileItem->m_ridFaceFX,
        }
        );
}

DEFINE_PLUGIN_DETOUR(ScaleformInspector, bool, OnLoadScene, ZEntitySceneContext*, SSceneInitParameters& parameters) {
    m_IsSceneLoading.store(true);

    return { HookAction::Continue() };
}

DEFINE_PLUGIN_DETOUR(ScaleformInspector, void, OnClearScene, ZEntitySceneContext* th, bool p_FullyUnloadScene) {
    m_SelectedObject = nullptr;
    m_SelectedMovie = nullptr;
    m_HoveredObject = nullptr;
    m_HoveredMovie = nullptr;

    m_ScrollToSelectedObject = false;

    m_HitTestCandidates.clear();
    m_HitTestIndex = 0;
    m_LastHitTestPosition = {};
    m_PreviousHitTestMousePosition = {};

    m_RangeParagraph = nullptr;
    m_TextRangeStart = 0;
    m_TextRangeEnd = 0;

    m_PreviousTextField = nullptr;
    m_HasShadow = false;

    m_LastLocalizationObject = nullptr;
    m_SelectedTextFieldInfo = {};

    m_DialogPlaybackInfo.clear();

    return { HookAction::Continue() };
}

DEFINE_PLUGIN_DETOUR(ScaleformInspector, void, ZLevelManager_StartGame, ZLevelManager* th) {
    m_IsSceneLoading.store(false);

    return { HookAction::Continue() };
}

DEFINE_PLUGIN_DETOUR(
    ScaleformInspector,
    void,
    ZDialogEventEntity_OnWavFilenameMarker,
    ZDialogEventEntity* th,
    const SAudioMarkerData& data
) {
    CacheDialogPlaybackInfo(
        static_cast<ISubtitledPlayer*>(th),
        th->m_pEventResource.GetResource(),
        th->m_PlayingSound,
        data
    );

    return { HookAction::Continue() };
}

DEFINE_PLUGIN_DETOUR(
    ScaleformInspector,
    void,
    ZDialogEventPlayer_OnMarker,
    ZDialogEventPlayer* th,
    const SAudioMarkerData& data
) {
    CacheDialogPlaybackInfo(
        static_cast<ISubtitledPlayer*>(th),
        th->m_pEventData,
        th->m_PlayingSound,
        data
    );

    return { HookAction::Continue() };
}

DEFINE_ZHM_PLUGIN(ScaleformInspector);
