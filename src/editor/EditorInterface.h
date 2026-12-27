#pragma once

#include "../system/vec2.h"

struct renderer;

class EditorInterface
{
public:
    EditorInterface() {}
    virtual ~EditorInterface() {}

    virtual void OnKeyEvent(int key, int action, uint32_t mods) = 0;
    virtual void OnMouseMove(vec2 pos) = 0;
    virtual void OnMouseButton(int button, int action, uint32_t mods) = 0;
    virtual void Draw(struct renderer* context) = 0;

    virtual void Copy() = 0;
    virtual void Paste() = 0;
    virtual void Undo() = 0;
    virtual void Delete() = 0;
};
