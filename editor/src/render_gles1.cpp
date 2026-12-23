// Dear ImGui renderer for OpenGL ES 1.1 (Android): the OpenGL 2 backend without the desktop-only calls.
#include "gl_compat.h"
#ifdef MI64_USE_GLES
#include "imgui.h"
#include "imgui_gles1.h"
#include <cstddef>

static GLuint g_fontTex = 0;

bool ImGui_ImplGLES1_Init() { ImGui::GetIO().BackendRendererName = "imgui_impl_gles1"; return true; }
void ImGui_ImplGLES1_Shutdown() { if (g_fontTex) { glDeleteTextures(1, &g_fontTex); g_fontTex = 0; ImGui::GetIO().Fonts->SetTexID(0); } }
void ImGui_ImplGLES1_NewFrame() {
    if (g_fontTex) return;
    ImGuiIO& io = ImGui::GetIO(); unsigned char* px; int w, h; io.Fonts->GetTexDataAsRGBA32(&px, &w, &h);
    glGenTextures(1, &g_fontTex); glBindTexture(GL_TEXTURE_2D, g_fontTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    io.Fonts->SetTexID((ImTextureID)(intptr_t)g_fontTex);
}
void ImGui_ImplGLES1_RenderDrawData(ImDrawData* dd) {
    int fbw = (int)(dd->DisplaySize.x * dd->FramebufferScale.x), fbh = (int)(dd->DisplaySize.y * dd->FramebufferScale.y);
    if (fbw <= 0 || fbh <= 0) return;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE); glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_ALPHA_TEST);
    glEnable(GL_SCISSOR_TEST); glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_TEXTURE_COORD_ARRAY); glEnableClientState(GL_COLOR_ARRAY);
    glViewport(0, 0, fbw, fbh);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    glOrthof(dd->DisplayPos.x, dd->DisplayPos.x + dd->DisplaySize.x, dd->DisplayPos.y + dd->DisplaySize.y, dd->DisplayPos.y, -1, 1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    ImVec2 off = dd->DisplayPos, sc = dd->FramebufferScale;
    for (int n = 0; n < dd->CmdListsCount; n++) {
        const ImDrawList* cl = dd->CmdLists[n]; const ImDrawVert* vb = cl->VtxBuffer.Data; const ImDrawIdx* ib = cl->IdxBuffer.Data;
        glVertexPointer(2, GL_FLOAT, sizeof(ImDrawVert), (const char*)vb + offsetof(ImDrawVert, pos));
        glTexCoordPointer(2, GL_FLOAT, sizeof(ImDrawVert), (const char*)vb + offsetof(ImDrawVert, uv));
        glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(ImDrawVert), (const char*)vb + offsetof(ImDrawVert, col));
        for (int c = 0; c < cl->CmdBuffer.Size; c++) {
            const ImDrawCmd& cmd = cl->CmdBuffer[c];
            if (cmd.UserCallback) { if (cmd.UserCallback != ImDrawCallback_ResetRenderState) cmd.UserCallback(cl, &cmd); continue; }
            float x0 = (cmd.ClipRect.x - off.x) * sc.x, y0 = (cmd.ClipRect.y - off.y) * sc.y, x1 = (cmd.ClipRect.z - off.x) * sc.x, y1 = (cmd.ClipRect.w - off.y) * sc.y;
            if (x1 <= x0 || y1 <= y0) continue;
            glScissor((int)x0, (int)(fbh - y1), (int)(x1 - x0), (int)(y1 - y0));
            glBindTexture(GL_TEXTURE_2D, (GLuint)(intptr_t)cmd.GetTexID());
            glDrawElements(GL_TRIANGLES, (GLsizei)cmd.ElemCount, sizeof(ImDrawIdx) == 2 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT, ib + cmd.IdxOffset);
        }
    }
    glDisableClientState(GL_COLOR_ARRAY); glDisableClientState(GL_TEXTURE_COORD_ARRAY); glDisableClientState(GL_VERTEX_ARRAY);
    glMatrixMode(GL_MODELVIEW); glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix();
    glDisable(GL_SCISSOR_TEST); glDisable(GL_TEXTURE_2D);
}
#endif
