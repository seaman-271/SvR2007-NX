"""Moves Renut's hooks from Beautiful Katamari's D3D functions to SvR 2007's. Every binding line is rewritten:
to SvR's address when the table names one, else to the UNHOOKED form (compiles, overrides nothing).
usage: rebind.py HOOKS_DIR STATE_SETTERS.txt [--apply]"""
import re, sys, pathlib
A = {  # handler: SvR address; each identified by what the function reads, writes and calls (docs/svr2007-notes.md)
 "Direct3D_CreateDevice":0x821DECF0,"D3DDevice_Release":0x821DEB38,"D3D_XenonGpu_Initialize":0x821E5338,"D3D_InitializeApiState":0x821E4838,
 "D3D_InitializePresentationParameters":0x821E4AA8,"D3D_CDevice_Uninitialize":0x821E51A8,"KickOff":0x821DD940,"KickOffSegment":0x821DD7A0,
 "BeginRingBig":0x821DDB40,"RingBufferDeviceAllocate":0x821DCB20,"D3DDevice_SetRingBufferParameters":0x821DDC78,"D3DDevice_Swap":0x821EAB50,
 "BlockOnFence":0x821DD328,"CBlocker_Check":0x821DEA60,"D3DDevice_InsertCallback":0x821DDC20,"D3DDevice_AddRef":0x821DE9A0,
 "D3DDevice_AcquireThreadOwnership":0x821DEB90,"D3DDevice_ReleaseThreadOwnership":0x821DEBD0,"D3DDevice_GetDeviceCaps":0x821DF518,
 "D3D_SynchronizeToPresentationInterval":0x821EA9C8,"D3DDevice_SetGammaRamp_flags":0x821D7CB0,
 "D3DDevice_CreateSurface":0x821D4E10,"D3DResource_Destroy":0x821D2878,"D3D_UnlockResource":0x821D2C98,"D3DVertexBuffer_Unlock":0x821D3010,
 "D3DSurface_UnlockRect":0x821D31F0,"LockResource":0x821D2A60,"D3DVertexBuffer_Lock":0x821D2FB0,"D3DIndexBuffer_Lock":0x821D30D0,
 "D3D_Lock2DSurface":0x821D4400,"D3D_Lock3DSurface":0x821D4490,"D3DLineTexture_LockRect":0x821D4B60,"D3DSurface_LockRect":0x821D4FD0,
 "D3DVolume_LockBox":0x821D5038,"D3DSurface_GetDesc":0x821D4F38,"D3DVolume_GetDesc":0x821D4FF0,"D3DBaseTexture_GetLevelCount":0x821D4A98,
 "D3DArrayTexture_UnlockRect":0x821D31D8,"D3DConstantBuffer_Unlock":0x821D3130,"D3DTexture_GetSurfaceLevel":0x821D4AA8,
 "D3DCubeTexture_GetCubeMapSurface":0x821D4B78,"D3DVolumeTexture_GetVolumeLevel":0x821D4C40,"D3DDevice_CreateVertexBuffer":0x821D2EE8,
 "D3DDevice_CreateIndexBuffer":0x821D3020,"D3DDevice_CreateTexture":0x821D4CF0,"D3DResource_GetType":0x821D27E8,
 "D3DDevice_CreateVertexShader":0x821DB120,"D3DDevice_CreatePixelShader":0x821DB030,"D3DDevice_CreateVertexDeclaration":0x821DAEA0,
 "D3DDevice_DrawVertices":0x821D9970,"D3DDevice_DrawIndexedVertices":0x821D9D78,"D3DDevice_BeginVertices":0x821D94A0,
 "D3DDevice_EndIndexedVertices":0x821D9950,"D3DDevice_ClearF":0x821D8B38,"D3DDevice_Clear":0x821D93F0,"D3DDevice_Resolve":0x821DB9C0,
 "D3DDevice_Present":0x821EB100,"D3DDevice_SetVertexShader":0x821DACE0,"D3DDevice_SetPixelShader":0x821DAAA8,
 "D3DDevice_SetTexture":0x821D5058,"D3DDevice_SetStreamSource":0x821D79A8,"D3DDevice_SetIndices":0x821D7B58,"D3DDevice_SetVertexDeclaration":0x821DAE80,
 "D3DDevice_SetViewport":0x821D7768,"D3DDevice_SetScissorRect":0x821D76A0,"D3D_SetSurfaceClip":0x821D51D0,"D3DDevice_SetRenderTarget":0x821D7F60,
 "D3DDevice_SetDepthStencilSurface":0x821D8290,"D3D_SetSurfaceInfo":0x821D7EB8,"D3DDevice_SetShaderGPRAllocation":0x821DAF80,
 "D3DDevice_SetScreenExtentQueryMode":0x821DF558,"D3DDevice_UnsetAll":0x821DEBE0,"D3D_ResetAllState":0x821D7DC0,"D3DDevice_BlockUntilIdle":0x821DDBA8,
 "D3DDevice_SetVertexShaderConstantB":0x821DA958,"D3DDevice_SetPixelShaderConstantB":0x821DA9B0,
 "D3DDevice_SetVertexShaderConstantI":0x821DAA08,"D3DDevice_SetPixelShaderConstantI":0x821DAA58,
 "D3DDevice_GetDepthStencilSurface":0x821D7C30,"D3DDevice_GetRenderTarget":0x821D7BE8,"D3DDevice_GetStreamSource":0x821D7AD0,"D3DDevice_GetViewport":0x821D7990,
}
RAW = {"D3DResource_AddRef":0x821D2DA0,"D3DResource_Release":0x821D2E18}
hooks, states = pathlib.Path(sys.argv[1]), {}
for l in open(sys.argv[2]):
    m = re.match(r"([RS])(\d+)\s+([0-9A-F]{8}) ([0-9A-F]{8})", l)
    if m:
        k, n = m[1], int(m[2]) + (10 if m[1]=="R" else 0)
        states[f"{'Get' if 0 else 'Set'}{'Render' if k=='R' else 'Sampler'}StateHook<{n}>"] = int(m[4],16)
        states[f"Get{'Render' if k=='R' else 'Sampler'}StateHook<{n}>"] = int(m[3],16)
FOLDED = {0x8241FE10, 0x8241F180}  # the linker's shared empty functions: not D3D's alone
used, n, off = {}, 0, []
pat = re.compile(r"^(BANJO_RENUT_(?:UNHOOKED_)?HOOK(?:_RAW)?(?:_SHARED)?)\((sub_\w+)(?:, ([\w<>]+))?\)(.*)$")
for p in sorted(hooks.glob("*.cpp")):
    out = []
    for i, l in enumerate(p.read_text().split("\n"), 1):
        m = pat.match(l)
        if not m: out.append(l); continue
        fn = m[3]; raw = "RAW" in m[1]
        name = (fn or "").removesuffix("_hook")
        if raw:
            c = re.search(r"D3DResource_(AddRef|Release)_hook", l); name = f"D3DResource_{c[1]}" if c else ""
            to = RAW.get(name)
        else: to = A.get(name) or states.get(name)
        if to in FOLDED: to = None
        if to and to in used: print("  twice:", name, f"{to:08X}", "also", used[to]); to = None
        old = m[2].replace("sub_", "")
        if to:
            used[to] = name; n += 1
            out.append(f"BANJO_RENUT_HOOK{'_RAW' if raw else ''}(sub_{to:08X}{', '+fn if fn else ''}){m[4].split('//')[0].rstrip()}  // SvR 2007 {name}")
        else:
            off.append(name or old)
            if m := re.match(r"(Set|Get)RenderStateHook<(9[6-9]|100)>", name): out.append(f"// (not in SvR 2007's XDK: {name})")
            else: out.append(f"BANJO_RENUT_UNHOOKED_HOOK{'_RAW' if raw else ''}(sub_{old}{', '+fn if fn else ''}){l.split(')',1)[1].split('//')[0].rstrip()}  // not hooked in SvR 2007")
    if "--apply" in sys.argv: p.write_text("\n".join(out))
print(n, "bound;", len(off), "not:", " ".join(off)); print("table names never used:", [k for k in {**A,**RAW} if k not in used.values()])
open("out/hooked.txt","w").write("\n".join(f"{a:08X}" for a in sorted(used)))
