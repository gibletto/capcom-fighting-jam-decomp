/* gpu_gl.c  gpu_gs.c's back end on OpenGL 3.3 core: the images as textures, a framebuffer for each target pair a
   pass draws into, the uploads and draws made as they come. The shader is gpu_gs.glsl, in gpu_gs_glsl.h.

   Why 3.3 core: the GS's palettes and its texture function want texels read by hand (texelFetch), integers and
   bit operations in the shader, and the frame's blend factors from the shader's alpha, which fixed-function
   OpenGL 1 can't do. The functions are found through SDL at the start, so nothing links OpenGL itself. */
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <stdlib.h>
#include <string.h>

#include "gpu_gl.h"
#include "gpu_gs.h"
#include "gpu_gs_glsl.h"
#include "host.h"

/* OpenGL 1.1's own, which the headers don't give types for on every system */
typedef const GLubyte *(APIENTRY *GetString_f)(GLenum);
typedef void(APIENTRY *GenTextures_f)(GLsizei, GLuint *);
typedef void(APIENTRY *DeleteTextures_f)(GLsizei, const GLuint *);
typedef void(APIENTRY *BindTexture_f)(GLenum, GLuint);
typedef void(APIENTRY *TexImage2D_f)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
typedef void(APIENTRY *TexSubImage2D_f)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
typedef void(APIENTRY *TexParameteri_f)(GLenum, GLenum, GLint);
typedef void(APIENTRY *PixelStorei_f)(GLenum, GLint);
typedef void(APIENTRY *ReadPixels_f)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);
typedef void(APIENTRY *Viewport_f)(GLint, GLint, GLsizei, GLsizei);
typedef void(APIENTRY *Scissor_f)(GLint, GLint, GLsizei, GLsizei);
typedef void(APIENTRY *Enable_f)(GLenum);
typedef void(APIENTRY *DepthFunc_f)(GLenum);
typedef void(APIENTRY *DepthMask_f)(GLboolean);
typedef void(APIENTRY *ColorMask_f)(GLboolean, GLboolean, GLboolean, GLboolean);
typedef void(APIENTRY *ClearColor_f)(GLfloat, GLfloat, GLfloat, GLfloat);
typedef void(APIENTRY *Clear_f)(GLbitfield);
typedef void(APIENTRY *DrawArrays_f)(GLenum, GLint, GLsizei);

#define GL_FUNCS(X)                                                                                                    \
    X(GetString_f, GetString)                                                                                   \
    X(GenTextures_f, GenTextures)                                                                               \
    X(DeleteTextures_f, DeleteTextures)                                                                         \
    X(BindTexture_f, BindTexture)                                                                               \
    X(TexImage2D_f, TexImage2D)                                                                                 \
    X(TexSubImage2D_f, TexSubImage2D)                                                                           \
    X(TexParameteri_f, TexParameteri)                                                                           \
    X(PixelStorei_f, PixelStorei)                                                                               \
    X(PFNGLACTIVETEXTUREPROC, ActiveTexture)                                                                           \
    X(PFNGLGENFRAMEBUFFERSPROC, GenFramebuffers)                                                                       \
    X(PFNGLDELETEFRAMEBUFFERSPROC, DeleteFramebuffers)                                                                 \
    X(PFNGLBINDFRAMEBUFFERPROC, BindFramebuffer)                                                                       \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC, FramebufferTexture2D)                                                             \
    X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, CheckFramebufferStatus)                                                         \
    X(PFNGLBLITFRAMEBUFFERPROC, BlitFramebuffer)                                                                       \
    X(ReadPixels_f, ReadPixels)                                                                                 \
    X(Viewport_f, Viewport)                                                                                     \
    X(Scissor_f, Scissor)                                                                                       \
    X(Enable_f, Enable)                                                                                         \
    X(Enable_f, Disable)                                                                                       \
    X(PFNGLBLENDFUNCSEPARATEPROC, BlendFuncSeparate)                                                                   \
    X(PFNGLBLENDEQUATIONSEPARATEPROC, BlendEquationSeparate)                                                           \
    X(PFNGLBLENDCOLORPROC, BlendColor)                                                                                 \
    X(DepthFunc_f, DepthFunc)                                                                                   \
    X(DepthMask_f, DepthMask)                                                                                   \
    X(ColorMask_f, ColorMask)                                                                                   \
    X(ClearColor_f, ClearColor)                                                                                 \
    X(Clear_f, Clear)                                                                                           \
    X(DrawArrays_f, DrawArrays)                                                                                 \
    X(PFNGLGENBUFFERSPROC, GenBuffers)                                                                                 \
    X(PFNGLBINDBUFFERPROC, BindBuffer)                                                                                 \
    X(PFNGLBUFFERDATAPROC, BufferData)                                                                                 \
    X(PFNGLGENVERTEXARRAYSPROC, GenVertexArrays)                                                                       \
    X(PFNGLBINDVERTEXARRAYPROC, BindVertexArray)                                                                       \
    X(PFNGLVERTEXATTRIBPOINTERPROC, VertexAttribPointer)                                                               \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, EnableVertexAttribArray)                                                       \
    X(PFNGLCREATESHADERPROC, CreateShader)                                                                             \
    X(PFNGLSHADERSOURCEPROC, ShaderSource)                                                                             \
    X(PFNGLCOMPILESHADERPROC, CompileShader)                                                                           \
    X(PFNGLGETSHADERIVPROC, GetShaderiv)                                                                               \
    X(PFNGLGETSHADERINFOLOGPROC, GetShaderInfoLog)                                                                     \
    X(PFNGLCREATEPROGRAMPROC, CreateProgram)                                                                           \
    X(PFNGLATTACHSHADERPROC, AttachShader)                                                                             \
    X(PFNGLLINKPROGRAMPROC, LinkProgram)                                                                               \
    X(PFNGLGETPROGRAMIVPROC, GetProgramiv)                                                                             \
    X(PFNGLGETPROGRAMINFOLOGPROC, GetProgramInfoLog)                                                                   \
    X(PFNGLUSEPROGRAMPROC, UseProgram)                                                                                 \
    X(PFNGLGETUNIFORMLOCATIONPROC, GetUniformLocation)                                                                 \
    X(PFNGLUNIFORM1IPROC, Uniform1i)                                                                                   \
    X(PFNGLUNIFORM4IVPROC, Uniform4iv)                                                                                 \
    X(PFNGLUNIFORM4FVPROC, Uniform4fv)

static struct {
#define MEMBER(type, name) type name;
    GL_FUNCS(MEMBER)
#undef MEMBER
} gl;

struct GpuImage {
    GLuint tex;
    int w, h, kind;
};

#define PALETTE_ROWS 256
#define FBOS_MAX 32

/* the framebuffers made, by the images they draw into */
typedef struct {
    GLuint colour, depth, fbo;
} Fbo;

static GLuint program, vao, vbo, pal_tex, dummy;
static GLuint present_program, present_vao, picture, picture_fbo; /* the picture with the kept bits cleared */
static GLint at_from;
static int picture_w, picture_h;
int gpu_gl_nearest;
static GLint at_size, at_tex, at_wrap, at_test, at_fog, at_lod;
static Fbo fbos[FBOS_MAX];
static int nfbos;
static GLuint read_fbo;
static size_t vbo_size;

static GLuint fbo_for(GLuint colour, GLuint depth)
{
    int i;
    Fbo *f;

    for (i = 0; i < nfbos; i++) {
        if (fbos[i].colour == colour && fbos[i].depth == depth) {
            return fbos[i].fbo;
        }
    }
    if (nfbos == FBOS_MAX) { /* the oldest let go */
        gl.DeleteFramebuffers(1, &fbos[0].fbo);
        memmove(fbos, fbos + 1, sizeof fbos[0] * (FBOS_MAX - 1));
        nfbos--;
    }
    f = &fbos[nfbos++];
    f->colour = colour;
    f->depth = depth;
    gl.GenFramebuffers(1, &f->fbo);
    gl.BindFramebuffer(GL_FRAMEBUFFER, f->fbo);
    gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colour, 0);
    if (depth != 0) {
        gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
    }
    if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        host_fatal("gpu: OpenGL won't draw into a target");
    }
    return f->fbo;
}

static GpuImage *image_new(int w, int h, int kind)
{
    GpuImage *im = calloc(1, sizeof *im);
    void *zero = calloc((size_t)w * (size_t)h, 4);

    if (im == NULL || zero == NULL) {
        free(im);
        free(zero);
        return NULL;
    }
    im->w = w;
    im->h = h;
    im->kind = kind;
    gl.GenTextures(1, &im->tex);
    gl.BindTexture(GL_TEXTURE_2D, im->tex);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    /* a target starts at 0, as the GS's memory does */
    if (kind == GPU_DEPTH) {
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, w, h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, zero);
    } else if (kind == GPU_R8) {
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, w, h, 0, GL_RED, GL_UNSIGNED_BYTE, zero);
    } else {
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, zero);
    }
    free(zero);
    return im;
}

static void image_free(GpuImage *im)
{
    int i;

    if (im == NULL) {
        return;
    }
    for (i = 0; i < nfbos; i++) { /* its framebuffers */
        if (fbos[i].colour == im->tex || fbos[i].depth == im->tex) {
            gl.DeleteFramebuffers(1, &fbos[i].fbo);
            fbos[i--] = fbos[--nfbos];
        }
    }
    gl.DeleteTextures(1, &im->tex);
    free(im);
}

static void image_upload(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride)
{
    int bpp = im->kind == GPU_R8 ? 1 : 4;

    gl.BindTexture(GL_TEXTURE_2D, im->tex);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl.PixelStorei(GL_UNPACK_ROW_LENGTH, stride / bpp);
    gl.TexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, bpp == 1 ? GL_RED : GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    gl.PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
}

static void image_download(GpuImage *im, int x, int y, int w, int h, uint32_t *rgba)
{
    gl.BindFramebuffer(GL_READ_FRAMEBUFFER, read_fbo);
    gl.FramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, im->tex, 0);
    gl.PixelStorei(GL_PACK_ALIGNMENT, 1);
    gl.ReadPixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    gl.FramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);
    gl.BindFramebuffer(GL_READ_FRAMEBUFFER, 0);
}

static void palettes(const uint32_t (*p)[256], int n)
{
    n = n > PALETTE_ROWS ? PALETTE_ROWS : n;
    gl.BindTexture(GL_TEXTURE_2D, pal_tex);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, n, GL_RGBA, GL_UNSIGNED_BYTE, p);
}

static const GLenum factors[8] = {
    GL_ZERO, GL_ONE, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_CONSTANT_COLOR,
    GL_ONE_MINUS_CONSTANT_COLOR,
};
static const GLenum ops[3] = { GL_FUNC_ADD, GL_FUNC_SUBTRACT, GL_FUNC_REVERSE_SUBTRACT };
static const GLenum ztests[4] = { GL_NEVER, GL_ALWAYS, GL_GEQUAL, GL_GREATER };

static void pass(const GpuPass *p)
{
    uint32_t last = 0xFFFFFFFFu;
    size_t bytes = (size_t)p->nv * sizeof(GpuVertex);
    float size[4];
    int i;

    gl.BindFramebuffer(GL_FRAMEBUFFER, fbo_for(p->colour->tex, p->depth != NULL ? p->depth->tex : 0));
    gl.Viewport(0, 0, p->w, p->h);
    gl.UseProgram(program);
    gl.BindVertexArray(vao);
    gl.BindBuffer(GL_ARRAY_BUFFER, vbo);
    if (bytes > vbo_size) {
        vbo_size = bytes * 2;
    }
    gl.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)vbo_size, NULL, GL_STREAM_DRAW); /* (a fresh store each pass) */
    gl.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)bytes, p->v, GL_STREAM_DRAW);
    size[0] = 2.0f / (float)p->w;
    size[1] = 2.0f / (float)p->h;
    size[2] = size[3] = 0;
    gl.Uniform4fv(at_size, 1, size);
    gl.ActiveTexture(GL_TEXTURE1);
    gl.BindTexture(GL_TEXTURE_2D, pal_tex);
    gl.ActiveTexture(GL_TEXTURE0);
    gl.Enable(GL_SCISSOR_TEST);
    if (p->depth != NULL) {
        gl.Enable(GL_DEPTH_TEST);
    } else {
        gl.Disable(GL_DEPTH_TEST);
    }
    for (i = 0; i < p->nd; i++) {
        const GpuDraw *d = &p->d[i];
        uint32_t k = d->key;

        if (d->sx1 <= d->sx0 || d->sy1 <= d->sy0) {
            continue;
        }
        if (k != last) {
            if (k & GPU_KEY_BLEND) {
                gl.Enable(GL_BLEND);
                gl.BlendFuncSeparate(factors[GPU_KEY_SRC(k)], factors[GPU_KEY_DST(k)], GL_ONE, GL_ZERO);
                gl.BlendEquationSeparate(ops[GPU_KEY_OP(k)], GL_FUNC_ADD);
            } else {
                gl.Disable(GL_BLEND);
            }
            if (p->depth != NULL) {
                gl.DepthFunc(ztests[GPU_KEY_ZTST(k)]);
                gl.DepthMask((k & GPU_KEY_ZWRITE) != 0);
            }
            gl.ColorMask((GPU_KEY_MASK(k) & 1) != 0, (GPU_KEY_MASK(k) & 2) != 0, (GPU_KEY_MASK(k) & 4) != 0,
                         (GPU_KEY_MASK(k) & 8) != 0);
            last = k;
        }
        if (k & GPU_KEY_BLEND) {
            gl.BlendColor(d->blend_const, d->blend_const, d->blend_const, d->blend_const);
        }
        gl.Scissor(d->sx0, d->sy0, d->sx1 - d->sx0, d->sy1 - d->sy0);
        gl.BindTexture(GL_TEXTURE_2D, d->texture != NULL ? d->texture->tex : dummy);
        gl.Uniform4iv(at_tex, 1, d->c.tex);
        gl.Uniform4iv(at_wrap, 1, d->c.wrap);
        gl.Uniform4iv(at_test, 1, d->c.test);
        gl.Uniform4iv(at_fog, 1, d->c.fog);
        gl.Uniform4fv(at_lod, 1, d->c.lod);
        gl.DrawArrays(GL_TRIANGLES, d->first, d->count);
    }
    gl.ColorMask(1, 1, 1, 1);
    gl.DepthMask(1);
    gl.Disable(GL_SCISSOR_TEST);
    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
}

static void flush(void)
{
}

static const GpuApi gl_api = { image_new, image_free, image_upload, image_download, palettes, pass, flush };

static GLuint link(GLuint vs, GLuint fs)
{
    GLuint p;
    GLint ok = 0;

    if (vs == 0 || fs == 0) {
        return 0;
    }
    p = gl.CreateProgram();
    gl.AttachShader(p, vs);
    gl.AttachShader(p, fs);
    gl.LinkProgram(p);
    gl.GetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];

        gl.GetProgramInfoLog(p, sizeof log, NULL, log);
        host_log("gpu: OpenGL's program: %s", log);
        return 0;
    }
    return p;
}

static GLuint compile(GLenum stage, const char *define)
{
    const char *src[3] = { "#version 330 core\n", define, gpu_gs_glsl };
    GLuint s = gl.CreateShader(stage);
    GLint ok = 0;

    gl.ShaderSource(s, 3, src, NULL);
    gl.CompileShader(s);
    gl.GetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];

        gl.GetShaderInfoLog(s, sizeof log, NULL, log);
        host_log("gpu: OpenGL's shader: %s", log);
        return 0;
    }
    return s;
}

int gpu_gl_start(void)
{
    const char *version;

#define LOAD(type, name)                                                                                               \
    gl.name = (type)SDL_GL_GetProcAddress("gl" #name);                                                                 \
    if (gl.name == NULL) {                                                                                             \
        host_log("gpu: OpenGL has no gl" #name);                                                                       \
        return 0;                                                                                                      \
    }
    GL_FUNCS(LOAD)
#undef LOAD
    version = (const char *)gl.GetString(GL_VERSION);
    host_log("gpu: OpenGL %s (%s)", version != NULL ? version : "?", (const char *)gl.GetString(GL_RENDERER));
    program = link(compile(GL_VERTEX_SHADER, "#define VERTEX 1\n"), compile(GL_FRAGMENT_SHADER, "#define FRAGMENT 1\n"));
    present_program = link(compile(GL_VERTEX_SHADER, "#define PRESENT_VERTEX 1\n"),
                           compile(GL_FRAGMENT_SHADER, "#define PRESENT_FRAGMENT 1\n"));
    if (program == 0 || present_program == 0) {
        return 0;
    }
    gl.UseProgram(present_program);
    at_from = gl.GetUniformLocation(present_program, "u_from");
    gl.Uniform1i(gl.GetUniformLocation(present_program, "u_texture"), 0);
    gl.GenVertexArrays(1, &present_vao);
    gl.GenFramebuffers(1, &picture_fbo);
    gl.UseProgram(program);
    at_size = gl.GetUniformLocation(program, "u_size");
    at_tex = gl.GetUniformLocation(program, "u_tex");
    at_wrap = gl.GetUniformLocation(program, "u_wrap");
    at_test = gl.GetUniformLocation(program, "u_test");
    at_fog = gl.GetUniformLocation(program, "u_fog");
    at_lod = gl.GetUniformLocation(program, "u_lod");
    gl.Uniform1i(gl.GetUniformLocation(program, "u_texture"), 0);
    gl.Uniform1i(gl.GetUniformLocation(program, "u_palette"), 1);
    gl.GenVertexArrays(1, &vao);
    gl.BindVertexArray(vao);
    gl.GenBuffers(1, &vbo);
    gl.BindBuffer(GL_ARRAY_BUFFER, vbo);
    gl.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GpuVertex), (const void *)0);
    gl.VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GpuVertex), (const void *)12);
    gl.VertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(GpuVertex), (const void *)24);
    gl.VertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(GpuVertex), (const void *)28);
    gl.EnableVertexAttribArray(0);
    gl.EnableVertexAttribArray(1);
    gl.EnableVertexAttribArray(2);
    gl.EnableVertexAttribArray(3);
    gl.GenFramebuffers(1, &read_fbo);
    gl.Enable(GL_DEPTH_CLAMP);
    {
        GpuImage *p = image_new(256, PALETTE_ROWS, GPU_RGBA8), *d = image_new(1, 1, GPU_RGBA8);

        if (p == NULL || d == NULL) {
            return 0;
        }
        pal_tex = p->tex;
        dummy = d->tex;
        free(p);
        free(d);
    }
    gpu_gs_start(&gl_api);
    return 1;
}

void gpu_gl_present(int window_w, int window_h, float dx, float dy, float dw, float dh)
{
    GpuImage *im;
    int x, y, w, h;
    uint32_t cleared;
    GLint from[4];
    int ready = gpu_gs_picture(&im, &x, &y, &w, &h, &cleared);

    if (ready) { /* the picture copied out, the kept bits cleared (its rows the target's, up from the GS's) */
        if (picture == 0 || w != picture_w || h != picture_h) {
            if (picture != 0) {
                gl.DeleteTextures(1, &picture);
            }
            gl.GenTextures(1, &picture);
            gl.BindTexture(GL_TEXTURE_2D, picture);
            gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
            gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            gl.BindFramebuffer(GL_FRAMEBUFFER, picture_fbo);
            gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, picture, 0);
            picture_w = w;
            picture_h = h;
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER, picture_fbo);
        gl.Viewport(0, 0, w, h);
        gl.Disable(GL_BLEND);
        gl.Disable(GL_DEPTH_TEST);
        gl.Disable(GL_SCISSOR_TEST);
        gl.UseProgram(present_program);
        gl.BindVertexArray(present_vao);
        gl.ActiveTexture(GL_TEXTURE0);
        gl.BindTexture(GL_TEXTURE_2D, im->tex);
        from[0] = x;
        from[1] = y;
        from[2] = (GLint)cleared;
        from[3] = 0;
        gl.Uniform4iv(at_from, 1, from);
        gl.DrawArrays(GL_TRIANGLES, 0, 3);
        gl.BindVertexArray(vao);
    }
    gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    gl.Viewport(0, 0, window_w, window_h);
    gl.ClearColor(0, 0, 0, 1);
    gl.Clear(GL_COLOR_BUFFER_BIT);
    if (!ready) {
        return;
    }
    /* the picture's rows up from the GS's row y, the window's up from its bottom: turned over */
    gl.BindFramebuffer(GL_READ_FRAMEBUFFER, picture_fbo);
    gl.BlitFramebuffer(0, 0, w, h, (GLint)dx, window_h - (GLint)dy, (GLint)(dx + dw), window_h - (GLint)(dy + dh),
                       GL_COLOR_BUFFER_BIT, gpu_gl_nearest ? GL_NEAREST : GL_LINEAR);
    gl.BindFramebuffer(GL_READ_FRAMEBUFFER, 0);
}
