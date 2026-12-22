#!/usr/bin/env python3
"""讀出 Xorg 模組（xf86 驅動）宣告的 ABI 類別與版本。

用法（VM 上，需要 llvm-readelf、llvm-nm）：
  xorg-module-abi.py <解開的套件目錄>/usr/lib/xorg/modules/*/*.so
Xorg 只接受 ABI 主版本相同的模組；modesetting_drv.so 跟 Xorg 同一份
原始碼建置，它的版本就是該 Xorg 的版本（21.1：Video Driver 25.x、
XInput driver 24.x）。2026-12-22 用它確認 Alpine 的 xf86-input-libinput
1.5.0-r1 是 XInput 26.0、xf86-video-fbdev 0.5.0-r7 是 Video 28.0，
與 pmOS systemd 套件庫的 Xorg 21.1.26 不相容（docs/38）。
"""
import sys,struct,subprocess
# 解析 xf86 模組 <name>ModuleData -> XF86ModuleVersionInfo，印出 abiclass 與 abiversion
for p in sys.argv[1:]:
    d=open(p,'rb').read()
    phoff,=struct.unpack_from('<Q',d,0x20); phnum,=struct.unpack_from('<H',d,0x38)
    segs=[]
    for i in range(phnum):
        t,fl,off,va,pa,fsz,msz,al=struct.unpack_from('<IIQQQQQQ',d,phoff+i*56)
        if t==1: segs.append((va,off,fsz))
    def o(va):
        for v,of,sz in segs:
            if v<=va<v+sz: return of+va-v
    # RELA 加數
    rel={}
    out=subprocess.run(['llvm-readelf','-r',p],capture_output=True,text=True).stdout
    for l in out.splitlines():
        f=l.split()
        if len(f)>=3 and f[2]=='R_AARCH64_RELATIVE':
            rel[int(f[0],16)]=int(f[-1],16) if len(f)>3 else None
    def ptr(va):
        a=rel.get(va)
        return a if a else struct.unpack_from('<Q',d,o(va))[0]
    nm=subprocess.run(['llvm-nm','-D','--defined-only',p],capture_output=True,text=True).stdout
    for l in nm.splitlines():
        if l.endswith('ModuleData'):
            md=int(l.split()[0],16); v=ptr(md)
            c=ptr(v+32); abi,=struct.unpack_from('<I',d,o(v+40))
            mc=ptr(v+48)
            s=lambda a: d[o(a):d.index(b'\0',o(a))].decode()
            print(p.split('/')[-1], s(c), f"{abi>>16}.{abi&0xffff}", s(mc))
