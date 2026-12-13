# Local grid router for the last open connections (fine pitch : 0.15 mm track, 0.15 mm clearance, 0.5/0.25 vias).
import pcbnew, sys, re, math, heapq
import numpy as np
f, rpt = sys.argv[1], sys.argv[2]
ONLY_GND = len(sys.argv) > 3 and sys.argv[3] == "gnd"
b = pcbnew.LoadBoard(f)
mm, tm = pcbnew.FromMM, pcbnew.ToMM
G = float(__import__("os").environ.get("GRID", "0.05"))
import os
TW, CL, VD, VDR = [float(v) for v in os.environ.get("FR", "0.15,0.16,0.5,0.25").split(",")]
LAY = [pcbnew.F_Cu, pcbnew.In1_Cu, pcbnew.In2_Cu, pcbnew.B_Cu]
LN = {"F.Cu": 0, "In1.Cu": 1, "In2.Cu": 2, "B.Cu": 3}
VIA_COST = 30

def parse(rpt):
    t = open(rpt).read(); u = t[t.index("unconnected pads"):]
    out = []
    for a, c in re.findall(r'\[unconnected_items\].*?\n.*?\n\s*(@.*?)\n\s*(@.*?)\n', u):
        def info(s):
            x, y = map(float, re.search(r'@\(([-\d.]+) mm, ([-\d.]+) mm\)', s).group(1, 2))
            net = re.search(r'\[(\S+)\]', s).group(1)
            lay = re.search(r' on (\S+\.Cu)', s)
            pth = "PTH" in s
            return x, y, net, (None if pth or not lay else LN.get(lay.group(1))), ("Zone" in s)
        A, B_ = info(a), info(c)
        out.append((A, B_))
    return out

def items_in(x0, y0, x1, y1):
    res = []
    box = pcbnew.BOX2I(pcbnew.VECTOR2I(mm(x0), mm(y0)), pcbnew.VECTOR2I(mm(x1 - x0), mm(y1 - y0)))
    for t in b.GetTracks():
        if t.GetBoundingBox().Intersects(box): res.append(t)
    for fp in b.GetFootprints():
        if not fp.GetBoundingBox(False, False).Intersects(box): continue
        for p in fp.Pads():
            if p.GetBoundingBox().Intersects(box): res.append(p)
    return res

def seg_dist(px, py, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay; L = dx * dx + dy * dy
    if L == 0: return np.hypot(px - ax, py - ay)
    t = np.clip(((px - ax) * dx + (py - ay) * dy) / L, 0, 1)
    return np.hypot(px - (ax + t * dx), py - (ay + t * dy))

def route(A, B_, net, goals=None):
    ax, ay, _, al, _ = A; bx, by, _, bl, _ = B_
    m = 6.0 if goals is None else 11.0
    x0, y0 = min(ax, bx) - m, min(ay, by) - m; x1, y1 = max(ax, bx) + m, max(ay, by) + m
    nx, ny = int((x1 - x0) / G) + 1, int((y1 - y0) / G) + 1
    X, Y = np.meshgrid(x0 + np.arange(nx) * G, y0 + np.arange(ny) * G)
    blocked = np.zeros((4, ny, nx), bool); vblock = np.zeros((ny, nx), bool)
    own = np.zeros((4, ny, nx), bool)
    edge = b.GetBoardEdgesBoundingBox()
    out = (X < tm(edge.GetLeft()) + 0.5) | (X > tm(edge.GetRight()) - 0.5) | (Y < tm(edge.GetTop()) + 0.5) | (Y > tm(edge.GetBottom()) - 0.5)
    for it in items_in(x0, y0, x1, y1):
        same = it.GetNetname() == net
        if it.GetClass() in ("PCB_TRACK", "PCB_ARC"):
            s, e = it.GetStart(), it.GetEnd(); w = tm(it.GetWidth()) / 2
            d = seg_dist(X, Y, tm(s.x), tm(s.y), tm(e.x), tm(e.y))
            L = LN.get(b.GetLayerName(it.GetLayer()))
            if L is None: continue
            if same: own[L] |= d < w
            else:
                blocked[L] |= d < w + CL + TW / 2
                vblock |= d < w + CL + VD / 2
        elif it.GetClass() == "PCB_VIA":
            c = it.GetPosition(); r = tm(it.GetWidth()) / 2
            d = np.hypot(X - tm(c.x), Y - tm(c.y))
            if same: own |= d < r
            else:
                blocked |= d < r + CL + TW / 2; vblock |= d < r + CL + VD / 2
        else:  # pad
            bb = it.GetBoundingBox(); c = it.GetPosition()
            hx, hy = tm(bb.GetWidth()) / 2, tm(bb.GetHeight()) / 2; cx, cy = tm(bb.GetCenter().x), tm(bb.GetCenter().y)
            ddx = np.maximum(np.abs(X - cx) - hx, 0); ddy = np.maximum(np.abs(Y - cy) - hy, 0); d = np.hypot(ddx, ddy)
            thr = it.GetAttribute() in (pcbnew.PAD_ATTRIB_PTH, pcbnew.PAD_ATTRIB_NPTH)
            for L, lay in enumerate(LAY):
                if not (thr or it.IsOnLayer(lay)): continue
                if same: own[L] |= d <= 0.01
                else: blocked[L] |= d < CL + TW / 2
            if not same: vblock |= d < CL + VD / 2
            elif not thr: vblock |= d < VD / 2 + 0.1
    if b.GetCopperLayerCount() == 4:   # main board : corner notches for the panel screw bosses
        for cx_, cy_ in ((52.0, 52.5), (268.0, 52.5), (52.0, 167.5), (268.0, 167.5)):
            out |= (np.abs(X - cx_) < 10.5) & (np.abs(Y - cy_) < 10.5)
    blocked[:, out] = True; vblock |= out
    if b.GetCopperLayerCount() == 2: blocked[1:3] = True
    blocked &= ~own
    def cell(x, y): return int(round((y - y0) / G)), int(round((x - x0) / G))
    sj, si = cell(ax, ay)[1], cell(ax, ay)[0]
    tj, ti = cell(bx, by)[1], cell(bx, by)[0]
    start = [(L, si, sj) for L in range(4) if (al is None or L == al) and own[L, si, sj]]
    if not start: start = [(al if al is not None else 3, si, sj)]
    goal = set((L, ti, tj) for L in range(4) if (bl is None or L == bl))
    if goals:
        goal = set()
        for (gx, gy) in goals:
            if x0 < gx < x1 and y0 < gy < y1 and math.hypot(gx - ax, gy - ay) > (1.2 if len(goals) < 5 else 2.5):
                gi, gj = cell(gx, gy)
                for L in range(4): goal.add((L, gi, gj))
        if not goal: return False
        ti, tj = cell(*min(goals, key=lambda g: math.hypot(g[0] - ax, g[1] - ay)))
    # also accept any own-net copper of the B cluster near the B point
    h = lambda L, i, j: math.hypot(i - ti, j - tj)
    dist = {}; prev = {}; pq = []
    for s in start: dist[s] = 0; heapq.heappush(pq, (h(*s), 0, s))
    MOV = [(0, 1, 1), (0, -1, 1), (1, 0, 1), (-1, 0, 1), (1, 1, 1.414), (1, -1, 1.414), (-1, 1, 1.414), (-1, -1, 1.414)]
    found = None; n = 0
    while pq:
        _, dcur, u = heapq.heappop(pq)
        if dist.get(u, 1e18) < dcur: continue
        if u in goal: found = u; break
        n += 1
        if n > 600000: break
        L, i, j = u
        for di, dj, c in MOV:
            v = (L, i + di, j + dj)
            if not (0 <= v[1] < ny and 0 <= v[2] < nx) or blocked[v]: continue
            nd = dcur + c
            if nd < dist.get(v, 1e18): dist[v] = nd; prev[v] = u; heapq.heappush(pq, (nd + h(*v), nd, v))
        if not vblock[i, j]:
            for L2 in range(4):
                if L2 == L or blocked[L2, i, j]: continue
                v = (L2, i, j); nd = dcur + VIA_COST
                if nd < dist.get(v, 1e18): dist[v] = nd; prev[v] = u; heapq.heappush(pq, (nd + h(*v), nd, v))
    if not found: return False
    path = [found]
    while path[-1] in prev: path.append(prev[path[-1]])
    path.reverse()
    ni = b.FindNet(net)
    P = lambda i, j: pcbnew.VECTOR2I(mm(x0 + j * G), mm(y0 + i * G))
    # compress straight runs
    k = 0
    while k < len(path) - 1:
        L, i, j = path[k]
        if path[k + 1][0] != L:
            v = pcbnew.PCB_VIA(b); v.SetPosition(P(i, j)); v.SetWidth(mm(VD)); v.SetDrill(mm(VDR)); v.SetNet(ni); b.Add(v)
            k += 1; continue
        di, dj = path[k + 1][1] - i, path[k + 1][2] - j
        e = k + 1
        while e + 1 < len(path) and path[e + 1][0] == L and path[e + 1][1] - path[e][1] == di and path[e + 1][2] - path[e][2] == dj: e += 1
        t = pcbnew.PCB_TRACK(b); t.SetStart(P(i, j)); t.SetEnd(P(path[e][1], path[e][2])); t.SetWidth(mm(TW)); t.SetLayer(LAY[L]); t.SetNet(ni); b.Add(t)
        k = e
    return True

pairs = parse(rpt)
if ONLY_GND:
    vias = [(tm(v.GetPosition().x), tm(v.GetPosition().y)) for v in b.GetTracks() if v.GetClass() == "PCB_VIA" and v.GetNetname() == "GND"]
    vias += [(tm(fp.GetPosition().x) + 0, tm(fp.GetPosition().y)) for fp in [] ]
    pads = set()
    for A, B_ in pairs:
        for E in (A, B_):
            if E[2] == "GND" and not E[4]: pads.add(E)
    ok = bad = 0
    for E in pads:
        if route(E, E, "GND", vias): ok += 1
        else: bad += 1; print("FAILED GND", E[:2])
    print("gnd routed", ok, "failed", bad); b.Save(f); sys.exit()
ok = bad = 0
for A, B_ in pairs:
    net = A[2]
    if (net == "GND") != ONLY_GND: continue
    if A[4] or B_[4]: continue          # zone endpoints : handled by stitching
    if route(A, B_, net): ok += 1
    else: bad += 1; print("FAILED", net, A[:2], B_[:2])
print("routed", ok, "failed", bad)
b.Save(f)
