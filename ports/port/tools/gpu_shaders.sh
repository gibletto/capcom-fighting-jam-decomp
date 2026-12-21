#!/bin/sh
# gpu_shaders.sh: port/gpu/gpu_gs.hlsl into port/gpu/gpu_gs_shaders.h, as DXBC (5.1, for Direct3D 12) and SPIR-V (for
# Vulkan), and port/gpu/gpu_gs.glsl into port/gpu/gpu_gs_glsl.h as a string (for OpenGL). Run from the top after
# changing a shader, and commit them all. FXC: the Windows SDK's fxc.exe; DXC: DirectXShaderCompiler v1.9.2609
# (dxc_2026_09_29.zip from its GitHub releases, sha256 ad31b1fc8443175d...).
set -e
FXC=${FXC:-"/c/Program Files (x86)/Windows Kits/10/bin/10.0.26100.0/x64/fxc.exe"}
DXC=${DXC:-../../deps/dxc/x64/dxc.exe}
IN=port/gpu/gpu_gs.hlsl
OUT=port/gpu/gpu_gs_shaders.h
TMP=$(mktemp -d)
W=$(cygpath -w "$TMP")
export MSYS_NO_PATHCONV=1
"$FXC" /nologo /T vs_5_1 /E vs_main /O3 /Fo "$W\\vs.dxbc" $IN > /dev/null
"$FXC" /nologo /T ps_5_1 /E ps_main /O3 /Fo "$W\\ps.dxbc" $IN > /dev/null
"$DXC" -nologo -spirv -fspv-target-env=vulkan1.0 -fvk-use-dx-layout -T vs_6_0 -E vs_main -O3 -Fo "$W\\vs.spv" $IN
"$DXC" -nologo -spirv -fspv-target-env=vulkan1.0 -fvk-use-dx-layout -T ps_6_0 -E ps_main -O3 -Fo "$W\\ps.spv" $IN
"$FXC" /nologo /T vs_5_1 /E vs_present /O3 /Fo "$W\\pvs.dxbc" $IN > /dev/null
"$FXC" /nologo /T ps_5_1 /E ps_present /O3 /Fo "$W\\pps.dxbc" $IN > /dev/null
"$DXC" -nologo -spirv -fspv-target-env=vulkan1.0 -fvk-use-dx-layout -T vs_6_0 -E vs_present -O3 -Fo "$W\\pvs.spv" $IN
"$DXC" -nologo -spirv -fspv-target-env=vulkan1.0 -fvk-use-dx-layout -T ps_6_0 -E ps_present -O3 -Fo "$W\\pps.spv" $IN

array() {
    echo "static const unsigned char $1[] = {"
    od -An -v -tu1 "$2" | sed 's/  */ /g; s/^ //; s/ $//; s/ /, /g; s/$/,/; s/^/    /'
    echo "};"
}

{
    echo "/* gpu_gs_shaders.h  gpu_gs.hlsl, built by port/tools/gpu_shaders.sh with fxc and dxc: do not edit */"
    echo
    array gpu_vs_dxbc "$TMP/vs.dxbc"
    echo
    array gpu_ps_dxbc "$TMP/ps.dxbc"
    echo
    array gpu_vs_spirv "$TMP/vs.spv"
    echo
    array gpu_ps_spirv "$TMP/ps.spv"
    echo
    array gpu_present_vs_dxbc "$TMP/pvs.dxbc"
    echo
    array gpu_present_ps_dxbc "$TMP/pps.dxbc"
    echo
    array gpu_present_vs_spirv "$TMP/pvs.spv"
    echo
    array gpu_present_ps_spirv "$TMP/pps.spv"
} > "$OUT"
echo "$OUT"
# (the GLSL has no backslashes or double quotes to escape)
{
    echo "/* gpu_gs_glsl.h  gpu_gs.glsl, by port/tools/gpu_shaders.sh: do not edit */"
    echo
    echo "static const char gpu_gs_glsl[] ="
    sed 's/^/    "/; s/$/\\n"/' port/gpu/gpu_gs.glsl
    echo "    ;"
} > port/gpu/gpu_gs_glsl.h
echo port/gpu/gpu_gs_glsl.h
