// OpenGL for the editor. On desktops: OpenGL 1.1. On Android (or with MI64_GLES): OpenGL ES 1.1, which has the same
// fixed-function pipeline but no glBegin/glEnd, no doubles and no quads; the few the editor uses are emulated here.
#pragma once
// MI64_GLES_ON_GL runs the same OpenGL ES code on a desktop OpenGL driver, to test it on a computer.
#if defined(__ANDROID__) || defined(MI64_GLES) || defined(MI64_GLES_ON_GL)
#ifdef MI64_GLES_ON_GL
#include <SDL_opengl.h>
inline void glOrthof(float l, float r, float b, float t, float n, float f) { glOrtho(l, r, b, t, n, f); }
#else
#include <GLES/gl.h>
#include <GLES/glext.h>
#endif
#include <vector>
#define MI64_USE_GLES 1
#ifndef GL_CLAMP
#define GL_CLAMP GL_CLAMP_TO_EDGE
#endif
#ifndef GL_MIRRORED_REPEAT
#define GL_MIRRORED_REPEAT 0x8370
#endif
#ifndef GL_QUADS
#define GL_QUADS 0x0007
#endif
#ifndef GL_BACK
#define GL_BACK 0x0405
#endif
namespace glc {
struct Imm { GLenum mode = 0; std::vector<float> v; };
inline Imm& imm() { static Imm s; return s; }
}  // namespace glc
inline void mi64_glBegin(GLenum mode) { glc::imm().mode = mode; glc::imm().v.clear(); }
inline void mi64_glVertex3d(double x, double y, double z) { auto& v = glc::imm().v; v.push_back((float)x); v.push_back((float)y); v.push_back((float)z); }
inline void mi64_glEnd() {
    auto& s = glc::imm(); GLenum mode = s.mode; std::vector<float> v;
    if (mode == GL_QUADS) {   // each quad as two triangles
        for (size_t q = 0; q + 12 <= s.v.size(); q += 12) for (int k : {0, 1, 2, 0, 2, 3}) for (int a = 0; a < 3; a++) v.push_back(s.v[q + 3 * k + a]);
        mode = GL_TRIANGLES;
    } else v.swap(s.v);
    if (v.empty()) return;
    GLboolean va = glIsEnabled(GL_VERTEX_ARRAY), ca = glIsEnabled(GL_COLOR_ARRAY), ta = glIsEnabled(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY); glDisableClientState(GL_COLOR_ARRAY); glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, v.data()); glDrawArrays(mode, 0, (GLsizei)(v.size() / 3));
    if (!va) glDisableClientState(GL_VERTEX_ARRAY);
    if (ca) glEnableClientState(GL_COLOR_ARRAY);
    if (ta) glEnableClientState(GL_TEXTURE_COORD_ARRAY);
}
inline void mi64_glColor3f(float r, float g, float b) { glColor4f(r, g, b, 1); }
inline void mi64_glTranslated(double x, double y, double z) { glTranslatef((float)x, (float)y, (float)z); }
inline void mi64_glRotated(double a, double x, double y, double z) { glRotatef((float)a, (float)x, (float)y, (float)z); }
inline void mi64_glScaled(double x, double y, double z) { glScalef((float)x, (float)y, (float)z); }
inline void mi64_glLoadMatrixd(const double* m) { float f[16]; for (int i = 0; i < 16; i++) f[i] = (float)m[i]; glLoadMatrixf(f); }
inline void mi64_glReadBuffer(GLenum) {}
inline void mi64_glFogi(GLenum p, GLint v) { glFogf(p, (GLfloat)v); }
#define glBegin mi64_glBegin
#define glVertex3d mi64_glVertex3d
#define glEnd mi64_glEnd
#define glColor3f mi64_glColor3f
#define glTranslated mi64_glTranslated
#define glRotated mi64_glRotated
#define glScaled mi64_glScaled
#define glLoadMatrixd mi64_glLoadMatrixd
#define glReadBuffer mi64_glReadBuffer
#define glFogi mi64_glFogi
#else
#include <SDL_opengl.h>
#endif
