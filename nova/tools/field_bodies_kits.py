"""Body kits for Nova's field species: one builder per family of native Alpha rigs.

Each builder takes a species `spec` (palette, silhouette choices and a signature
feature taken from the species and its drop) and writes every part of the rig at
the rig part's own canvas size, sized to the volume the Alpha part fills, so the
native joints, walk and attack poses still fit. See field_bodies.py.
"""
import math
from field_bodies import EYE, WHITE, Part, shade
from field_bodies_dims import CANVAS, OCCUPIED


def part(rig, name):
    return Part(*CANVAS[rig][name])


def box_of(rig, name):
    (x0, x1), (y0, y1), (z0, z1) = OCCUPIED[rig][name]
    c = ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)
    r = ((x1 - x0) / 2 + .5, (y1 - y0) / 2 + .5, (z1 - z0) / 2 + .5)
    return c, r, (x0, x1, y0, y1, z0, z1)


def mix(a, b, t):
    return tuple(round(p + (q - p) * t) for p, q in zip(a, b))


def pattern(p, kind, main, accent, test=lambda x, y, z: True):
    """Paint a coat or shell pattern on the surface voxels."""
    if not kind:
        return
    for (x, y, z) in list(p):
        if not test(x, y, z) or not p.surface(x, y, z):
            continue
        hit = {
            "stripes": y % 3 == 0,
            "bands": z % 3 == 0,
            "spots": (x * 7 + y * 5 + z * 3) % 11 == 0,
            "dapple": (x * 3 + y * 5 + z * 7) % 7 == 0,
            "plates": (x + y) % 4 == 0 or (x - y) % 4 == 0,
            "ridge": abs(x - (p.w - 1) / 2) < 1 and z >= p.h - 4,
            "saddle": z >= p.h * .55,
            "chevrons": (y + abs(x - (p.w - 1) / 2)) % 4 == 0,
            "veins": (x * 5 + y * 3 + z) % 9 == 0 or (x + z * 2) % 13 == 0,
            "scales": (x + y // 2) % 2 == 0 and z >= p.h * .4,
        }[kind]
        if hit:
            p[x, y, z] = accent


def eyes(p, xs, y, z, iris=EYE, glint=None):
    """Eyes on the face: each sits on the frontmost voxel of its column, never buried inside."""
    for x in xs:
        front = [yy for yy in range(p.d) if (x, yy, z) in p]
        at = max(front) if front and max(front) >= y else y
        p.put(x, at, z, iris)
        if glint:
            p.put(x, at, z + 1, glint)


# ------------------------------------------------------------------- beetles and grubs
def beetle(rig, slug, s):
    """Whole-body head canvas (barkbeetle / snoutbeetle / lemonbeetle / firebeetle)."""
    main, dark, light = s["shell"]
    belly = s.get("belly", shade(main, .7))
    p = part(rig, "head")
    W, D, H = p.w, p.d, p.h
    cx = (W - 1) / 2
    form = s.get("form", "beetle")
    if form == "grub":
        for i, y in enumerate(range(1, D - 6, 2)):
            r = 3.2 + 2.4 * math.sin(math.pi * (y + 1) / (D - 5))
            p.bead((cx, y + .5, r * .8), (r, 1.3, r * .85), main if i % 2 else light)
        p.recolor(lambda x, y, z: y % 2 == 0 and z >= 2, dark)
        head_y = D - 5
    elif form == "mite":
        p.bead((cx, 9, 4), (cx + .2, 8.5, 4.4), main)
        head_y = D - 4
    elif form == "weevil":
        p.bead((cx, 8, 4), (cx - 1.2, 7.4, 4.2), main)
        head_y = D - 7
    else:
        p.bead((cx, 8.5, 3.6), (cx + .3, 8.2, 4.4), main)
        p.recolor(lambda x, y, z: abs(x - cx) < .9 and z >= 4, dark)  # elytra seam
        head_y = D - 6
    p.recolor(lambda x, y, z: z <= 1, belly)
    pattern(p, s.get("pattern"), main, s.get("accent", light), lambda x, y, z: z >= 3 and y < head_y)
    hr = s.get("head_r", (3.2, 2.6, 2.4))
    p.bead((cx, head_y + 1, 3.2), hr, s.get("head", dark))
    ex = (round(cx - hr[0] + .6), round(cx + hr[0] - .6))
    eyes(p, ex, head_y + 2, 4, s.get("eye", EYE), s.get("glint"))
    snout = s.get("snout", "mandible")
    tip = s.get("tip", light)
    fy = head_y + hr[1]
    if snout == "auger":
        for i in range(5):
            r = 1.6 - i * .28
            p.bead((cx, fy + i, 3), (r, .6, r), tip if i % 2 else dark)
    elif snout == "drill":
        p.line([(cx, fy, 3, .9), (cx, D - .5, 2, .5)], tip)
    elif snout == "bill":
        p.line([(cx, fy, 3.5, 1.1), (cx, D - .5, 3, .6)], tip)
    elif snout == "horn":
        p.line([(cx, fy - .5, 4.5, 1.1), (cx, fy + 1.5, 7, .8), (cx, fy + 1, H - .5, .5)], tip)
    else:  # mandibles
        for side in (-1, 1):
            p.line([(cx + side * 1.6, fy, 2.5, .8), (cx + side * 2.2, fy + 2, 2.5, .6), (cx + side * .8, D - .6, 2.5, .5)], tip)
    for kind, col in s.get("extras", ()):
        if kind == "spikes":
            for x, y in ((cx - 3, 5), (cx + 3, 5), (cx, 9), (cx - 2.5, 12), (cx + 2.5, 12), (cx, 3)):
                p.line([(x, y, 5, .8), (x, y - .5, H - .5, .4)], col)
        elif kind == "burrs":
            for x, y in ((cx - 4, 6), (cx + 4, 9), (cx - 2, 12), (cx + 2, 3)):
                p.bead((x, y, 6), (1.2, 1.2, 1.2), col)
        elif kind == "crystal":
            for x, y, h in ((cx - 2, 7, 8), (cx + 2, 9, 8), (cx, 5, 8)):
                p.line([(x, y, 5, 1.0), (x, y, h, .5)], col)
        elif kind == "comb":
            for (x, y, z) in list(p):
                if z >= 6 and y < head_y and (x + 2 * y) % 3 == 0:
                    p[x, y, z] = col
        elif kind == "ink":
            for x, y in ((cx - 3, 5), (cx + 2, 8), (cx - 1, 12), (cx + 4, 4)):
                p.put(round(x), y, 7, col)
                p.put(round(x) + 1, y, 7, col)
        elif kind == "glow":
            for (x, y, z) in list(p):
                if p.surface(x, y, z) and z >= 2 and (x * 3 + y + z) % 9 == 0 and y < head_y:
                    p[x, y, z] = col
        elif kind == "gold":
            p.recolor(lambda x, y, z: z >= 5 and y < head_y and (y // 2) % 2 == 0, col)
    p.save("body-%s-head.cub" % slug)
    f = part(rig, "foot")
    leg = s.get("leg", dark)
    f.line([(1, 0, 5, .6), (1, 3, 5, .6), (1, 6, 3, .55), (1, 8, 0, .5)], leg)
    f.put(1, 8, 0, tip)
    f.save("body-%s-foot.cub" % slug)


# ------------------------------------------------------------------- flying insects
def flyer(rig, slug, s):
    """hornet / fly / mosquito / midge: head, body (vertical thorax over abdomen), feet, wings."""
    main, dark, light = s["body"]
    h = part(rig, "head")
    c, r, (x0, x1, y0, y1, z0, z1) = box_of(rig, "head")
    hr = s.get("head_r", (min(r[0], 2.8), min(r[1], 2.8), min(r[2], 2.6)))
    h.bead(c, hr, main)
    eye = s.get("eye", EYE)
    for side in (-1, 1):
        h.bead((c[0] + side * hr[0] * .8, c[1] + hr[1] * .4, c[2] + .5), (1.5, 1.5, 1.6), eye)
    if s.get("antennae", True):
        ant = s.get("antenna", dark)
        for side in (-1, 1):
            h.line([(c[0] + side, c[1] + 1, c[2] + hr[2], .5), (c[0] + side * 2.5, min(h.d - 1, c[1] + 4), min(h.h - 1, c[2] + hr[2] + 3), .45)], ant)
    if s.get("proboscis"):
        h.line([(c[0], c[1] + hr[1], c[2] - 1, .6), (c[0], h.d - 1, c[2] - 2.5, .45)], s["proboscis"])
    h.save("body-%s-head.cub" % slug)
    b = part(rig, "body")
    c, r, (x0, x1, y0, y1, z0, z1) = box_of(rig, "body")
    form = s.get("form", "wasp")
    top = z1 - 2.5
    if form == "moth":
        b.bead((c[0], c[1], c[2]), (r[0] * .8, r[1] * .8, r[2] * .9), main)
        pattern(b, "bands", main, dark)
    elif form == "dragonfly":
        b.bead((c[0], c[1], top), (2.6, 2.6, 2.6), main)
        b.line([(c[0], c[1], top - 2, 1.6), (c[0], c[1], z0 + .5, .9)], main)
        b.recolor(lambda x, y, z: z < top - 2 and z % 3 == 0, dark)
    else:
        b.bead((c[0], c[1], top), (3.0, 3.0, 2.8), dark if form == "cicada" else main)
        b.bead((c[0], c[1] - .5, z0 + (z1 - z0) * .38), (r[0] * .82, r[1] * .82, (z1 - z0) * .36), main)
        if s.get("stripes"):
            b.recolor(lambda x, y, z: z < top - 3 and z % 3 == 0, s["stripes"])
        if form == "wasp":
            b.line([(c[0], c[1] - 1, z0 + 1.5, .7), (c[0], c[1] - 1.5, z0 - .5, .4)], dark)
    for kind, col in s.get("extras", ()):
        if kind == "rivets":
            for (x, y, z) in list(b):
                if b.surface(x, y, z) and (x + y + z) % 6 == 0:
                    b[x, y, z] = col
        elif kind == "fur":
            b.bead((c[0], c[1], top), (3.4, 3.4, 2.2), col)
        elif kind == "embers":
            for (x, y, z) in list(b):
                if b.surface(x, y, z) and (x * 5 + z * 3 + y) % 8 == 0:
                    b[x, y, z] = col
    b.save("body-%s-body.cub" % slug)
    f = part(rig, "foot")
    for y, z in ((1, 5), (2, 4), (3, 3), (4, 2), (5, 1), (6, 0)):
        f.put(0, y, z, s.get("leg", dark))
    f.save("body-%s-foot.cub" % slug)
    w = part(rig, "wing")
    pane, vein = s["wing"]
    style = s.get("wing_style", "clear")
    W, D = w.w, w.d
    for y in range(D):
        width = W - 1 if 2 <= y <= D - 3 else W - 3
        if style == "broad":
            width = W - 1
        for x in range(0, width + 1):
            edge = x in (0, width) or y in (0, D - 1)
            grid = (x % 3 == 0 or y % 4 == 0)
            if style == "mirror":
                col = vein if edge else (WHITE if (x + y) % 5 == 0 else pane)
            elif style == "gear":
                col = vein if edge or (x + y) % 4 == 0 else pane
                if x == width // 2 and y % 3 == 1:
                    col = s.get("gear", vein)
            elif style == "scale":
                col = vein if (x + y) % 3 == 0 else pane
                if (x - 3) ** 2 + (y - D // 2) ** 2 <= 2:
                    col = s.get("eyespot", vein)
            elif style == "seal":
                col = vein if edge or grid else pane
                if (x - width // 2) ** 2 + (y - D * .6) ** 2 <= 1.6:
                    col = s.get("seal", (200, 20, 30))
            else:
                col = vein if edge or grid else pane
            w.put(x, y, 0, col)
    w.save("body-%s-wing.cub" % slug)


# ------------------------------------------------------------------- bats
def bat(slug, s):
    fur, dark, wingc, bone = s["fur"], s["dark"], s["wing"], s.get("bone", s["dark"])
    h = part("bat", "head")
    h.bead((4.5, 5, 7.5), (3.8, 3.6, 4.0), fur)
    h.bead((4.5, 7.5, 6.5), (2.2, 1.6, 1.8), s.get("muzzle", dark))
    eyes(h, (3, 6), 8, 8, s.get("eye", EYE))
    ear = s.get("ear", fur)
    for x in (1.5, 7.5):
        h.line([(x, 4.5, 10, 1.1), (x + (-.8 if x < 4 else .8), 4, 13, .6)], ear)
    for kind, col in s.get("extras", ()):
        if kind == "crystal_ears":
            for x in (1, 8):
                h.put(x, 4, 13, col); h.put(x, 4, 12, col)
        elif kind == "lamp":
            h.put(4, 8, 5, col); h.put(5, 8, 5, col)
    h.save("body-%s-head.cub" % slug)
    b = part("bat", "body")
    b.bead((5, 5.5, 8), (4.0, 3.8, 6.2), fur)
    b.recolor(lambda x, y, z: y >= 8 and 4 <= z <= 12, s.get("belly", dark))
    for kind, col in s.get("extras", ()):
        if kind == "glow_belly":
            b.recolor(lambda x, y, z: y >= 8 and 5 <= z <= 10 and (x + z) % 2 == 0, col)
    b.save("body-%s-body.cub" % slug)
    f = part("bat", "foot")
    f.box((1, 1, 3), (1, 2, 6), dark)
    f.put(0, 2, 3, bone); f.put(2, 2, 3, bone)
    f.save("body-%s-foot.cub" % slug)
    w = part("bat", "wing")
    for y in range(15):
        reach = 11 - abs(y - 6) * .7
        for x in range(0, max(2, round(reach)) + 1):
            if s.get("tattered") and x >= reach - 1.5 and (x + y) % 3 == 0:
                continue
            w.put(x, y, 0, wingc if (x * 2 + y) % 7 else shade(wingc, .85))
    for y in (2, 6, 10):
        for x in range(0, 10):
            if (x, y, 0) in w:
                w[x, y, 0] = bone
    if s.get("script"):
        for x, y in ((3, 4), (5, 4), (4, 8), (6, 8), (2, 12)):
            if (x, y, 0) in w:
                w[x, y, 0] = s["script"]
    w.save("body-%s-wing.cub" % slug)


# ------------------------------------------------------------------- birds
def bird(rig, slug, s):
    """crow / seagull (head, body, foot, wing), chicken (small), owl (whole-body head)."""
    main, dark, light = s["plume"]
    beak, leg = s.get("beak", (240, 180, 40)), s.get("leg", (240, 170, 40))
    if rig == "owl":
        h = part("owl", "head")
        h.bead((7.5, 6, 8), (7.2, 5.6, 7.8), main)
        h.recolor(lambda x, y, z: z % 3 == 0 and y < 6, dark)
        h.recolor(lambda x, y, z: y >= 9 and z <= 7, light)
        face = s.get("face", light)
        h.recolor(lambda x, y, z: y >= 10 and z >= 8 and abs(x - 7.5) <= 5 and z <= 14, face)
        for x in (4.5, 10.5):
            h.bead((x, 11.5, 11), (1.4, 1.0, 1.4), s.get("eye_ring", dark), only=lambda X, Y, Z: Y >= 11)
            h.put(round(x), 12, 11, s.get("eye", (255, 200, 0)))
        h.line([(7.5, 12, 10, .8), (7.5, 12.6, 8, .5)], beak)
        for kind, col in s.get("extras", ()):
            if kind == "leaves":
                for x, z in ((2, 12), (13, 9), (3, 5), (12, 14), (7, 16)):
                    h.box((x, 5, z), (x + 1, 6, z), col)
            elif kind == "hook":
                h.put(7, 12, 7, beak); h.put(8, 12, 7, beak)
        h.save("body-%s-head.cub" % slug)
        f = part("owl", "foot")
        f.box((0, 0, 0), (4, 3, 1), leg)
        f.save("body-%s-foot.cub" % slug)
        w = part("owl", "wing")
        for y in range(18):
            span = 10 if y < 12 else 10 - (y - 11) * 1.4
            for x in range(3, 3 + max(2, round(span))):
                w.put(x, y, 0, main if (x + y) % 5 else dark)
            w.put(3 + max(2, round(span)) - 1, y, 0, light if y % 3 == 0 else dark)
        w.save("body-%s-wing.cub" % slug)
        return
    h = part(rig, "head")
    c, r, (x0, x1, y0, y1, z0, z1) = box_of(rig, "head")
    if rig == "chicken":  # Alpha's chicken is all head: the head carries the plump body
        hc, hr = c, (r[0] * .95, r[1] * .8, r[2] * .95)
    else:
        hc = (c[0], c[1] - r[1] * .25, c[2])
        hr = (r[0] * .95, min(r[1] * .6, 3.6), r[2] * .9)
    h.bead(hc, hr, main)
    blen = s.get("bill", 3.0)
    h.line([(hc[0], hc[1] + hr[1] - .5, hc[2] - .5, 1.1), (hc[0], min(h.d - .6, hc[1] + hr[1] + blen), hc[2] - 1, .55)], beak)
    eyes(h, (round(hc[0] - hr[0] + .5), round(hc[0] + hr[0] - .5)), round(hc[1] + hr[1] * .4), round(hc[2] + .6), s.get("eye", EYE))
    for kind, col in s.get("extras", ()):
        if kind == "crest":
            h.line([(hc[0], hc[1], hc[2] + hr[2], .7), (hc[0], hc[1] - 2.5, min(h.h - 1, hc[2] + hr[2] + 2.5), .5)], col)
        elif kind == "brow":
            h.put(round(hc[0] - hr[0] + .5), round(hc[1] + hr[1] * .4), round(hc[2] + 1.6), col)
            h.put(round(hc[0] + hr[0] - .5), round(hc[1] + hr[1] * .4), round(hc[2] + 1.6), col)
        elif kind == "cap":
            h.recolor(lambda x, y, z: z >= hc[2] + 1, col)
    h.save("body-%s-head.cub" % slug)
    b = part(rig, "body")
    c, r, (x0, x1, y0, y1, z0, z1) = box_of(rig, "body")
    b.bead(c, (r[0] * .9, r[1] * .9, r[2] * .95), main)
    b.recolor(lambda x, y, z: y >= c[1] + r[1] * .3 and z < c[2] + r[2] * .4, light)
    pattern(b, s.get("pattern"), main, s.get("accent", dark))
    for kind, col in s.get("extras", ()):
        if kind == "mantle":
            b.recolor(lambda x, y, z: z >= c[2] + r[2] * .3 and y < c[1] + r[1] * .2, col)
        elif kind == "pearls":
            for (x, y, z) in list(b):
                if b.surface(x, y, z) and (x * 3 + y * 5 + z) % 10 == 0:
                    b[x, y, z] = col
        elif kind == "fork":
            b.line([(c[0] - 1, y0 + .5, z0 + 2, .6), (c[0] - 2, y0 - .4 if y0 > 0 else 0, z0, .5)], col)
            b.line([(c[0] + 1, y0 + .5, z0 + 2, .6), (c[0] + 2, y0 - .4 if y0 > 0 else 0, z0, .5)], col)
        elif kind == "berries":
            for x, y, z in ((c[0] - 1, y1, c[2]), (c[0] + 1, y1, c[2] - 1)):
                b.put(round(x), round(y), round(z), col)
    b.save("body-%s-body.cub" % slug)
    f = part(rig, "foot")
    W, D, H = f.w, f.d, f.h
    f.box((W // 2, 1, 1), (W // 2, 2, H - 1), leg)
    for x, y in ((0, D - 1), (W // 2, D - 1), (W - 1, D - 1), (W // 2, 0)):
        f.put(x, y, 0, leg)
    f.box((0, 2, 0), (W - 1, D - 2, 0), leg)
    f.save("body-%s-foot.cub" % slug)
    w = part(rig, "wing")
    W, D = w.w, w.d
    for y in range(D):
        span = W - 1 if y < D * .7 else max(1, round((W - 1) * (D - y) / (D * .3)))
        for x in range(0, span + 1):
            w.put(x, y, 0, main if (x + 2 * y) % 5 else dark)
        w.put(span, y, 0, s.get("tip", light))
    w.save("body-%s-wing.cub" % slug)


# ------------------------------------------------------------------- four-legged mammals
def quad(rig, slug, s):
    """terrier, scottie, cat, wolf, panther, skullbull, sheep, pig, alpaca (neck head)."""
    coat, dark, light = s["coat"]
    nose = s.get("nose", (40, 30, 30))
    # ---- head
    h = part(rig, "head")
    c, r, (x0, x1, y0, y1, z0, z1) = box_of(rig, "head")
    if rig == "alpaca":
        cx = (h.w - 1) / 2
        h.line([(cx, 4, 1, 2.8), (cx, 6.5, 8, 2.5), (cx, 8, 12, 2.4)], coat)
        h.bead((cx, 8.5, 13.5), (3.0, 3.2, 2.8), coat)
        h.line([(cx, 9, 13, 2.2), (cx, 13, 12.5, 1.5)], coat)
        h.recolor(lambda x, y, z: y >= 12, dark)
        h.recolor(lambda x, y, z: y >= 7 and z <= 10, light)
        h.put(round(cx - .5), 14, 12, nose); h.put(round(cx + .5), 14, 12, nose)
        ey, ez, top, hx, hy = 10, 14, 16, cx, 8
        eyes(h, (round(cx - 2.5), round(cx + 2.5)), ey, ez)
        for x in (cx - 2.5, cx + 2.5):
            h.line([(x, 7, 15, .8), (x + (-2 if x < cx else 2), 6, 16, .6)], dark)
    else:
        skull = (c[0], c[1] - r[1] * .15, c[2] + r[2] * .05)
        sr = (r[0] * .85, r[1] * .75, r[2] * .85)
        h.bead(skull, sr, coat)
        sn = s.get("snout", .55)
        snz = skull[2] - sr[2] * .35
        h.line([(skull[0], skull[1] + sr[1] * .5, snz, sr[0] * .5), (skull[0], min(h.d - .6, skull[1] + sr[1] + sr[1] * sn), snz - .3, sr[0] * .32)], s.get("muzzle", coat))
        fy = min(h.d - 1, round(skull[1] + sr[1] + sr[1] * sn))
        h.put(round(skull[0] - .5), fy, round(snz), nose); h.put(round(skull[0] + .5), fy, round(snz), nose)
        ey, ez = round(skull[1] + sr[1] * .55), round(skull[2] + sr[2] * .2)
        eyes(h, (round(skull[0] - sr[0] * .55), round(skull[0] + sr[0] * .55)), ey, ez, s.get("eye", EYE), s.get("eye_glint"))
        top, hx, hy = skull[2] + sr[2], skull[0], skull[1]
        ear = s.get("ears", "point")
        for side in (-1, 1):
            ex = skull[0] + side * sr[0] * .6
            if ear == "point":
                h.line([(ex, hy - 1, top - 1, 1.3), (ex + side * .5, hy - 1.5, min(h.h - 1, top + 2), .5)], s.get("ear", coat))
            elif ear == "tuft":
                h.line([(ex, hy - 1, top - 1, 1.2), (ex, hy - 1.5, min(h.h - 1, top + 2.5), .5)], s.get("ear", coat))
                h.put(round(ex), round(hy - 1.5), min(h.h - 1, round(top + 2.5)), EYE)
            elif ear == "round":
                h.bead((ex, hy - 1, top - .5), (1.3, .7, 1.3), s.get("ear", dark))
            elif ear == "droop":
                h.line([(skull[0] + side * sr[0] * .9, hy, top - 1, 1.1), (skull[0] + side * (sr[0] + .8), hy + .5, snz - 1, .7)], s.get("ear", dark))
    # horns
    horns = s.get("horns")
    hc = s.get("horn", (230, 214, 180))
    if horns:
        for side in (-1, 1):
            bx = hx + side * (2.0 if rig == "alpaca" else max(1.5, (x1 - x0) * .22))
            bz = top - .5
            if horns == "curl":
                pts = [(bx, hy - .5, bz, 1.3), (bx + side * 2, hy - 2, bz + 1.5, 1.2), (bx + side * 3.5, hy - 1, bz - 1, 1.0), (bx + side * 3, hy + 1.5, bz - 3, .8)]
            elif horns == "split":
                pts = [(bx, hy, bz, 1.0), (bx + side * 2, hy - 1, bz + 2.5, .8)]
                h.line([(bx + side * 1.2, hy - .5, bz + 1.4, .6), (bx + side * 1.4, hy + 1.5, bz + 3.5, .5)], hc)
            elif horns == "spiral":
                pts = [(bx + side * (.6 * math.cos(i)), hy - i * .5, bz + i * 1.4, .8 - i * .05) for i in range(6)]
            elif horns == "sweep":
                pts = [(bx, hy, bz, .9), (bx + side * .8, hy - 2, bz + 2.5, .8), (bx + side * 1.2, hy - 4.5, bz + 3.5, .6), (bx + side * 1.3, hy - 6, bz + 2.5, .5)]
            elif horns == "long":
                pts = [(bx, hy, bz - 1, 1.1), (bx + side * 3, hy + 1, bz, .9), (bx + side * 5, hy + 2, bz + 2, .6)]
            elif horns == "branch":
                pts = [(bx, hy, bz, .8), (bx + side * 2, hy - .5, bz + 3, .7), (bx + side * 3.5, hy - 1, bz + 6, .6)]
                h.line([(bx + side * 2, hy - .5, bz + 3, .55), (bx + side * 1.5, hy + 2, bz + 5, .5)], hc)
            else:
                pts = [(bx, hy, bz, .9), (bx + side * .5, hy, bz + 2.5, .5)]
            pts = [(min(h.w - 1, max(0, x)), min(h.d - 1, max(0, y)), min(h.h - 1, max(0, z)), rr) for x, y, z, rr in pts]
            h.line(pts, hc)
            if s.get("horn_tips"):
                x, y, z, _ = pts[-1]
                h.bead((x, y, z), (1.0, 1.0, 1.0), s["horn_tips"])
    for kind, col in s.get("head_extras", ()):
        if kind == "mask":
            h.recolor(lambda x, y, z: abs(y - ey) <= 1 and abs(z - ez) <= 1 and h.surface(x, y, z), col)
        elif kind == "whiskers":
            for side in (-1, 1):
                h.line([(hx + side * 2, h.d - 2, ez - 2, .4), (hx + side * 4.5, h.d - 1.5, ez - 2, .4)], col)
        elif kind == "tusks":
            for side in (-1, 1):
                h.line([(hx + side * 2, h.d - 3, 2, .6), (hx + side * 2.6, h.d - 1.5, 5, .5)], col)
        elif kind == "blaze":
            h.recolor(lambda x, y, z: abs(x - hx) < 1 and y >= ey and h.surface(x, y, z), col)
        elif kind == "beard":
            h.bead((hx, h.d - 3, 1.5), (1.6, 1.4, 1.6), col)
        elif kind == "facets":
            h.recolor(lambda x, y, z: h.surface(x, y, z) and (x + y + z) % 5 == 0, col)
        elif kind == "leaves":
            for x, y, z in ((hx - 4, hy, h.h - 3), (hx + 4, hy - 1, h.h - 2), (hx - 2, hy - 2, h.h - 1), (hx + 3, hy + 1, h.h - 4)):
                h.put(max(0, min(h.w - 1, round(x))), round(y), max(0, min(h.h - 1, round(z))), col)
    h.save("body-%s-head.cub" % slug)
    # ---- body
    b = part(rig, "body")
    c, r, (x0, x1, y0, y1, z0, z1) = box_of(rig, "body")
    girth = s.get("girth", 1.0)
    b.bead(c, (r[0] * girth, r[1] * .97, r[2] * .97), coat)
    b.recolor(lambda x, y, z: z <= z0 + 1, light)
    pattern(b, s.get("pattern"), coat, s.get("accent", dark))
    back = s.get("back")
    if back == "shag":
        for (x, y, z) in list(b):
            if b.surface(x, y, z) and z <= c[2] and (x == x0 or x == x1 or x == x0 + 1 or x == x1 - 1):
                b.put(x, y, max(0, z - 1), b[x, y, z])
        b.recolor(lambda x, y, z: z <= 1, dark)
    elif back == "bellows":
        b.box((round(c[0]) - 2, round(c[1]) - 3, z1 - 1), (round(c[0]) + 2, round(c[1]) + 1, z1), s.get("back_color", (150, 100, 50)))
        b.box((round(c[0]) - 1, round(c[1]) - 3, z1), (round(c[0]) + 1, round(c[1]) + 1, z1), s.get("back_trim", (210, 160, 60)))
    elif back == "chimney":
        b.box((round(c[0]) - 1, round(c[1]) - 2, z1 - 1), (round(c[0]) + 1, round(c[1]), z1), s.get("back_color", (150, 60, 40)))
        b.put(round(c[0]), round(c[1]) - 1, z1, (30, 26, 26))
    elif back == "crystals":
        for x, y in ((c[0] - 1, c[1] - 3), (c[0] + 1, c[1]), (c[0], c[1] + 3)):
            b.line([(x, y, z1 - 1, .9), (x, y - .5, z1, .5)], s.get("back_color", (200, 120, 255)))
    elif back == "burrs":
        for (x, y, z) in list(b):
            if b.surface(x, y, z) and z >= c[2] and (x * 5 + y * 3) % 9 == 0:
                b[x, y, z] = s.get("back_color", (120, 90, 40))
    elif back == "mark":
        b.recolor(lambda x, y, z: z >= z1 - 1 and abs(y - c[1]) <= 1, s.get("back_color", WHITE))
    b.save("body-%s-body.cub" % slug)
    # ---- legs
    for name in ("hand", "foot"):
        if name not in CANVAS[rig]:
            continue
        l = part(rig, name)
        lc, lr, (a0, a1, b0, b1, c0, c1) = box_of(rig, name)
        thick = s.get("leg_thick", 1.0)
        lx0, lx1 = round(lc[0] - 1 * thick), round(lc[0] + .5 * thick)
        ly0, ly1 = round(lc[1] - 1), round(lc[1] + 1)
        l.box((max(0, lx0), max(0, ly0), 1), (min(l.w - 1, lx1), min(l.d - 1, ly1), c1), s.get("leg", coat))
        if c1 >= 4:
            l.box((max(0, lx0), max(0, ly0), c1 - 1), (min(l.w - 1, lx1), min(l.d - 1, ly1), c1), coat)
        l.box((max(0, lx0 - (0 if s.get("hooves") else 1)), max(0, ly0), 0), (min(l.w - 1, lx1 + (0 if s.get("hooves") else 1)), min(l.d - 1, ly1 + 1), 0), s.get("paw", dark))
        if s.get("shag_legs"):
            l.box((max(0, lx0 - 1), max(0, ly0 - 1), c1 // 2), (min(l.w - 1, lx1 + 1), min(l.d - 1, ly1 + 1), c1), dark)
        l.save("body-%s-%s.cub" % (slug, name))
    # ---- tail
    if "tail" in CANVAS[rig]:
        t = part(rig, "tail")
        style = s.get("tail", "long")
        if style == "bushy":
            t.line([(1.5, 4, 0, 1.0), (1.5, 2.5, 4, 1.5), (1.5, 2, t.h - 2, 1.5)], coat)
            t.put(1, 2, t.h - 1, s.get("tail_tip", light)); t.put(2, 2, t.h - 1, s.get("tail_tip", light))
        elif style == "short":
            t.line([(1.5, 4, 0, 1.2), (1.5, 3, 3, 1.0)], coat)
        elif style == "tuft":
            t.line([(1.5, 4, 0, .6), (1.5, 2, t.h - 3, .6)], coat)
            t.bead((1.5, 2, t.h - 2), (1.2, 1.2, 1.4), s.get("tail_tip", dark))
        else:
            t.line([(1.5, 4, 0, .9), (1.5, 2.5, t.h * .5, .8), (1.5, 1.5, t.h - 1, .6)], coat)
            t.put(1, 1, t.h - 1, s.get("tail_tip", dark))
        t.save("body-%s-tail.cub" % slug)


# ------------------------------------------------------------------- upright rodents
def rodent(rig, slug, s):
    """mole / biter / squirrel / raccoon: head on top, upright torso, big feet, long arms."""
    fur, dark, light = s["fur"]
    h = part(rig, "head")
    c, r, _ = box_of(rig, "head")
    h.bead(c, (r[0] * .85, r[1] * .8, r[2] * .85), fur)
    sn = s.get("snout", 1.0)
    h.line([(c[0], c[1] + r[1] * .5, c[2] - 1, 2.0), (c[0], min(h.d - .6, c[1] + r[1] * .8 + sn * 2), c[2] - 1.5, 1.0)], s.get("muzzle", light))
    h.put(round(c[0]), h.d - 1 if sn > 1.4 else min(h.d - 1, round(c[1] + r[1] * .8 + sn * 2)), round(c[2] - 1.5), s.get("nose", (240, 120, 140)))
    eyes(h, (round(c[0] - r[0] * .45), round(c[0] + r[0] * .45)), round(c[1] + r[1] * .55), round(c[2] + .5), s.get("eye", EYE))
    ears = s.get("ears", "round")
    for side in (-1, 1):
        ex = c[0] + side * r[0] * .6
        if ears == "round":
            h.bead((ex, c[1] - 1, c[2] + r[2] * .7), (1.4, .7, 1.4), s.get("ear", dark))
        elif ears == "tall":
            h.line([(ex, c[1] - 1, c[2] + r[2] * .6, 1.0), (ex, c[1] - 1.5, h.h - 1, .6)], s.get("ear", fur))
    for kind, col in s.get("head_extras", ()):
        if kind == "mask":
            h.recolor(lambda x, y, z: abs(z - (c[2] + .5)) <= 1 and y >= c[1] and h.surface(x, y, z), col)
            eyes(h, (round(c[0] - r[0] * .45), round(c[0] + r[0] * .45)), round(c[1] + r[1] * .55), round(c[2] + .5), (250, 230, 80))
        elif kind == "fangs":
            for x in (c[0] - .8, c[0] + .8):
                h.line([(x, h.d - 2, c[2] - 2.5, .5), (x, h.d - 1.5, c[2] - 4, .5)], col)
        elif kind == "runes":
            for (x, y, z) in list(h):
                if h.surface(x, y, z) and y < c[1] and (x + z) % 3 == 0:
                    h[x, y, z] = col
        elif kind == "crust":
            h.recolor(lambda x, y, z: z >= c[2] + r[2] * .4 and (x + y) % 2 == 0, col)
    h.save("body-%s-head.cub" % slug)
    b = part(rig, "body")
    c, r, _ = box_of(rig, "body")
    b.bead(c, (r[0] * .9, r[1] * .9, r[2] * .95), fur)
    b.recolor(lambda x, y, z: y >= c[1] + r[1] * .35, s.get("belly", light))
    pattern(b, s.get("pattern"), fur, s.get("accent", dark))
    for kind, col in s.get("extras", ()):
        if kind == "veins":
            pattern(b, "veins", fur, col)
        elif kind == "fin":
            b.line([(c[0], c[1] - r[1] * .9, c[2] + r[2] * .6, .8), (c[0], c[1] - r[1] - .5, c[2] - r[2] * .3, .6)], col)
            for z in range(round(c[2] - 2), round(c[2] + 3)):
                b.put(round(c[0]), 0, z, col)
        elif kind == "sail":
            for side in (-1, 1):
                for z in range(1, round(c[2] + r[2] * .5)):
                    for y in range(round(c[1] - 3), round(c[1] + 3)):
                        b.put(0 if side < 0 else b.w - 1, y, z, col)
        elif kind == "crust":
            b.recolor(lambda x, y, z: b.surface(x, y, z) and (x + y + z) % 3 == 0 and y < c[1], col)
        elif kind == "fleece":
            b.bead((c[0], c[1], c[2] + r[2] * .55), (r[0] * .95, r[1] * .95, r[2] * .45), col)
    b.save("body-%s-body.cub" % slug)
    f = part(rig, "foot")
    f.bead((3.5, 5.5, 2.5), (3.0, 4.6, 2.6), s.get("foot", dark))
    for x in (1, 3, 4, 6):
        f.put(x, 10, 0, s.get("claw", (240, 230, 210)))
    f.save("body-%s-foot.cub" % slug)
    a = part(rig, "hand")
    a.line([(1, 1, 5, 1.2), (1, 6, 4, 1.1), (1, 9, 3, 1.0)], s.get("arm", fur))
    claw = s.get("claw", (240, 230, 210))
    for z in (2, 3, 4):
        a.put(1, 10, z, claw)
    if s.get("big_claws"):
        a.line([(1, 8, 3, 1.4), (1, 10, 2, 1.0)], claw)
    a.save("body-%s-hand.cub" % slug)


# ------------------------------------------------------------------- shelled walkers
def shell(slug, s):
    """turtle rig: head, high body (shell), foot."""
    main, dark, light = s["shell"]
    skin, skin_d = s["skin"]
    b = part("turtle", "body")
    form = s.get("form", "dome")
    if form == "coil":
        # a tall spiral whorl: tapering rings, with a light ridge winding up it
        for i in range(0, 13):
            r = 8.5 * (1 - i / 12) + 1.5
            b.bead((10, 10 - i * .3, i), (r, r, .7), main if i % 3 else dark)
        for z in range(0, 13):
            for k in range(8):
                a = k * math.pi / 4 + z * .5
                rr = 8.5 * (1 - z / 13) + 1
                b.put(round(10 + rr * math.cos(a)), round(10 - z * .3 + rr * math.sin(a)), z, light)
    elif form == "flat":
        for z in range(0, 8):
            r = 9.8 - max(0, z - 3) * 1.2
            b.bead((10, 10, z), (r, r * .95, .6), main)
        pattern(b, "plates", main, dark, lambda x, y, z: z >= 3)
        b.recolor(lambda x, y, z: z <= 1, dark)
    else:
        for z in range(0, 12):
            r = 9.6 * math.cos(z / 13 * math.pi / 2) + .4
            b.bead((10, 10, z), (r, r, .6), main)
        pattern(b, s.get("pattern", "plates"), main, dark, lambda x, y, z: z >= 2)
        b.recolor(lambda x, y, z: z <= 1, dark)
    for kind, col in s.get("extras", ()):
        if kind == "glass":
            b.recolor(lambda x, y, z: b.surface(x, y, z) and (x + z) % 3 == 0, col)
        elif kind == "sluice":
            for x in (6, 10, 14):
                for y in range(4, 17):
                    if (x, y, 7) in b:
                        b.put(x, y, 8, col)
        elif kind == "glaze":
            b.recolor(lambda x, y, z: b.surface(x, y, z) and z >= 8, col)
            b.recolor(lambda x, y, z: b.surface(x, y, z) and z % 4 == 0, s.get("glaze2", dark))
    b.save("body-%s-body.cub" % slug)
    h = part("turtle", "head")
    if s.get("snail"):
        h.line([(5.5, 1, 3, 2.6), (5.5, 8, 4, 2.4)], skin)
        h.bead((5.5, 10, 5), (3.0, 3.2, 3.0), skin)
        for x in (3.5, 7.5):
            h.line([(x, 11, 7, .6), (x + (-.5 if x < 5 else .5), 12, 10, .5)], skin_d)
            h.put(round(x + (-.5 if x < 5 else .5)), 12, 10, EYE)
    else:
        h.line([(5.5, 2, 4, 2.6), (5.5, 7, 5, 2.4)], skin_d)
        h.bead((5.5, 9.5, 5.5), (3.6, 4.0, 3.4), skin)
        h.box((5, 13, 4), (6, 14, 5), s.get("beak", (70, 60, 40)))
        eyes(h, (3, 8), 11, 7, EYE, s.get("eye", (255, 220, 60)))
    h.save("body-%s-head.cub" % slug)
    f = part("turtle", "foot")
    if s.get("snail"):
        f.bead((3.5, 4, 2), (3.4, 4.2, 2.0), skin_d)
    else:
        f.bead((3.5, 4, 4.5), (3.2, 3.4, 4.4), skin_d)
        f.box((1, 1, 0), (6, 7, 1), skin)
    f.save("body-%s-foot.cub" % slug)


def crustacean(slug, s):
    main, dark, light = s["shell"]
    b = part("crab", "body")
    if s.get("form") == "cray":
        b.bead((6.5, 8.5, 5), (5.2, 4.6, 4.2), main)
        for i, y in enumerate((4.5, 3.2, 2, .8)):
            b.bead((6.5, y, 4.4 - i * .6), (4.4 - i * .6, 1.0, 3.2 - i * .4), dark if i % 2 else main)
    else:
        b.bead((6.5, 6.5, 4), (6.0, 5.6, 3.8), main)
        b.recolor(lambda x, y, z: z <= 1, light)
    for kind, col in s.get("extras", ()):
        if kind == "crystals":
            for x, y in ((4, 5), (8, 7), (6, 3), (9, 4), (3, 8)):
                b.line([(x, y, 6, .9), (x, y, 9, .5)], col)
        elif kind == "sheen":
            b.recolor(lambda x, y, z: b.surface(x, y, z) and (x + y) % 3 == 0 and z >= 4, col)
    b.save("body-%s-body.cub" % slug)
    h = part("crab", "head")
    h.bead((4.5, 5, 3), (2.6, 2.0, 2.0), main)
    for x in (2, 7):
        h.line([(x, 6, 4, .5), (x, 6, 6, .5)], dark)
        h.put(x, 6, 7, EYE)
        h.line([(x, 7, 3, .4), (x + (-2 if x < 4 else 2), 9, 7, .4), (x + (-2 if x < 4 else 2), 9, 9, .4)], light)
    h.save("body-%s-head.cub" % slug)
    c = part("crab", "hand")
    c.line([(3, 0, 2, 1.4), (3, 4, 2, 1.7)], main)
    c.line([(2, 5, 2, 1.0), (1.5, 8, 2, .7)], main)
    c.line([(4.5, 5, 2, .9), (5, 8, 2, .6)], s.get("claw", light))
    c.save("body-%s-hand.cub" % slug)
    f = part("crab", "foot")
    f.line([(1, 0, 5, .6), (1, 4, 4, .6), (1, 8, 0, .5)], dark)
    f.save("body-%s-foot.cub" % slug)


def amphibian(slug, s):
    skin, dark, belly = s["skin"]
    h = part("frog", "head")
    h.bead((5.5, 6, 4.5), (5.2, 5.4, 3.6), skin)
    h.recolor(lambda x, y, z: z <= 2 and y >= 4, belly)
    for x in (2.5, 8.5):
        h.bead((x, 8, 8), (1.8, 1.8, 1.8), s.get("eye", (255, 200, 0)))
        h.put(round(x), 10, 8, EYE)
    pattern(h, s.get("pattern"), skin, dark, lambda x, y, z: z >= 4)
    for kind, col in s.get("extras", ()):
        if kind == "cap":
            h.bead((5.5, 5, 9), (4.2, 4.2, 1.6), col)
            h.recolor(lambda x, y, z: z >= 10 and (x + y) % 3 == 0, s.get("cap_spots", belly))
        elif kind == "barbs":
            for x in (1, 10):
                h.line([(x, 4, 6, .6), (x, 2, 9, .5)], col)
        elif kind == "bark":
            h.recolor(lambda x, y, z: h.surface(x, y, z) and z >= 5 and (x + z) % 3 == 0, col)
    h.save("body-%s-head.cub" % slug)
    b = part("frog", "body")
    b.bead((6.5, 6.5, 4), (5.6, 5.6, 4.0), skin)
    b.recolor(lambda x, y, z: y >= 9 or z <= 1, belly)
    pattern(b, s.get("pattern"), skin, dark, lambda x, y, z: y < 9 and z >= 2)
    for kind, col in s.get("extras", ()):
        if kind == "bark":
            b.recolor(lambda x, y, z: b.surface(x, y, z) and y < 8 and (x + z) % 3 == 0, col)
        elif kind == "warts":
            for (x, y, z) in list(b):
                if b.surface(x, y, z) and y < 8 and (x * 5 + y * 3 + z) % 9 == 0:
                    b[x, y, z] = col
    b.save("body-%s-body.cub" % slug)
    f = part("frog", "foot")
    f.line([(3.5, 2, 6, 2.0), (3.5, 6, 3, 1.6), (3.5, 9, 1, 1.1)], dark)
    for x in (1, 3, 4, 6):
        f.line([(3.5, 10, 0, .6), (x, 11, 0, .6)], skin)
    f.save("body-%s-foot.cub" % slug)
    a = part("frog", "hand")
    a.line([(1.5, 0, 3, 1.0), (1.5, 4, 1, .8)], dark)
    a.put(0, 5, 0, skin); a.put(3, 5, 0, skin)
    a.save("body-%s-hand.cub" % slug)


def crawler(rig, slug, s):
    """spitter rig: one long body (face at +Y) on a pair of flat paddles."""
    main, dark, belly = s["skin"]
    b = part("spitter", "body")
    form = s.get("form", "lizard")
    if form == "eel":
        b.line([(6.5 + math.sin(i * .9) * 1.6, 4 + i * 2, 4.2, 2.2 + (i if i < 4 else 7 - i) * .35) for i in range(8)], main)
        b.recolor(lambda x, y, z: z <= 2, belly)
        b.bead((6.5, 18, 4.5), (3.0, 1.0, 3.0), dark)
        b.bead((6.5, 19, 4.5), (2.0, .6, 2.0), (200, 60, 60))
        for z in (3, 6):
            b.put(5, 19, z, WHITE); b.put(8, 19, z, WHITE)
        eyes(b, (4, 9), 17, 6)
    elif form == "tank":
        b.bead((6.5, 11, 5.5), (6.0, 6.5, 5.4), main)
        b.box((3, 6, 10), (10, 15, 10), dark)
        for x in (4, 9):
            b.line([(x, 11, 10, .7), (x, 11, 11, .6)], s.get("valve", (220, 170, 60)))
        b.line([(6.5, 16, 6, 1.4), (6.5, 19, 6, 1.0)], dark)
        eyes(b, (4, 9), 16, 8, (255, 220, 80))
    else:
        b.bead((6.5, 11, 4), (4.8, 6.4, 3.8), main)
        b.bead((6.5, 17, 4.5), (3.4, 2.4, 2.8), main)
        b.recolor(lambda x, y, z: z <= 1, belly)
        eyes(b, (4, 9), 18, 6)
        b.put(6, 19, 4, dark); b.put(7, 19, 4, dark)
    pattern(b, s.get("pattern"), main, s.get("accent", dark), lambda x, y, z: z >= 3)
    for kind, col in s.get("extras", ()):
        if kind == "pouch":
            b.bead((6.5, 9, 8), (3.0, 3.4, 2.4), col)
            b.put(6, 9, 10, WHITE)
        elif kind == "bell":
            b.bead((6.5, 11, 9), (3.4, 3.4, 2.6), col)
            b.bead((6.5, 11, 10.5), (1.6, 1.6, 1.0), shade(col, .7))
            for x, y in ((3, 6), (10, 8), (4, 15)):
                b.line([(x, y, 6, .5), (x, y, 9, .4)], s.get("thorn", (90, 60, 30)))
        elif kind == "spots":
            pattern(b, "spots", main, col, lambda x, y, z: z >= 2)
    b.save("body-%s-body.cub" % slug)
    f = part("spitter", "foot")
    f.box((1, 1, 0), (8, 4, 1), dark)
    for x in (0, 3, 6, 9):
        f.put(x, 5, 0, belly)
    f.save("body-%s-foot.cub" % slug)


def slime(slug, s):
    main, dark, light = s["gel"]
    b = part("slime", "body")
    b.bead((5.5, 5.5, 2.8), (5.6, 5.6, 3.2), main)
    b.bead((5.5, 6, 5.2), (3.8, 3.8, 2.6), main)
    b.recolor(lambda x, y, z: z <= 1, dark)
    eyes(b, (4, 7), 9, 4, s.get("eye", EYE))
    for kind, col in s.get("extras", ()):
        if kind == "sheen":
            b.recolor(lambda x, y, z: b.surface(x, y, z) and z >= 4 and (x + y) % 4 == 0, col)
            b.recolor(lambda x, y, z: b.surface(x, y, z) and z >= 4 and (x - y) % 5 == 0, s.get("sheen2", light))
        elif kind == "morel":
            b.bead((5.5, 5.5, 6.5), (3.6, 3.6, 1.8), col)
            b.recolor(lambda x, y, z: z >= 6 and (x + y) % 2 == 0, shade(col, .6))
        elif kind == "tentacles":
            for x, y in ((1, 2), (10, 2), (1, 9), (10, 9), (5, 0), (6, 11)):
                b.line([(x, y, 2, .7), (x + (1 if x < 5 else -1), y, 0, .5)], col)
            b.recolor(lambda x, y, z: z >= 6, light)
    b.save("body-%s-body.cub" % slug)
