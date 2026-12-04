// SPDX-License-Identifier: MIT
#include "ftimer.h"
#include "render_state.h"

int main()
{
    RenderState initial = {0};
    if (!Render_State_Is(initial)) return 1;

    // Distinct addresses make an alias between any two surface slots observable.
    int tokens[6];
    RenderState state = {17, reinterpret_cast<Surface *>(&tokens[0]),
        reinterpret_cast<DSurface *>(&tokens[1]), reinterpret_cast<DSurface *>(&tokens[2]),
        reinterpret_cast<Surface *>(&tokens[3]), reinterpret_cast<Surface *>(&tokens[4]),
        reinterpret_cast<Surface *>(&tokens[5])};
    Set_Render_State(state);
    if (Frame != state.frame || LogicalSurface != state.logical
        || CompositeSurface != state.composite || SidebarSurface != state.sidebar
        || VisibleSurface != state.visible || HiddenSurface != state.hidden
        || AlternateSurface != state.alternate) return 2;

    Frame = 0;
    LogicalSurface = 0;
    CompositeSurface = 0;
    SidebarSurface = 0;
    VisibleSurface = 0;
    HiddenSurface = 0;
    AlternateSurface = 0;
    return Render_State_Is(initial) ? 0 : 3;
}
