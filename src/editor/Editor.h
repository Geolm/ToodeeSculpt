#pragma once

#include "PrimitiveEditor.h"
#ifdef __cplusplus
#define SVDEF extern "C"
#endif
#include "../../third_party/sv.h"
#include "../system/undo.h"

#define POPUP_STRING_LENGTH (2048)

class Editor
{
public:
    void OnKeyEvent(int key, int action, uint32_t mods);
    void OnMouseMove(vec2 pos);
    void OnMouseButton(int button, int action, uint32_t mods);
    void Draw(struct renderer* context);

    void Init(aabb zone, const char* folder_path);
    void New();
    void Load();
    void Save();
    void Export() {m_PrimitiveEditor.Export();}
    void Copy();
    void Paste();
    void Undo();
    void Delete();
    void Terminate();

    float GetSmoothBlend() const {return m_PrimitiveEditor.GetSmoothBlend();}
    void SetSmoothBlend(float value) {m_PrimitiveEditor.SetSmoothBlend(value);}
    bool GetGlobalOutline() const {return m_PrimitiveEditor.GetGlobalOutline();}
    void SetGlobalOutline(bool enabled) {m_PrimitiveEditor.SetGlobalOutline(enabled);}
    void CommitScene() {m_PrimitiveEditor.UndoSnapshot();}
    bool IsIdle() const {return m_PrimitiveEditor.IsIdle();}
    bool HasSelection() const {return m_PrimitiveEditor.HasSelection();}
    void StartNewShape(primitive_shape shape) {m_PrimitiveEditor.StartNewShape(shape);}
    void StartScale() {m_PrimitiveEditor.StartScale();}
    void StartRotate() {m_PrimitiveEditor.StartRotate();}
    void MoveLayerUp() {m_PrimitiveEditor.MoveLayerUp();}
    void MoveLayerDown() {m_PrimitiveEditor.MoveLayerDown();}

    uint32_t GetPrimitiveCount() const {return m_PrimitiveEditor.GetPrimitiveCount();}
    uint32_t GetSelectedIndex() const {return m_PrimitiveEditor.GetSelectedIndex();}
    void SelectIndex(uint32_t index) {m_PrimitiveEditor.SelectIndex(index);}
    primitive* GetSelectedPrimitive() {return m_PrimitiveEditor.GetSelectedPrimitive();}
    void CommitSelected() {m_PrimitiveEditor.CommitSelected();}

    bool GetSnapToGrid() const {return m_SnapToGrid != 0;}
    void SetSnapToGrid(bool enabled) {m_SnapToGrid = enabled ? 1 : 0; m_PrimitiveEditor.SetSnapToGrid(enabled);}
    bool GetShowGrid() const {return m_ShowGrid != 0;}
    void SetShowGrid(bool enabled) {m_ShowGrid = enabled ? 1 : 0;}
    float GetGridSubdivision() const {return m_GridSubdivision;}
    void SetGridSubdivision(float value) {m_GridSubdivision = value; m_PrimitiveEditor.SetGridSubdivision(value);}
    bool GetCullingDebug() const {return m_CullingDebug != 0;}
    void SetCullingDebug(bool enabled) {m_CullingDebug = enabled ? 1 : 0;}
    bool GetAABBDebug() const {return m_AABBDebug != 0;}
    void SetAABBDebug(bool enabled) {m_AABBDebug = enabled ? 1 : 0; m_PrimitiveEditor.SetAABBDebug(enabled);}
    bool IsDebugSectionOpen() const {return m_WindowDebugOpen == 1;}
    void SetDebugSectionOpen(bool enabled) {m_WindowDebugOpen = enabled ? 1 : 0;}

    bool IsPopupOpen() const {return m_PopupOpen;}
    String_View GetPopupTitle() const {return sv_from_parts(m_PopupTitle, m_PopupTitleLength);}
    String_View GetPopupMessage() const {return sv_from_parts(m_PopupMessage, m_PopupMessageLength);}
    void DismissPopup() {m_PopupOpen = false;}

    float GetUndoBufferUsage();
    float GetUndoStatesUsage();
    uint32_t GetUndoNumStates() const {return undo_get_num_states(m_pUndoContext);}

private:
    void Popup(const char* title, const char* message);

private:
    PrimitiveEditor m_PrimitiveEditor;
    aabb m_Zone;
    aabb m_ExternalZone;
    EditorInterface* m_pActiveEditor {nullptr};
    struct undo_context* m_pUndoContext;

    int m_SnapToGrid;
    int m_ShowGrid;
    float m_GridSubdivision;
    int m_CullingDebug;
    int m_AABBDebug;
    int m_LogLevel;
    int m_LogLevelCombo;
    int m_WindowDebugOpen;

    // load/save
    const char* m_pFolderPath;

    // popup
    bool m_PopupOpen;
    char m_PopupTitle[POPUP_STRING_LENGTH];
    uint32_t m_PopupTitleLength;
    char m_PopupMessage[POPUP_STRING_LENGTH];
    uint32_t m_PopupMessageLength;
};
