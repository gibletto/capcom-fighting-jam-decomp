/* pc_layer_gl.c  The F1 menu's layer over the OpenGL renderer's picture: a 640 by 480 ARGB texture drawn blended
   into the window's rectangle, the renderer's own state (its program, vertex array, texture and blend) put back
   after. The functions are found through SDL, as gpu_gl.c's are. */
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include "host.h"
#include "pc_layer_gl.h"

typedef void(APIENTRY *GenTextures_f)(GLsizei, GLuint *);
typedef void(APIENTRY *BindTexture_f)(GLenum, GLuint);
typedef void(APIENTRY *TexImage2D_f)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
typedef void(APIENTRY *TexParameteri_f)(GLenum, GLenum, GLint);
typedef void(APIENTRY *PixelStorei_f)(GLenum, GLint);
typedef void(APIENTRY *Viewport_f)(GLint, GLint, GLsizei, GLsizei);
typedef void(APIENTRY *Enable_f)(GLenum);
typedef GLboolean(APIENTRY *IsEnabled_f)(GLenum);
typedef void(APIENTRY *GetIntegerv_f)(GLenum, GLint *);
typedef void(APIENTRY *DrawArrays_f)(GLenum, GLint, GLsizei);

#define GL_FUNCS(X)                                                                                                    \
    X(GenTextures_f, GenTextures)                                                                                      \
    X(BindTexture_f, BindTexture)                                                                                      \
    X(TexImage2D_f, TexImage2D)                                                                                        \
    X(TexParameteri_f, TexParameteri)                                                                                  \
    X(PixelStorei_f, PixelStorei)                                                                                      \
    X(Viewport_f, Viewport)                                                                                            \
    X(Enable_f, Enable)                                                                                                \
    X(Enable_f, Disable)                                                                                               \
    X(IsEnabled_f, IsEnabled)                                                                                          \
    X(GetIntegerv_f, GetIntegerv)                                                                                      \
    X(DrawArrays_f, DrawArrays)                                                                                        \
    X(PFNGLACTIVETEXTUREPROC, ActiveTexture)                                                                           \
    X(PFNGLBINDFRAMEBUFFERPROC, BindFramebuffer)                                                                       \
    X(PFNGLBLENDFUNCSEPARATEPROC, BlendFuncSeparate)                                                                   \
    X(PFNGLBLENDEQUATIONSEPARATEPROC, BlendEquationSeparate)                                                           \
    X(PFNGLGENVERTEXARRAYSPROC, GenVertexArrays)                                                                       \
    X(PFNGLBINDVERTEXARRAYPROC, BindVertexArray)                                                                       \
    X(PFNGLCREATESHADERPROC, CreateShader)                                                                             \
    X(PFNGLSHADERSOURCEPROC, ShaderSource)                                                                             \
    X(PFNGLCOMPILESHADERPROC, CompileShader)                                                                           \
    X(PFNGLGETSHADERIVPROC, GetShaderiv)                                                                               \
    X(PFNGLCREATEPROGRAMPROC, CreateProgram)                                                                           \
    X(PFNGLATTACHSHADERPROC, AttachShader)                                                                             \
    X(PFNGLLINKPROGRAMPROC, LinkProgram)                                                                               \
    X(PFNGLGETPROGRAMIVPROC, GetProgramiv)                                                                             \
    X(PFNGLUSEPROGRAMPROC, UseProgram)                                                                                 \
    X(PFNGLGETUNIFORMLOCATIONPROC, GetUniformLocation)                                                                 \
    X(PFNGLUNIFORM1IPROC, Uniform1i)                                                                                   \
    X(PFNGLUNIFORM4FVPROC, Uniform4fv)

static struct {
#define MEMBER(type, name) type name;
    GL_FUNCS(MEMBER)
#undef MEMBER
} gl;

static int state; /* 0 not tried, 1 ready, -1 failed */
static GLuint program, vao, tex;
static GLint at_rect, at_tex;

/* a quad from the vertex's number, over rect (x0, y0, x1, y1 in clip space) */
static const char *const vertex_src = "#version 330 core\n"
                                      "uniform vec4 rect;\n"
                                      "out vec2 uv;\n"
                                      "void main() {\n"
                                      "    vec2 c = vec2(gl_VertexID & 1, gl_VertexID >> 1);\n"
                                      "    uv = vec2(c.x, 1.0 - c.y);\n"
                                      "    gl_Position = vec4(mix(rect.xy, rect.zw, c), 0.0, 1.0);\n"
                                      "}\n";
static const char *const fragment_src = "#version 330 core\n"
                                        "uniform sampler2D tex;\n"
                                        "in vec2 uv;\n"
                                        "out vec4 colour;\n"
                                        "void main() { colour = texture(tex, uv); }\n";

static GLuint shader(GLenum kind, const char *src)
{
    GLuint s = gl.CreateShader(kind);
    GLint ok = 0;

    gl.ShaderSource(s, 1, &src, NULL);
    gl.CompileShader(s);
    gl.GetShaderiv(s, GL_COMPILE_STATUS, &ok);
    return ok ? s : 0;
}

static int start(void)
{
    GLuint vs, fs;
    GLint ok = 0;

#define LOAD(type, name)                                                                                               \
    gl.name = (type)SDL_GL_GetProcAddress("gl" #name);                                                                 \
    if (gl.name == NULL) {                                                                                             \
        return 0;                                                                                                      \
    }
    GL_FUNCS(LOAD)
#undef LOAD
    vs = shader(GL_VERTEX_SHADER, vertex_src);
    fs = shader(GL_FRAGMENT_SHADER, fragment_src);
    if (vs == 0 || fs == 0) {
        return 0;
    }
    program = gl.CreateProgram();
    gl.AttachShader(program, vs);
    gl.AttachShader(program, fs);
    gl.LinkProgram(program);
    gl.GetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        return 0;
    }
    at_rect = gl.GetUniformLocation(program, "rect");
    at_tex = gl.GetUniformLocation(program, "tex");
    gl.GenVertexArrays(1, &vao);
    gl.GenTextures(1, &tex);
    return 1;
}

void layer_gl_draw(const uint32_t *argb, int w, int h, int window_w, int window_h, float x, float y, float dw,
                   float dh)
{
    GLint was_program, was_vao, was_tex, was_unit, was_view[4], was_fbo;
    GLint was_src_rgb, was_dst_rgb, was_src_a, was_dst_a, was_eq_rgb, was_eq_a;
    GLboolean was_blend, was_scissor, was_depth;
    float rect[4];

    if (state == 0) {
        state = start() ? 1 : -1;
        if (state < 0) {
            host_log("menu: no OpenGL layer");
        }
    }
    if (state < 0) {
        return;
    }
    gl.GetIntegerv(GL_CURRENT_PROGRAM, &was_program);
    gl.GetIntegerv(GL_VERTEX_ARRAY_BINDING, &was_vao);
    gl.GetIntegerv(GL_ACTIVE_TEXTURE, &was_unit);
    gl.GetIntegerv(GL_VIEWPORT, was_view);
    gl.GetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &was_fbo);
    gl.GetIntegerv(GL_BLEND_SRC_RGB, &was_src_rgb);
    gl.GetIntegerv(GL_BLEND_DST_RGB, &was_dst_rgb);
    gl.GetIntegerv(GL_BLEND_SRC_ALPHA, &was_src_a);
    gl.GetIntegerv(GL_BLEND_DST_ALPHA, &was_dst_a);
    gl.GetIntegerv(GL_BLEND_EQUATION_RGB, &was_eq_rgb);
    gl.GetIntegerv(GL_BLEND_EQUATION_ALPHA, &was_eq_a);
    was_blend = gl.IsEnabled(GL_BLEND);
    was_scissor = gl.IsEnabled(GL_SCISSOR_TEST);
    was_depth = gl.IsEnabled(GL_DEPTH_TEST);
    gl.ActiveTexture(GL_TEXTURE0);
    gl.GetIntegerv(GL_TEXTURE_BINDING_2D, &was_tex);

    gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    gl.Viewport(0, 0, window_w, window_h);
    gl.Disable(GL_SCISSOR_TEST);
    gl.Disable(GL_DEPTH_TEST);
    gl.Enable(GL_BLEND);
    gl.BlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
    gl.BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    gl.BindTexture(GL_TEXTURE_2D, tex);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, argb);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl.UseProgram(program);
    rect[0] = x / window_w * 2 - 1;
    rect[1] = 1 - (y + dh) / window_h * 2;
    rect[2] = (x + dw) / window_w * 2 - 1;
    rect[3] = 1 - y / window_h * 2;
    gl.Uniform4fv(at_rect, 1, rect);
    gl.Uniform1i(at_tex, 0);
    gl.BindVertexArray(vao);
    gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    gl.BindVertexArray((GLuint)was_vao);
    gl.UseProgram((GLuint)was_program);
    gl.BindTexture(GL_TEXTURE_2D, (GLuint)was_tex);
    gl.ActiveTexture((GLenum)was_unit);
    gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)was_fbo);
    gl.Viewport(was_view[0], was_view[1], was_view[2], was_view[3]);
    gl.BlendEquationSeparate((GLenum)was_eq_rgb, (GLenum)was_eq_a);
    gl.BlendFuncSeparate((GLenum)was_src_rgb, (GLenum)was_dst_rgb, (GLenum)was_src_a, (GLenum)was_dst_a);
    (was_blend ? gl.Enable : gl.Disable)(GL_BLEND);
    (was_scissor ? gl.Enable : gl.Disable)(GL_SCISSOR_TEST);
    (was_depth ? gl.Enable : gl.Disable)(GL_DEPTH_TEST);
}
