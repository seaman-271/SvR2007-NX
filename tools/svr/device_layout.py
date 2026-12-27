"""Katamari (XDK 2.0.5632) -> SvR 2007 (2.0.3215) D3DDevice offsets, for the constants named in d3d.h and d3d_native.h.

Each zone is held at both ends by a field read in SvR's own code (ANCHORS). An offset in no zone is
reported as UNPROVEN and left alone; it has to be found by hand before the renderer is built.
usage: device_layout.py GPU_DIR [--apply]
"""
import re, sys, pathlib
ANCHORS = {  # Katamari: (SvR, where SvR's code shows it)
    0x480: (0x400, "SetTexture 821D5058"), 0x2888: (0x2808, "SetDepthStencil 821D8290: stw 10248"),
    0x28C4: (0x2844, "SetScissorRect: stw 10308"), 0x28DC: (0x285C, "ColorWriteEnable: 10332"),
    0x2934: (0x28B4, "ZEnable: 10420"), 0x2960: (0x28E0, "SrcBlend: 10464"), 0x2978: (0x28F8, "TessellationMode: 10488"),
    0x29D0: (0x2950, "DiscardBandX: 10576"), 0x2A5C: (0x29DC, "DepthBias: 10716"),
    0x2A9C: (0x2A1C, "SetTexture: fence tag 10780"), 0x2AA0: (0x2A20, "SetTexture: tag mask 10784"),
    0x2ABC: (0x2A38, "SetViewport: flags 10808"), 0x2ABF: (0x2A3B, "SetDepthStencil: 10811"),
    0x2E24: (0x2D20, "SetVertexDeclaration 821DAE80"),
    0x2E30: (0x2D30, "SetStreamSource: lbz 11568+n"),
    0x2E40: (0x2D48, "SrcBlend: 11592"), 0x2E8C: (0x2D94, "MagFilter: 11668"), 0x2EDA: (0x2DE2, "MagFilterZ: 11746"),
    0x2EF4: (0x2DFC, "HighPrecisionBlend: 11772"), 0x3090: (0x2F98, "SetRenderTarget"), 0x30A4: (0x2FAC, "SetStreamSource"),
    0x30E8: (0x2FF0, "SetStreamSource"), 0x30F8: (0x3000, "SetTexture"), 0x3160: (0x3068, "SetViewport: 12392"),
    0x317C: (0x3080, "SetScissorRect: 12416"), 0x3190: (0x3094, "SetVertexShader: 12436"),
    0x31A4: (0x30A8, "SetRenderTarget: 12456"), 0x31B0: (0x30B4, "SetViewport: 12468"),
    0x3374: (0x3274, "SetViewport: 12916"), 0x3504: (0x33B8, "PresentInterval: 13240"),
}
keys = sorted(ANCHORS)
def move(off):
    if off in ANCHORS: return ANCHORS[off][0]
    lo = max((k for k in keys if k < off), default=None); hi = min((k for k in keys if k > off), default=None)
    if lo is None or hi is None: return None
    a, b = ANCHORS[lo][0] - lo, ANCHORS[hi][0] - hi
    return off + a if a == b else None
if __name__ == "__main__":
    gpu, apply = pathlib.Path(sys.argv[1]), "--apply" in sys.argv
    pat = re.compile(r"^(constexpr u32 (\w+) = )(0x[0-9A-F]{4}|\d{5})(;.*)$")
    skip = {"kDeviceAllocSize", "kDeviceSnapshotSize"}
    moved = unproven = 0
    for name in ("d3d/d3d.h", "d3d/d3d_native.h", "d3d/d3d_native_state.cpp"):
        p = gpu / name; out = []
        for n, line in enumerate(p.read_text().split("\n"), 1):
            m = pat.match(line); v = int(m[3], 0) if m else 0
            if m and 0x480 <= v < 0x5800 and m[2] not in skip and "Table" not in m[2] and "kTouch" not in m[2]:
                new = move(v)
                if new is None: unproven += 1; print(f"UNPROVEN {name}:{n} {m[2]} {v:#06x}")
                else: moved += 1; line = f"{m[1]}0x{new:04X};  // SvR 2007 (Katamari 0x{v:04X})"; print(f"  {m[2]:32} {v:#06x} -> {new:#06x}")
            out.append(line)
        if apply: p.write_text("\n".join(out))
    print(moved, "moved,", unproven, "unproven", "(applied)" if apply else "(dry run)")
