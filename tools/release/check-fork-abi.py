#!/usr/bin/env python3
"""檢查 fork 套件與 Alpine 之間的介面落差。

背景（2026-12-22）：pmOS systemd 套件庫的 xorg-server 停在 999921.1.26，
Alpine 已升到 Xorg 26.1，並把 xf86-input-libinput、xf86-video-fbdev 等驅動
以新的模組 ABI 重編。apk 只看套件名稱與 so: 相依，看不出 Xorg 模組 ABI，
於是裝 Xfce 後 X11 起不來。這支程式把同類風險列出來：

  1. 找出「fork」：同一個 origin 同時出現在 Alpine 與非 Alpine 套件庫
     （pmOS、pmOS systemd、begonia），且 apk 會選非 Alpine 那份
     （版本號以 9999 開頭或比 Alpine 高）。
  2. 去掉 9999 前綴得到 fork 的基準版本，跟 Alpine 現行版本比；
     Alpine 較新就標為「落後」。
  3. 對每個落後的 fork，列出 Alpine 中其他 origin、相依於這個 fork
     （套件名、so:、pc:）的套件，並標出：
       - so: 版本對不上（apk 會擋，或裝不起來）
       - 相依附帶版本條件（>=、= 等），fork 可能不滿足
       - 屬於已知「外掛 ABI」的情況（Xorg 模組等），apk 看不出來

用法：
  check-fork-abi.py 目錄/          目錄下每個子目錄放一份 APKINDEX，
                                   子目錄名以 alpine- 開頭者視為 Alpine。
取得索引（公開資料）：
  curl -sfL <repo>/aarch64/APKINDEX.tar.gz | tar -xzf - -C <name> APKINDEX
begonia 套件庫用 VM 上 ~/release/apk/aarch64/APKINDEX.tar.gz。
"""
import os
import re
import sys

# 外掛 ABI 由主程式在執行時檢查、apk 不知道的情況。
# key：fork 的 origin；value：(說明, 判斷反向相依是否屬於外掛的規則)
PLUGIN_ABI = {
    "xorg-server": ("Xorg 模組 ABI（video／input driver 的 ABI 主版本要相同）",
                    re.compile(r"^xf86-(video|input)-")),
    "networkmanager": ("NetworkManager 外掛目錄 /usr/lib/NetworkManager/<版本>/",
                       re.compile(r"^networkmanager-")),
    "pulseaudio": ("PulseAudio 模組目錄 /usr/lib/pulseaudio/modules（依版本）",
                   re.compile(r"^pulseaudio-")),
    "ppp": ("pppd 外掛目錄 /usr/lib/pppd/<版本>/", re.compile(r".")),
    "libva": ("libva 驅動入口 __vaDriverInit_1_<minor>", re.compile(r"_drv_video|libva-")),
    "mesa": ("Mesa 驅動與 libgallium 須同一次建置", re.compile(r"^mesa-")),
    "gstreamer": ("GStreamer 外掛版本檢查（主.次版本）", re.compile(r"^gst-")),
}


def parse_index(path):
    pkgs, cur = [], {}
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                if cur:
                    pkgs.append(cur)
                cur = {}
                continue
            k, _, v = line.partition(":")
            cur[k] = v
    if cur:
        pkgs.append(cur)
    return pkgs


_SUFFIX = {"alpha": -4, "beta": -3, "pre": -2, "rc": -1, "": 0,
           "cvs": 1, "svn": 2, "git": 3, "hg": 4, "p": 5}


def vkey(v):
    """apk 版本號的近似排序鍵。"""
    m = re.match(r"^(.*?)(?:-r(\d+))?$", v)
    body, rel = m.group(1), int(m.group(2) or 0)
    main, *sufs = body.split("_")
    parts = []
    for tok in re.findall(r"\d+|[a-z]+", main):
        parts.append((0, int(tok)) if tok.isdigit() else (1, tok))
    sk = []
    for s in sufs:
        mm = re.match(r"([a-z]+)(\d*)", s)
        if mm:
            sk.append((_SUFFIX.get(mm.group(1), 0), int(mm.group(2) or 0)))
    sk.append((0, 0))
    return (parts, sk, rel)


def strip9999(v):
    return v[4:] if v.startswith("9999") else v


def dep_name(d):
    d = d.lstrip("!")
    m = re.match(r"^([^<>=~]+)([<>=~].*)?$", d)
    return m.group(1), (m.group(2) or "")


def main(root):
    repos = {}
    for name in sorted(os.listdir(root)):
        p = os.path.join(root, name, "APKINDEX")
        if os.path.isfile(p):
            repos[name] = parse_index(p)
    alp = {n: r for n, r in repos.items() if n.startswith("alpine-")}
    other = {n: r for n, r in repos.items() if not n.startswith("alpine-")}

    # origin -> 最高版本（Alpine／非 Alpine 分開）
    def best(rs):
        out = {}
        for rname, pk in rs.items():
            for p in pk:
                o = p.get("o", p["P"])
                if p["P"] != o:
                    continue
                if o not in out or vkey(p["V"]) > vkey(out[o][0]):
                    out[o] = (p["V"], rname)
        return out

    a_best, o_best = best(alp), best(other)

    # Alpine 端：每個 origin 提供的名稱
    a_provides = {}
    for pk in alp.values():
        for p in pk:
            o = p.get("o", p["P"])
            names = {p["P"]}
            for pr in p.get("p", "").split():
                names.add(pr.split("=")[0])
            a_provides.setdefault(o, set()).update(names)
    # fork 端實際提供的 so:
    o_provides = {}
    for pk in other.values():
        for p in pk:
            o = p.get("o", p["P"])
            for pr in p.get("p", "").split():
                o_provides.setdefault(o, set()).add(pr.split("=")[0])
            o_provides.setdefault(o, set()).add(p["P"])

    lag = []
    for o, (ov, orepo) in sorted(o_best.items()):
        if o not in a_best:
            continue
        av, arepo = a_best[o]
        if vkey(ov) <= vkey(av):
            continue  # apk 會選 Alpine，不算 fork
        base = strip9999(ov)
        if vkey(base.split("-r")[0]) < vkey(av.split("-r")[0]):
            lag.append((o, ov, orepo, av, arepo))

    print(f"# fork 落後 Alpine：{len(lag)} 個\n")
    for o, ov, orepo, av, arepo in lag:
        prov = a_provides.get(o, set())
        fprov = o_provides.get(o, set())
        print(f"## {o}: fork {ov}（{orepo}） < Alpine {av}（{arepo}）")
        if o in PLUGIN_ABI:
            print(f"   外掛 ABI：{PLUGIN_ABI[o][0]}")
        hits = []
        for rname, pk in alp.items():
            for p in pk:
                po = p.get("o", p["P"])
                if po == o:
                    continue
                for d in p.get("D", "").split():
                    n, cond = dep_name(d)
                    if n in prov:
                        flag = []
                        if n.startswith("so:") and n not in fprov:
                            flag.append("fork 沒有這個 so:")
                        if cond:
                            flag.append(f"版本條件 {cond}")
                        if o in PLUGIN_ABI and PLUGIN_ABI[o][1].search(p["P"]):
                            flag.append("外掛")
                        hits.append((p["P"], p["V"], n, ", ".join(flag)))
        risky = [h for h in hits if h[3]]
        print(f"   Alpine 反向相依 {len(hits)} 個，需注意 {len(risky)} 個")
        for h in sorted(risky)[:40]:
            print(f"   - {h[0]} {h[1]}  相依 {h[2]}  ⇒ {h[3]}")
        # 外掛常常不在執行期相依主程式（例如 xf86 驅動只在 -dev 相依
        # xorg-server），所以另外依名稱找，並看是否在 Alpine 新版之後才建置。
        if o in PLUGIN_ABI:
            t_new = min((int(p.get("t", 0)) for pk in alp.values() for p in pk
                         if p.get("o", p["P"]) == o and p["V"] == av), default=0)
            seen = {h[0] for h in hits}
            late = []
            for pk in alp.values():
                for p in pk:
                    if p.get("o", p["P"]) == o or p["P"] in seen:
                        continue
                    if not PLUGIN_ABI[o][1].search(p["P"]) or p["P"].endswith(("-doc", "-dev", "-lang")):
                        continue
                    if int(p.get("t", 0)) >= t_new:
                        late.append(f"{p['P']} {p['V']}")
            print(f"   依名稱找到、在 Alpine {o} {av} 之後建置的外掛 {len(late)} 個"
                  "（很可能已改用新 ABI）：")
            for x in sorted(late)[:40]:
                print(f"   - {x}")
        print()


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".")
