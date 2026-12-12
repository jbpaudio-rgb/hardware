"""Drop the routed tracks and vias that break a rule the router did not know (unplated holes with a copper ring,
board-edge clearance); finish.py then routes those connections again."""
import json, math
import pcb
from pcb import pads_abs, inside_board

R = json.load(open("build/routes.json"))
holes = [q for q in pads_abs if q["kind"] == "np"]


def seg_dist(p, a, b):
    ax, ay = a; bx, by = b; dx, dy = bx - ax, by - ay
    L2 = dx * dx + dy * dy
    t = 0 if L2 == 0 else max(0, min(1, ((p[0] - ax) * dx + (p[1] - ay) * dy) / L2))
    return math.hypot(ax + t * dx - p[0], ay + t * dy - p[1])


def bad_seg(s):
    for q in holes:
        if seg_dist((q["x"], q["y"]), s["a"], s["b"]) < max(q["drill"] or 0, q["w"]) / 2 + 0.13 + s["w"] / 2:
            return True
    n = max(2, int(math.hypot(s["b"][0] - s["a"][0], s["b"][1] - s["a"][1]) / 0.2))
    for k in range(n + 1):
        x = s["a"][0] + (s["b"][0] - s["a"][0]) * k / n; y = s["a"][1] + (s["b"][1] - s["a"][1]) * k / n
        if not inside_board((x, y), 0.3 + s["w"] / 2):
            return True
    return False


def bad_via(v):
    for q in holes:
        if math.hypot(v["x"] - q["x"], v["y"] - q["y"]) < max(q["drill"] or 0, q["w"]) / 2 + 0.25 + 0.3:
            return True
    return not inside_board((v["x"], v["y"]), 0.6)


ns, nv = len(R["segs"]), len(R["vias"])
R["segs"] = [s for s in R["segs"] if not bad_seg(s)]
R["vias"] = [v for v in R["vias"] if not bad_via(v)]
print("dropped", ns - len(R["segs"]), "tracks and", nv - len(R["vias"]), "vias")
json.dump(R, open("build/routes.json", "w"))
