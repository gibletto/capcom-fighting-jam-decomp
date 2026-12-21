/*
 * gpu_gs.glsl  gpu_gs.hlsl for OpenGL 3.3 core (gpu_gl.c): the GS's pixel, as gs_draw.c works it out. Keep the two
 * the same. gpu_gl.c compiles it twice, with VERTEX or FRAGMENT defined after its #version; port/tools/gpu_shaders.sh
 * puts it in gpu_gs_glsl.h as a string. OpenGL's targets keep the GS's row 0 at their first row, its bottom:
 * the target's rows go up the clip space here, and the picture is turned over on its way to the window.
 */

#ifdef VERTEX
layout(location = 0) in vec3 a_pos;  /* in the target's pixels; Z 0 to 1 */
layout(location = 1) in vec3 a_stq;
layout(location = 2) in vec4 a_col;  /* R G B A, a byte each */
layout(location = 3) in vec4 a_fog;  /* F in the first */

uniform vec4 u_size; /* 2 / width, 2 / height */

noperspective out vec3 v_stq;
noperspective out vec4 v_col;
noperspective out float v_fog;

void main() {
    gl_Position = vec4(a_pos.x * u_size.x - 1.0, a_pos.y * u_size.y - 1.0, a_pos.z * 2.0 - 1.0, 1.0);
    v_stq = a_stq;
    v_col = a_col;
    v_fog = a_fog.x;
}
#endif

#ifdef FRAGMENT
noperspective in vec3 v_stq;
noperspective in vec4 v_col;
noperspective in float v_fog;

out vec4 o_col;

uniform sampler2D u_texture;
uniform sampler2D u_palette;
uniform ivec4 u_tex;  /* flags, TW, TH, the decoded width */
uniform ivec4 u_wrap; /* WMS, WMT, MINU | MAXU << 16, MINV | MAXV << 16 */
uniform ivec4 u_test; /* ATST, AREF, which pixels, the palette's row */
uniform ivec4 u_fog;  /* FOGCOL; MMAG | MMIN's bilinear << 1 | LCM << 2 */
uniform vec4 u_lod;   /* 2 to the L, K / 16 */

#define TME 1
#define FST 2
#define INDEXED 4
#define TCC 8
#define FGE 64
#define FBA 128

int wrap1(int c, int size, int mode, int lo, int hi) {
    int r = (c & lo) | hi;
    if (mode == 0) {
        r = c & (size - 1);
    } else if (mode == 1) {
        r = clamp(c, 0, size - 1);
    } else if (mode == 2) {
        r = clamp(c, lo, hi);
    }
    return r;
}

ivec4 texel(int u, int v) {
    vec4 t;
    u = wrap1(u, 1 << u_tex.y, u_wrap.x, u_wrap.z & 0xFFFF, u_wrap.z >> 16);
    v = wrap1(v, 1 << u_tex.z, u_wrap.y, u_wrap.w & 0xFFFF, u_wrap.w >> 16);
    t = texelFetch(u_texture, ivec2(u, v), 0);
    if ((u_tex.x & INDEXED) != 0) {
        t = texelFetch(u_palette, ivec2(int(round(t.r * 255.0)), u_test.w), 0);
    }
    return ivec4(round(t * 255.0));
}

ivec4 sample_tex(vec3 stq) {
    float u, v, q = stq.z;
    bool bilinear;
    int tex_filter = (u_tex.x >> 8) & 3;
    ivec4 r;
    if ((u_tex.x & FST) != 0) {
        u = stq.x;
        v = stq.y;
        q = 1.0;
    } else {
        float iq = q != 0.0 ? 1.0 / q : 0.0;
        u = stq.x * iq * float(1 << u_tex.y);
        v = stq.y * iq * float(1 << u_tex.z);
    }
    if (tex_filter == 2) {
        float lod = (u_fog.w & 4) != 0 ? u_lod.y : (q > 0.0 ? -log2(q) : 0.0) * u_lod.x + u_lod.y;
        bilinear = lod <= 0.0 ? (u_fog.w & 1) != 0 : (u_fog.w & 2) != 0;
    } else {
        bilinear = tex_filter == 1;
    }
    /* a 4096th of a texel over: a value the GPU interpolates a hair short of a whole texel (or sixteenth) lands on
       it, as gs_draw.c's doubles do */
    if (!bilinear) {
        r = texel(int(floor(u + 1.0 / 4096.0)), int(floor(v + 1.0 / 4096.0)));
    } else {
        int fu = int(floor((u - 0.5) * 16.0 + 1.0 / 256.0)), fv = int(floor((v - 0.5) * 16.0 + 1.0 / 256.0));
        int u0 = fu >> 4, v0 = fv >> 4, au = fu & 15, av = fv & 15;
        ivec4 a = texel(u0, v0) * (16 - au) + texel(u0 + 1, v0) * au;
        ivec4 b = texel(u0, v0 + 1) * (16 - au) + texel(u0 + 1, v0 + 1) * au;
        r = (a * (16 - av) + b * av) >> 8;
    }
    return r;
}

void main() {
    /* the colour truncated, as the GS's is */
    ivec4 c = ivec4(floor(v_col * 255.0 + 1.0 / 512.0));
    int flags = u_tex.x;
    if ((flags & TME) != 0) {
        ivec4 t = sample_tex(v_stq);
        int tfx = (flags >> 4) & 3;
        if (tfx == 0) {
            c.rgb = min((c.rgb * t.rgb) >> 7, 255);
            if ((flags & TCC) != 0) {
                c.a = min((c.a * t.a) >> 7, 255);
            }
        } else if (tfx == 1) {
            c.rgb = t.rgb;
            if ((flags & TCC) != 0) {
                c.a = t.a;
            }
        } else {
            c.rgb = min(((c.rgb * t.rgb) >> 7) + c.a, 255);
            if ((flags & TCC) != 0) {
                c.a = tfx == 2 ? min(t.a + c.a, 255) : t.a;
            }
        }
    }
    if ((flags & FGE) != 0) {
        int f = int(floor(v_fog * 255.0 + 1.0 / 512.0));
        c.rgb = (f * c.rgb + (255 - f) * u_fog.rgb) >> 8;
    }
    if (u_test.z != 0) {
        bool ok;
        int atst = u_test.x, aref = u_test.y;
        if (atst == 0) {
            ok = false;
        } else if (atst == 1) {
            ok = true;
        } else if (atst == 2) {
            ok = c.a < aref;
        } else if (atst == 3) {
            ok = c.a <= aref;
        } else if (atst == 4) {
            ok = c.a == aref;
        } else if (atst == 5) {
            ok = c.a >= aref;
        } else if (atst == 6) {
            ok = c.a > aref;
        } else {
            ok = c.a != aref;
        }
        if (ok != (u_test.z == 1)) {
            discard;
        }
    }
    if ((flags & FBA) != 0) {
        c.a |= 0x80;
    }
    /* the frame keeps alpha as min(A, 128) / 128, which the blend's factors want */
    o_col = vec4(vec3(c.rgb) / 255.0, float(min(c.a, 128)) / 128.0);
}
#endif

/* the picture: the target's rectangle copied out, with the bits every draw kept cleared (gpu_gs.hlsl's
   ps_present) */
#ifdef PRESENT_VERTEX
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
#endif

#ifdef PRESENT_FRAGMENT
out vec4 o_col;
uniform sampler2D u_texture;
uniform ivec4 u_from; /* the rectangle's corner; the bits cleared, R in the low byte */

void main() {
    ivec4 c = ivec4(round(texelFetch(u_texture, ivec2(gl_FragCoord.xy) + u_from.xy, 0) * 255.0));
    int m = u_from.z;
    c &= ~ivec4(m & 255, (m >> 8) & 255, (m >> 16) & 255, (m >> 24) & 255);
    o_col = vec4(c) / 255.0;
}
#endif
