/*
 * gpu_gs.hlsl  The GS's pixel on the GPU (gpu_gs.c's draws), as gs_draw.c works it out: the texture read by hand
 * with Load (wrapped, its CLUT's colours looked up, bilinear in sixteenths), then the texture function, fog and
 * the alpha test in the GS's integers. port/tools/gpu_shaders.sh builds it into gpu_gs_shaders.h; gpu_gs.glsl is
 * the same for OpenGL.
 */

struct VIn {
    float3 pos : TEXCOORD0;  /* in the target's pixels; Z 0 to 1 */
    float3 stq : TEXCOORD1;
    float4 col : TEXCOORD2;  /* R G B A, a byte each */
    float4 fog : TEXCOORD3;  /* F in the first */
};

struct VOut {
    float4 pos : SV_Position;
    noperspective float3 stq : TEXCOORD0;
    noperspective float4 col : TEXCOORD1;
    noperspective float fog : TEXCOORD2;
};

cbuffer Target : register(b0, space1) {
    float4 size;    /* 2 / width, 2 / height */
};

VOut vs_main(VIn v) {
    VOut o;
    o.pos = float4(v.pos.x * size.x - 1.0, 1.0 - v.pos.y * size.y, v.pos.z, 1.0);
    o.stq = v.stq;
    o.col = v.col;
    o.fog = v.fog.x;
    return o;
}

#ifdef __spirv__
/* SDL_GPU's Vulkan wants combined image samplers, in set 2 */
#define BIND(n) [[vk::combinedImageSampler]] [[vk::binding(n, 2)]]
#else
#define BIND(n)
#endif
BIND(0) Texture2D<float4> tex : register(t0, space2);
BIND(1) Texture2D<float4> pal : register(t1, space2);
BIND(0) SamplerState s0 : register(s0, space2);
BIND(1) SamplerState s1 : register(s1, space2);

cbuffer Draw : register(b0, space3) {
    int4 u_tex;  /* flags, TW, TH, the decoded width */
    int4 u_wrap; /* WMS, WMT, MINU | MAXU << 16, MINV | MAXV << 16 */
    int4 u_test; /* ATST, AREF, which pixels, the palette's row */
    int4 u_fog;  /* FOGCOL; MMAG | MMIN's bilinear << 1 | LCM << 2 */
    float4 u_lod; /* 2 to the L, K / 16 */
};

#define TME 1
#define FST 2
#define INDEXED 4
#define TCC 8
#define FGE 64
#define FBA 128
#define ATE 1024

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

int4 texel(int u, int v) {
    float4 t;
    u = wrap1(u, (int)1 << u_tex.y, u_wrap.x, u_wrap.z & 0xFFFF, u_wrap.z >> 16);
    v = wrap1(v, (int)1 << u_tex.z, u_wrap.y, u_wrap.w & 0xFFFF, u_wrap.w >> 16);
    t = tex.Load(int3(u, v, 0));
    if (u_tex.x & INDEXED) {
        t = pal.Load(int3((int)round(t.r * 255.0), u_test.w, 0));
    }
    return (int4)round(t * 255.0);
}

int4 sample_tex(float3 stq) {
    float u, v, q = stq.z;
    bool bilinear;
    int filter = (u_tex.x >> 8) & 3;
    if (u_tex.x & FST) {
        u = stq.x;
        v = stq.y;
        q = 1.0;
    } else {
        float iq = q != 0.0 ? 1.0 / q : 0.0;
        u = stq.x * iq * (float)((int)1 << u_tex.y);
        v = stq.y * iq * (float)((int)1 << u_tex.z);
    }
    if (filter == 2) {
        float lod = (u_fog.w & 4) ? u_lod.y : (q > 0.0 ? -log2(q) : 0.0) * u_lod.x + u_lod.y;
        bilinear = lod <= 0.0 ? (u_fog.w & 1) != 0 : (u_fog.w & 2) != 0;
    } else {
        bilinear = filter == 1;
    }
    int4 r;
    /* a 4096th of a texel over: a value the GPU interpolates a hair short of a whole texel (or sixteenth) lands on
       it, as gs_draw.c's doubles do */
    if (!bilinear) {
        r = texel((int)floor(u + 1.0 / 4096.0), (int)floor(v + 1.0 / 4096.0));
    } else {
        int fu = (int)floor((u - 0.5) * 16.0 + 1.0 / 256.0), fv = (int)floor((v - 0.5) * 16.0 + 1.0 / 256.0);
        int u0 = fu >> 4, v0 = fv >> 4, au = fu & 15, av = fv & 15;
        int4 a = texel(u0, v0) * (16 - au) + texel(u0 + 1, v0) * au;
        int4 b = texel(u0, v0 + 1) * (16 - au) + texel(u0 + 1, v0 + 1) * au;
        r = (a * (16 - av) + b * av) >> 8;
    }
    return r;
}

float4 ps_main(VOut i) : SV_Target0 {
    /* the colour truncated, as the GS's is */
    int4 c = (int4)floor(i.col * 255.0 + 1.0 / 512.0);
    int flags = u_tex.x;
    if (flags & TME) {
        int4 t = sample_tex(i.stq);
        int tfx = (flags >> 4) & 3;
        if (tfx == 0) {
            c.rgb = min((c.rgb * t.rgb) >> 7, 255);
            if (flags & TCC) {
                c.a = min((c.a * t.a) >> 7, 255);
            }
        } else if (tfx == 1) {
            c.rgb = t.rgb;
            if (flags & TCC) {
                c.a = t.a;
            }
        } else {
            c.rgb = min(((c.rgb * t.rgb) >> 7) + c.a, 255);
            if (flags & TCC) {
                c.a = tfx == 2 ? min(t.a + c.a, 255) : t.a;
            }
        }
    }
    if (flags & FGE) {
        int f = (int)floor(i.fog * 255.0 + 1.0 / 512.0);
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
    if (flags & FBA) {
        c.a |= 0x80;
    }
    /* the frame keeps alpha as min(A, 128) / 128, which the blend's factors want */
    return float4((float3)c.rgb / 255.0, (float)min(c.a, 128) / 128.0);
}

/* the picture: the target's rectangle copied out (one triangle over the output), with the bits every draw kept
   (FBMSK's partial bytes; the game's red low bit) cleared, as the GS's memory has them */
struct POut {
    float4 pos : SV_Position;
};

POut vs_present(uint id : SV_VertexID) {
    POut o;
    float2 p = float2((id << 1) & 2, id & 2);
    o.pos = float4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    return o;
}

cbuffer Present : register(b0, space3) {
    int4 u_from; /* the rectangle's corner; the bits cleared, R in the low byte */
};

float4 ps_present(POut i) : SV_Target0 {
    int4 c = (int4)round(tex.Load(int3((int2)i.pos.xy + u_from.xy, 0)) * 255.0);
    int m = u_from.z;
    c &= ~int4(m & 255, (m >> 8) & 255, (m >> 16) & 255, (m >> 24) & 255);
    return float4(c) / 255.0;
}
