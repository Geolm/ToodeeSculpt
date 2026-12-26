#pragma once

//----------------------------------------------------------------------------------------------------------------------------
class MouseCursors
{
public:
    enum CursorType
    {
        Arrow = 0,
        IBeam = 1,
        CrossHair = 2,
        Hand = 3,
        HResize = 4,
        VResize = 5,
        ResizeAll = 6,
        Count = 7
    };

    static void Set(CursorType cursor);
    static void Default();
};
