#pragma once

#include "PrimitiveEditor.h"

struct undo_context;

#define POPUP_STRING_LENGTH (2048)

class Editor
{
public:
    void OnKeyEvent(int key, int action, uint32_t mods);
    void OnMouseMove(vec2 pos);
    void OnMouseButton(int button, int action, uint32_t mods);
    void Draw(struct renderer* context);
    void DebugInterface(struct mu_Context* gui_context);
    void UserInterface(struct mu_Context* gui_context);

    void Init(aabb zone, const char* folder_path);
    void New();
    void Load();
    void Save();
    void Copy();
    void Paste();
    void Undo();
    void Delete();
    void Terminate();

    bool IsDebugWindowOpen() const {return m_WindowDebugOpen == 1;}

    float GetSmoothBlend() const {return m_PrimitiveEditor.GetSmoothBlend();}
    void SetSmoothBlend(float value) {m_PrimitiveEditor.SetSmoothBlend(value);}
    float GetAlphaValue() const {return m_PrimitiveEditor.GetAlphaValue();}
    void SetAlphaValue(float value) {m_PrimitiveEditor.SetAlphaValue(value);}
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

private:
    enum MenuBarState
    {
        MenuBar_None,
        MenuBar_File,
        MenuBar_Edit,
        MenuBar_Options
    };

    void Popup(const char* title, const char* message);
    void MenuBar(struct mu_Context* gui_context);

private:
    PrimitiveEditor m_PrimitiveEditor;
    aabb m_Zone;
    aabb m_ExternalZone;
    vec2 m_PopupCoord;
    vec2 m_PopupHalfSize;
    EditorInterface* m_pActiveEditor {nullptr};
    struct undo_context* m_pUndoContext;

    // menubar
    MenuBarState m_MenuBarState;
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
    char m_PopupMessage[POPUP_STRING_LENGTH];
};

