"""
No One Lives Forever VR's controls pictures: the real controllers - the Meta
Quest 3's and the Steam Frame's, drawn as our own illustrations - with every
button labelled with its job, read from the game's real default bindings, so
the picture cannot drift from the game.

    python tools\\controls-picture.py [out folder] [--logo <png>] [--title <png>]

Writes three 1920 x 1440 PNGs (default docs\\controls):
    Controls - No One Lives Forever VR - Meta Quest 3.png    Quest (and Touch-style: Index...)
    Controls - No One Lives Forever VR - Steam Frame.png
    Controls - No One Lives Forever VR - Physical Play.png   the holsters on the body and the
                                                             gestures, from the client's own slot
                                                             table (kSlots in VRPhysical.cpp)
and prints every binding it drew from. Sources: the mappable actions' defaults
(kQuest and kFrame in VRBinds.cpp, with their labels from kLabel); the fixed
controls (fire, run, the grips, the sticks, the menu button) are the client's
own and are written here.

The header is the Game Or Die logo (a transparent PNG; --logo, default
..\\NOLFVR-private\\art\\gameordie-logo.png, not in this repo) beside the
port's title. The page is laid out as HTML/SVG and photographed by a headless
Edge - no window opens. Fonts are in tools\\fonts (Press Start 2P and Chakra
Petch, both OFL).

The controllers are drawn from the products' published photos, by hand, as
simple illustrations; no photo or render of Meta's or Valve's is used.
"""
import base64, html, os, re, subprocess, sys, tempfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
args = [a for a in sys.argv[1:]]
LOGO = os.path.join(os.path.dirname(REPO), "NOLFVR-private", "art", "gameordie-logo.png")
if "--logo" in args:
    i = args.index("--logo"); LOGO = args[i + 1]; del args[i:i + 2]
PORT_TITLE = "NOLF VR"
TITLE_ART = os.path.join(os.path.dirname(REPO), "NOLFVR-private", "art", "NOLF VR title.png")
if "--title" in args:
    i = args.index("--title"); TITLE_ART = args[i + 1]; del args[i:i + 2]
OUT = args[0] if args else os.path.join(REPO, "docs", "controls")
EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
W, H = 1920, 1440
CLIENT = os.path.join(REPO, "src", "nolf1-modernizer", "NOLF", "ClientShellDLL")

# ---- the bindings, from the client's own source ----------------------------------

def binds():
    """{'quest': {action label: pad}, 'frame': {...}} from VRBinds.cpp."""
    src = open(os.path.join(CLIENT, "VRBinds.cpp"), encoding="latin-1").read()
    def array(name):
        m = re.search(r"const (?:char\* const|int) %s\[ACT_COUNT\] = \{(.*?)\};" % name, src, re.S)
        return [x.strip().strip('"') for x in m.group(1).replace("\n", " ").split(",") if x.strip()]
    labels = array("kLabel")
    out = {}
    for fam, arr in (("quest", "kQuest"), ("frame", "kFrame")):
        pads = array(arr)
        assert len(pads) == len(labels), (arr, len(pads), len(labels))
        out[fam] = {}
        for lab, pad in zip(labels, pads):
            if pad != "PAD_NONE": out[fam][pad] = lab
    return out

def slots():
    """The holster slots, from kSlots in VRPhysical.cpp: (name, x, y, front, hand)."""
    src = open(os.path.join(CLIENT, "VRPhysical.cpp"), encoding="latin-1").read()
    body = src[src.index("const SlotDef kSlots[SLOT_COUNT]"):]
    body = body[:body.index("};")]
    out = []
    for m in re.finditer(r'\{\s*"([^"]+)",\s*([-0-9.]+)f,\s*([-0-9.]+)f,\s*([-0-9.]+)f,\s*([-0-9.]+)f,\s*(\d),\s*(\w+),', body):
        out.append((m.group(1), float(m.group(2)), float(m.group(3)), float(m.group(4)) > 0.05, int(m.group(6)), m.group(7)))
    return out

def job(label): return label if label else "-"

# ---- the house look (game-or-die-brand-theme: Jazz Cup on dark) ---------------

TURQ, PURPLE, ORANGE, GREEN, WHITE = "#03C1CB", "#3E1E84", "#FF7518", "#00FF6E", "#FFFFFF"

def font_url(name):
    return "file:///" + os.path.join(REPO, "tools", "fonts", name).replace("\\", "/").replace(" ", "%20")

def data_url(path):
    """A PNG as a data URL, or None when it is not there."""
    if not os.path.exists(path): return None
    return "data:image/png;base64," + base64.b64encode(open(path, "rb").read()).decode()

def logo_url(): return data_url(LOGO)

# ---- the controllers: our own drawings, face up (front) and from the side ----
#
# Each front view is drawn round the centre of its face, right hand; the left
# hand is the mirror image. Buttons are named so the callouts can find them.

def quest_front(left):
    """Meta Quest 3 (Touch Plus): white handle, dark round face, no ring.
    Returns (svg, {button: (x, y, r)}, letters) in face coordinates, right hand."""
    b = {}
    s = []
    del LETTERS[:]
    s.append('<path d="M 40 60 C 64 130 70 210 62 270 C 56 312 8 318 -6 290 C -18 230 -30 150 -60 90 Z" fill="url(#qhandle)" stroke="#9c9ca6" stroke-width="3"/>')
    s.append('<ellipse cx="0" cy="0" rx="158" ry="140" fill="#d9d9df" stroke="#9c9ca6" stroke-width="3"/>')
    s.append('<ellipse cx="0" cy="-4" rx="146" ry="128" fill="url(#qface)"/>')
    s.append(stick(62, -18, 44, "#2b2b30")); b["stick"] = (62, -18, 44)
    s.append(button(-58, -40, 27, "Y" if left else "B", "#2d2d33")); b["B"] = (-58, -40, 27)
    s.append(button(-18, 40, 27, "X" if left else "A", "#2d2d33")); b["A"] = (-18, 40, 27)
    s.append(button(70, 72, 17, "&#x2261;" if left else "&#x221E;", "#2d2d33", 17)); b["system"] = (70, 72, 17)
    return s, b, list(LETTERS)

def quest_side():
    """Quest 3 controller from its thumb side, front to the right."""
    return ['<path d="M -120 -70 C -60 -120 90 -110 140 -60 C 150 -40 130 -20 100 -18 C 60 -16 40 0 30 40 '
            'C 10 120 -10 190 -40 230 C -60 250 -95 240 -92 205 C -85 130 -90 60 -110 10 C -125 -20 -140 -50 -120 -70 Z" '
            'fill="url(#qhandle)" stroke="#9c9ca6" stroke-width="3"/>',
            '<path d="M -120 -70 C -60 -120 90 -110 140 -60 C 120 -86 -40 -104 -120 -70 Z" fill="#3a3a42"/>',
            '<path d="M 70 -16 C 96 -8 104 20 92 48 C 84 62 70 58 66 44 C 62 24 60 6 56 -10 Z" fill="#2d2d33"/>',   # trigger
            '<ellipse cx="-40" cy="80" rx="22" ry="44" fill="#3a3a42" transform="rotate(-12 -40 80)"/>'], \
           {"trigger": (86, 22), "grip": (-40, 80)}

def frame_front(left):
    """Steam Frame controller: black, an oval face; the left has the D-pad and
    the View button, the right ABXY and the Menu button, as a gamepad splits."""
    b = {}
    s = []
    del LETTERS[:]
    s.append('<path d="M 60 40 C 84 120 90 210 78 276 C 70 318 2 324 -10 292 C -26 230 -40 150 -70 70 Z" fill="url(#fhandle)" stroke="#3c3c44" stroke-width="3"/>')
    s.append('<ellipse cx="0" cy="0" rx="160" ry="128" fill="#16161a" stroke="#3c3c44" stroke-width="3"/>')
    s.append('<ellipse cx="0" cy="-4" rx="150" ry="118" fill="url(#fface)"/>')
    s.append('<circle cx="0" cy="-94" r="6" fill="#4a4a54"/>')                       # the system button
    if left:
        # Mirror image of a right-hand layout: coordinates are for the RIGHT
        # hand's face and are flipped when drawn, so write the left's here as
        # it will appear after the flip: D-pad outer-top, stick inner-low.
        s.append(dpad(62, -30)); b["dpad"] = (62, -30, 46)
        s.append(stick(-48, 26, 44, "#101013")); b["stick"] = (-48, 26, 44)
        s.append(button(78, 58, 14, "", "#0e0e11")); b["view"] = (78, 58, 14)
    else:
        s.append(stick(-50, -30, 44, "#101013")); b["stick"] = (-50, -30, 44)
        cx, cy, d = 62, 14, 40
        for n, x, y in (("Y", cx, cy - d), ("X", cx - d, cy), ("B", cx + d, cy), ("A", cx, cy + d)):
            s.append(button(x, y, 20, n, "#0e0e11", 20)); b[n] = (x, y, 20)
        s.append(button(-66, 62, 14, "", "#0e0e11")); b["menu"] = (-66, 62, 14)
    return s, b, list(LETTERS)

def frame_side():
    """Steam Frame controller from its thumb side, front to the right: the
    bumper sits above the trigger."""
    return ['<path d="M -120 -60 C -60 -112 96 -104 144 -54 C 152 -34 132 -18 104 -16 C 64 -14 44 4 34 44 '
            'C 16 124 -6 196 -38 236 C -58 256 -96 246 -94 210 C -88 134 -92 64 -112 14 C -126 -16 -142 -42 -120 -60 Z" '
            'fill="url(#fhandle)" stroke="#3c3c44" stroke-width="3"/>',
            '<path d="M -120 -60 C -60 -112 96 -104 144 -54 C 120 -80 -40 -98 -120 -60 Z" fill="#2a2a30"/>',
            '<rect x="112" y="-48" width="40" height="18" rx="8" fill="#2a2a30" stroke="#4a4a54" stroke-width="2"/>',  # bumper
            '<path d="M 74 -12 C 100 -4 108 24 96 52 C 88 66 74 62 70 48 C 66 28 64 10 60 -6 Z" fill="#101013" stroke="#4a4a54" stroke-width="2"/>',
            '<ellipse cx="-40" cy="86" rx="22" ry="44" fill="#2a2a30" stroke="#4a4a54" stroke-width="2" transform="rotate(-12 -40 86)"/>'], \
           {"bumper": (146, -39), "trigger": (90, 26), "grip": (-40, 86)}

def stick(x, y, r, well):
    return ('<circle cx="%g" cy="%g" r="%g" fill="%s" stroke="#55555e" stroke-width="2"/>'
            '<circle cx="%g" cy="%g" r="%g" fill="url(#cap)"/>'
            '<circle cx="%g" cy="%g" r="%g" fill="none" stroke="#5c5c66" stroke-width="2"/>') % (
        x, y, r, well, x, y, r * 0.66, x, y, r * 0.42)

LETTERS = []   # (x, y, size, text) in face coordinates, for the controller being built

def button(x, y, r, text, fill, size=None):
    if text: LETTERS.append((x, y, size or int(r * 1.1), text))
    return ('<circle cx="%g" cy="%g" r="%g" fill="%s" stroke="#5c5c66" stroke-width="2"/>'
            '<circle cx="%g" cy="%g" r="%g" fill="url(#shine)"/>') % (x, y, r, fill, x, y - r * 0.2, r * 0.8)

def dpad(x, y):
    a, w = 44, 15
    return ('<path d="M %g %g h %g v %g h %g v %g h %g v %g h %g v %g h %g v %g h %g Z" fill="#0e0e11" stroke="#5c5c66" stroke-width="2" stroke-linejoin="round"/>' %
            (x - w, y - a, 2 * w, a - w, a - w, 2 * w, -(a - w), a - w, -2 * w, -(a - w), -(a - w), -2 * w, a - w))

DEFS = """
<defs>
  <linearGradient id="qhandle" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#c9c9d1"/><stop offset="0.45" stop-color="#f4f4f8"/><stop offset="1" stop-color="#b9b9c3"/></linearGradient>
  <radialGradient id="qface" cx="0.45" cy="0.35" r="0.7"><stop offset="0" stop-color="#55555e"/><stop offset="1" stop-color="#26262c"/></radialGradient>
  <linearGradient id="fhandle" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#101013"/><stop offset="0.45" stop-color="#2e2e35"/><stop offset="1" stop-color="#0c0c0f"/></linearGradient>
  <radialGradient id="fface" cx="0.45" cy="0.3" r="0.75"><stop offset="0" stop-color="#34343c"/><stop offset="1" stop-color="#141417"/></radialGradient>
  <radialGradient id="cap" cx="0.4" cy="0.35" r="0.7"><stop offset="0" stop-color="#6a6a74"/><stop offset="1" stop-color="#1c1c21"/></radialGradient>
  <radialGradient id="shine" cx="0.5" cy="0.2" r="0.6"><stop offset="0" stop-color="#ffffff" stop-opacity="0.22"/><stop offset="1" stop-color="#ffffff" stop-opacity="0"/></radialGradient>
  <pattern id="grid" width="24" height="24" patternUnits="userSpaceOnUse"><path d="M 24 0 L 0 0 0 24" fill="none" stroke="#3E1E84" stroke-opacity="0.35" stroke-width="1"/></pattern>
  <linearGradient id="brand" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#3E1E84"/><stop offset="0.5" stop-color="#FF7518"/><stop offset="1" stop-color="#03C1CB"/></linearGradient>
  <linearGradient id="logo" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#4A1CF0"/><stop offset="0.55" stop-color="#9A3AA0"/><stop offset="1" stop-color="#FF5A14"/></linearGradient>
  <linearGradient id="title" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#8E6CFF"/><stop offset="1" stop-color="#FF7518"/></linearGradient>
</defs>"""

# ---- the page ------------------------------------------------------------------

class Page:
    def __init__(self, device, games):
        self.device, self.games = device, games
        self.art = []          # controller drawings, in page space
        self.calls = []        # (column, anchor (x, y), key, job, glyph)

    def place(self, shapes, cx, cy, scale, mirror, letters=()):
        """Draws a controller at (cx, cy); returns a function from face to page
        coordinates. The letters on its buttons are drawn unmirrored on top."""
        sx = -scale if mirror else scale
        self.art.append('<g transform="translate(%g %g) scale(%g %g)">%s</g>' % (cx, cy, sx, scale, "".join(shapes)))
        f = lambda p: (cx + p[0] * sx, cy + p[1] * scale)
        for x, y, size, text in letters:
            px, py = f((x, y))
            self.art.append('<text x="%g" y="%g" font-family="Chakra Petch" font-weight="700" font-size="%g" fill="#e8e8f0" '
                            'text-anchor="middle" dominant-baseline="central">%s</text>' % (px, py + 1, size * scale, text))
        return f

    def call(self, column, anchor, key, what, glyph="", order=None):
        """A callout; boxes in a column go top to bottom by their button's
        height, or by order where leaders would otherwise cross."""
        self.calls.append((column, anchor, key, what, glyph, anchor[1] if order is None else order))

    # The columns: (left x, right x, top y, bottom y, side the leader leaves from)
    COLS = {
        "L-out": (40, 420, 470, 1010, "right"), "L-in": (790, 1130, 470, 700, "left"),
        "R-in": (790, 1130, 740, 1010, "right"), "R-out": (1500, 1880, 470, 1010, "left"),
        "S-L": (250, 640, 1070, 1300, "right"), "S-R": (1280, 1670, 1070, 1300, "left"),
    }

    def tabs(self):
        """The page's own labels in place of the controller tabs (none here)."""
        return []

    def callouts(self):
        out = []
        boxes, leaders = [], []
        for name, (x0, x1, y0, y1, edge) in self.COLS.items():
            items = sorted([c for c in self.calls if c[0] == name], key=lambda c: c[5])
            if not items: continue
            bh, gap = 74, 14
            ys, prev = [], y0 - 1e9
            for c in items:                               # level with the button, as room allows
                y = max(c[1][1] - bh / 2, y0, prev + bh + gap); ys.append(y); prev = y
            for n in range(len(ys) - 1, -1, -1):          # then pulled up from the bottom
                ys[n] = min(ys[n], (y1 - bh) if n == len(ys) - 1 else ys[n + 1] - bh - gap)
            for (col, anchor, key, what, glyph, _), y in zip(items, ys):
                ex = x1 if edge == "right" else x0
                ey = y + bh / 2
                leaders.append('<polyline points="%g,%g %g,%g %g,%g" fill="none" stroke="%s" stroke-width="3"/>'
                               '<circle cx="%g" cy="%g" r="6" fill="%s"/><circle cx="%g" cy="%g" r="7" fill="%s" stroke="#120826" stroke-width="2"/>'
                               % (ex, ey, ex + (22 if edge == "right" else -22), ey, anchor[0], anchor[1], TURQ,
                                  ex, ey, TURQ, anchor[0], anchor[1], ORANGE))
                boxes.append(self.box(x0, y, x1 - x0, bh, key, what, glyph))
        return "".join(leaders) + "".join(boxes)

    @staticmethod
    def box(x, y, w, h, key, what, glyph):
        g = ""
        tx = x + 18
        if glyph:
            g = ('<circle cx="%g" cy="%g" r="22" fill="#120826" stroke="%s" stroke-width="2"/>'
                 '<text x="%g" y="%g" font-family="Chakra Petch" font-weight="700" font-size="22" fill="%s" text-anchor="middle" dominant-baseline="central">%s</text>'
                 % (x + 36, y + h / 2, TURQ, x + 36, y + h / 2 + 1, WHITE, glyph))
            tx = x + 70
        return ('<rect x="%g" y="%g" width="%g" height="%g" rx="6" fill="#1b0d3d" fill-opacity="0.92" stroke="%s" stroke-width="2.5"/>%s'
                '<text x="%g" y="%g" font-family="Chakra Petch" font-weight="700" font-size="25" fill="%s">%s</text>'
                '<text x="%g" y="%g" font-family="Chakra Petch" font-weight="500" font-size="23" fill="%s"%s>%s</text>'
                % (x, y, w, h, TURQ, g, tx, y + 31, ORANGE, html.escape(key), tx, y + 60, WHITE,
                   # a line too long for its box is squeezed to fit (about 11.3 px a character)
                   ' textLength="%g" lengthAdjust="spacingAndGlyphs"' % (x + w - 14 - tx) if len(what) * 11.3 > x + w - 14 - tx else "",
                   html.escape(what)))

    def render(self, context, path):
        logo = logo_url()
        head = []
        head.append('<rect x="0" y="0" width="%d" height="400" fill="#0b0518"/>' % W)
        tx = 60
        if logo:
            head.append('<image href="%s" x="40" y="22" height="356" width="260" preserveAspectRatio="xMidYMid meet"/>' % logo)
            tx = 330
        title = data_url(TITLE_ART)
        if title:
            # His title art, as on his splash (673 x 523).
            head.append('<image href="%s" x="%d" y="30" height="340" width="438" preserveAspectRatio="xMinYMid meet"/>' % (title, tx))
            head.append('<text x="1880" y="120" text-anchor="end" font-family="Pixel" font-size="40" fill="%s">CONTROLLER MAP</text>' % TURQ)
            head.append('<text x="1880" y="170" text-anchor="end" font-family="Pixel" font-size="18" fill="%s">A GAME OR DIE VR PORT</text>' % ORANGE)
        else:
            # The port's title in the logo's own style: purple to orange, a
            # turquoise shadow, a black edge.
            head.append('<text x="%d" y="218" font-family="Pixel" font-size="84" fill="%s">%s</text>' % (tx + 8, TURQ, PORT_TITLE))
            head.append('<text x="%d" y="210" font-family="Pixel" font-size="84" fill="url(#logo)" stroke="#000" stroke-width="3" paint-order="stroke">%s</text>' % (tx, PORT_TITLE))
            head.append('<text x="%d" y="300" font-family="Pixel" font-size="30" fill="%s">CONTROLLER MAP</text>' % (tx + 4, TURQ))
            head.append('<text x="%d" y="352" font-family="Pixel" font-size="18" fill="%s">A GAME OR DIE VR PORT</text>' % (tx + 4, ORANGE))
        head.append('<text x="1880" y="300" text-anchor="end" font-family="Chakra Petch" font-weight="700" font-size="60" fill="%s" letter-spacing="3">%s</text>' % (TURQ, html.escape(self.device.upper())))
        head.append('<text x="1880" y="352" text-anchor="end" font-family="Chakra Petch" font-weight="500" font-size="28" fill="%s">%s</text>' % (GREEN, html.escape(self.games)))
        head.append('<rect x="0" y="398" width="%d" height="6" fill="url(#brand)"/>' % W)

        tabs = self.tabs()
        for x, text in (() if tabs else ((215, "LEFT CONTROLLER"), (1705, "RIGHT CONTROLLER"))):
            tabs.append('<rect x="%g" y="424" width="330" height="40" rx="4" fill="#120826" stroke="%s" stroke-width="2.5"/>'
                        '<text x="%g" y="444" text-anchor="middle" dominant-baseline="central" font-family="Pixel" font-size="16" fill="%s">%s</text>'
                        % (x - 165, TURQ, x, TURQ, text))
        if not self.tabs():
            tabs.append('<text x="960" y="1062" text-anchor="middle" font-family="Pixel" font-size="16" fill="%s">SIDE VIEW</text>' % TURQ)

        ctx = ['<rect x="40" y="1320" width="1840" height="96" rx="8" fill="#1b0d3d" stroke="%s" stroke-width="2.5"/>' % ORANGE,
               '<text x="64" y="1356" font-family="Pixel" font-size="15" fill="%s">ALSO</text>' % ORANGE]
        for n, line in enumerate(context):
            ctx.append('<text x="220" y="%d" font-family="Chakra Petch" font-weight="500" font-size="24" fill="%s">%s</text>' % (1358 + n * 36, WHITE, line))

        svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">%s'
               '<defs><linearGradient id="fade" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#0b0518" stop-opacity="0"/><stop offset="1" stop-color="#0b0518"/></linearGradient>'
               '<linearGradient id="bg" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#140a2e"/><stop offset="1" stop-color="#0a0516"/></linearGradient></defs>'
               '<rect width="%d" height="%d" fill="url(#bg)"/><rect y="404" width="%d" height="%d" fill="url(#grid)"/>%s%s%s%s%s</svg>'
               % (W, H, W, H, DEFS, W, H, W, H - 404, "".join(head), "".join(tabs), "".join(self.art), self.callouts(), "".join(ctx)))
        page = ('<!doctype html><html><head><meta charset="utf-8"><style>'
                '@font-face{font-family:"Pixel";src:url("%s");}'
                '@font-face{font-family:"Chakra Petch";font-weight:500;src:url("%s");}'
                '@font-face{font-family:"Chakra Petch";font-weight:700;src:url("%s");}'
                'html,body{margin:0;padding:0;background:#0a0516;overflow:hidden}</style></head><body>%s</body></html>'
                % (font_url("PressStart2P-Regular.ttf"), font_url("ChakraPetch-Medium.ttf"), font_url("ChakraPetch-Bold.ttf"), svg))
        tmp = os.path.join(tempfile.gettempdir(), "nolfvr-controls-%d.html" % os.getpid() + "-" + re.sub(r"\W", "", os.path.basename(path)) + ".html")
        open(tmp, "w", encoding="utf-8").write(page)
        # Its own throwaway profile, so a running Edge is not handed the job.
        profile = tempfile.mkdtemp(prefix="nolfvr-controls-edge-")
        path = os.path.abspath(path)
        if os.path.exists(path): os.remove(path)
        subprocess.run([EDGE, "--headless=new", "--disable-gpu", "--hide-scrollbars", "--allow-file-access-from-files",
                        "--user-data-dir=" + profile, "--no-first-run",
                        "--virtual-time-budget=3000", "--window-size=%d,%d" % (W, H), "--screenshot=" + path,
                        "file:///" + tmp.replace("\\", "/")], check=True, capture_output=True, timeout=120)
        # Edge's launcher returns before the page is photographed: wait for the
        # picture to arrive and stop growing.
        import time
        last = -1
        for _ in range(120):
            size = os.path.getsize(path) if os.path.exists(path) else -1
            if size > 0 and size == last: break
            last = size
            time.sleep(0.5)
        else:
            raise SystemExit("Edge wrote no picture: " + path)

# Front views: left face at (560, 700), right at (1360, 700). Side views below.
LF, RF, FS = (560, 660), (1360, 660), 0.95
LS, RS, SS = (830, 1150), (1090, 1150), 0.6

def to_page(f, b, key):
    x, y, r = b[key]
    return f((x, y))

def quest_picture(b):
    q = b["quest"]
    p = Page("Meta Quest 3", "Valve Index and other VR controllers work the same way")
    lshapes, bb, lletters = quest_front(True)
    lf = p.place(lshapes, LF[0], LF[1], FS, True, lletters)
    rshapes, bb, rletters = quest_front(False)
    rf = p.place(rshapes, RF[0], RF[1], FS, False, rletters)
    side, sb = quest_side()
    ls = p.place(side, LS[0], LS[1], SS, True)
    rs = p.place(side, RS[0], RS[1], SS, False)
    edge = lambda f, k, dx: (f((bb[k][0], bb[k][1]))[0] + dx, f((bb[k][0], bb[k][1]))[1])
    lclick = q.get("PAD_LSTICK")
    p.call("L-out", edge(lf, "stick", -44), "Left stick", "Walk" + ("  -  click: " + lclick.lower() if lclick else ""), "L")
    p.call("L-in", lf((bb["B"][0], bb["B"][1] - 27)), "Y", job(q.get("PAD_Y")), "Y")
    p.call("L-in", edge(lf, "A", 27), "X", job(q.get("PAD_X")), "X")
    p.call("L-out", edge(lf, "system", -17), "Menu", "The menu", "&#x2261;")
    rclick = q.get("PAD_RSTICK")
    p.call("R-out", edge(rf, "stick", 44), "Right stick", "Turn" + ("  -  click: " + rclick.lower() if rclick else ""), "R")
    up, down = q.get("PAD_RUP"), q.get("PAD_RDOWN")
    p.call("R-out", rf((bb["stick"][0], bb["stick"][1] - 44)), "Right stick up / down",
           "%s / %s" % (up, down.lower()) if (up or down) else "Free - VR Options > Controls", "&#x2195;")
    p.call("R-in", edge(rf, "B", -27), "B", job(q.get("PAD_B")), "B")
    p.call("R-in", edge(rf, "A", -27), "A", job(q.get("PAD_A")), "A")
    p.call("R-out", edge(rf, "system", 17), "Meta button", "The headset's menu - hold: recenter", "&#x221E;")
    p.call("S-L", ls(sb["trigger"]), "Left trigger", job(q.get("PAD_LTRIGGER")) + " (brake on a bike)")
    p.call("S-L", ls(sb["grip"]), "Left grip", "Run (hold)")
    p.call("S-R", rs(sb["trigger"]), "Right trigger", "Fire (throttle on a bike)")
    p.call("S-R", rs(sb["grip"]), "Right grip (tap)", "Scope zoom")
    return p, ["Hold both grips: recenter.   On a motorbike or snowmobile: hold both grips and steer with your hands.",
               "Change any button: VR Options > Controls.   Pause menu: click the left stick to hide it for photos."]

def frame_picture(b):
    f = b["frame"]
    p = Page("Steam Frame", "The Frame's own layout - the Quest picture shows every other controller")
    lshapes, lb, lletters = frame_front(True)
    lf = p.place(lshapes, LF[0], LF[1], FS, True, lletters)
    rshapes, rb, rletters = frame_front(False)
    rf = p.place(rshapes, RF[0], RF[1], FS, False, rletters)
    side, sb = frame_side()
    ls = p.place(side, LS[0], LS[1], SS, True)
    rs = p.place(side, RS[0], RS[1], SS, False)
    at = lambda fn, bb, k, dx=0, dy=0: (fn((bb[k][0], bb[k][1]))[0] + dx, fn((bb[k][0], bb[k][1]))[1] + dy)
    pair = lambda a, b: "%s / %s" % (job(f.get(a)), job(f.get(b)).lower())
    p.call("L-out", at(lf, lb, "dpad", -46, -20), "D-pad up / down", pair("PAD_DUP", "PAD_DDOWN"), "&#x271A;", order=0)
    p.call("L-out", at(lf, lb, "dpad", -46, 20), "D-pad left / right", pair("PAD_DLEFT", "PAD_DRIGHT"), "&#x271A;", order=1)
    lclick = f.get("PAD_LSTICK")
    p.call("L-in", at(lf, lb, "stick", 44), "Left stick", "Walk" + ("  -  click: " + lclick.lower() if lclick else ""), "L")
    p.call("L-out", at(lf, lb, "view", -14), "View", "The menu", "&#x29C9;")
    rclick = f.get("PAD_RSTICK")
    p.call("R-in", at(rf, rb, "stick", -44), "Right stick", "Turn" + ("  -  click: " + rclick.lower() if rclick else ""), "R", order=0)
    p.call("R-in", at(rf, rb, "menu", -14), "Menu", "The menu", "&#x2261;", order=1)
    for n in ("Y", "B", "A"):
        p.call("R-out", at(rf, rb, n, 20), n, job(f.get("PAD_" + n)), n)
    p.call("R-in", at(rf, rb, "X", -14, -14), "X", job(f.get("PAD_X")), "X", order=2)
    p.call("S-L", ls(sb["bumper"]), "LB (left bumper)", job(f.get("PAD_LSHOULDER")))
    p.call("S-L", ls(sb["trigger"]), "Left trigger", job(f.get("PAD_LTRIGGER")) + " (brake on a bike)")
    p.call("S-L", ls(sb["grip"]), "Left grip", "Run (hold)")
    p.call("S-R", rs(sb["bumper"]), "RB (right bumper)", job(f.get("PAD_RSHOULDER")))
    p.call("S-R", rs(sb["trigger"]), "Right trigger", "Fire (throttle on a bike)")
    p.call("S-R", rs(sb["grip"]), "Right grip (tap)", "Scope zoom")
    return p, ["Hold both grips: recenter.   In a menu: the D-pad moves, A selects, B goes back.",
               "Change any button: VR Options > Controls.   Pause menu: click the left stick to hide it for photos."]

class BodyPage(Page):
    """Physical play: the player seen from behind, as they stand, with the
    holsters where the client puts them, and the gestures below."""
    COLS = {"B-L": (40, 560, 520, 1010, "right"), "B-R": (1360, 1880, 520, 1010, "left")}

    def tabs(self):
        t = ['<text x="960" y="458" text-anchor="middle" font-family="Pixel" font-size="16" fill="%s">YOU, SEEN FROM BEHIND</text>' % TURQ,
             '<text x="300" y="496" text-anchor="middle" font-family="Pixel" font-size="13" fill="%s">OTHER HAND SIDE</text>' % ORANGE,
             '<text x="1620" y="496" text-anchor="middle" font-family="Pixel" font-size="13" fill="%s">GUN HAND SIDE</text>' % ORANGE]
        cards = [("SWING TO HIT", ["A fast punch lands. As in", "the game, only a blow to", "the head of the unaware fells."]),
                 ("TWO HANDS", ["Rifles, SMGs, shotguns: grip", "the front with the other", "hand. Aim runs hand to hand."]),
                 ("GLASSES TO YOUR EYES", ["Raise Cate's sunglasses to", "your eyes to put them on;", "grip at the eyes takes them off."]),
                 ("THROW BY HAND", ["Coin or lipstick: hold the", "trigger, swing and let go.", "Your swing sets how far."]),
                 ("WRIST DISPLAY", ["Turn the other wrist to your", "face like a watch: health,", "armor and ammo."])]
        w, gap, x0, y0, h = 352, 20, 40, 1110, 196
        for n, (title, lines) in enumerate(cards):
            x = x0 + n * (w + gap)
            t.append('<rect x="%d" y="%d" width="%d" height="%d" rx="6" fill="#1b0d3d" fill-opacity="0.92" stroke="%s" stroke-width="2.5"/>' % (x, y0, w, h, TURQ))
            t.append('<text x="%d" y="%d" font-family="Pixel" font-size="15" fill="%s">%s</text>' % (x + 18, y0 + 40, ORANGE, title))
            for k, line in enumerate(lines):
                t.append('<text x="%d" y="%d" font-family="Chakra Petch" font-weight="500" font-size="23" fill="%s">%s</text>' % (x + 18, y0 + 86 + k * 34, WHITE, html.escape(line)))
        return t

# What each slot holds, by the client's category (kSlots' last field).
HOLDS = {"CAT_SIDEARM": "Pistols", "CAT_LONG": "Rifles, SMGs, shotguns", "CAT_GADGET": "Gadgets (sunglasses, lighter...)",
         "CAT_THROWN": "Coin and lipsticks", "CAT_NONE": "The next clip (hand reload)"}

def body_picture(sl):
    p = BodyPage("Physical Play", "VR Options > Physical Play turns each part on (the Physical preset: all of it)")
    fig = ('<g fill="#241450" stroke="%s" stroke-width="3" stroke-linejoin="round">'
           '<rect x="935" y="560" width="50" height="40" rx="8"/>'
           '<path d="M 850 612 Q 960 588 1070 612 L 1100 640 L 1080 840 L 1100 1030 L 820 1030 L 840 840 L 820 640 Z"/>'
           '<path d="M 850 612 L 812 626 Q 786 700 780 800 L 766 930 L 800 936 L 818 810 L 836 700 Z"/>'
           '<path d="M 1070 612 L 1108 626 Q 1134 700 1140 800 L 1154 930 L 1120 936 L 1102 810 L 1084 700 Z"/>'
           '<circle cx="960" cy="520" r="52"/>'
           '<line x1="960" y1="880" x2="960" y2="1030" stroke-opacity="0.6"/>'
           '<rect x="836" y="905" width="248" height="22" rx="4" fill="#3E1E84" stroke-width="2"/>'
           '</g>') % TURQ
    p.art.append(fig)
    # The client's slot points (metres from the neck, gun side +x) on the drawing: the neck at (960, 598), 640 px a metre.
    for n, (name, x, y, front, hand, cat) in enumerate(sl, 1):
        px, py = 960 + x * 640, 598 - y * 640
        dash = ' stroke-dasharray="10 7"' if front else ''
        p.art.append('<circle cx="%d" cy="%d" r="34" fill="#0b0518" fill-opacity="0.55" stroke="%s" stroke-width="7"%s/>'
                     '<text x="%d" y="%d" font-family="Pixel" font-size="26" fill="%s" text-anchor="middle" dominant-baseline="central">%d</text>'
                     % (px, py, TURQ, dash, px, py + 2, WHITE, n))
        col = "B-L" if x < 0 else "B-R"
        what = name[0].upper() + name[1:] + (" (in front)" if front else "") + (" - gun hand" if hand == 1 else " - other hand")
        p.call(col, (px - 36 if col == "B-L" else px + 36, py), what, HOLDS.get(cat, cat), str(n))
    return p, ["Reach to a ring and grip to draw; grip there again with it in hand to put it back. A buzz means one is in reach.",
               "Every button still works the old way.   Left-handed (the Leftorium): the sides swap."]

def main():
    b, sl = binds(), slots()
    for fam in ("quest", "frame"):
        print("%s defaults, from VRBinds.cpp:" % fam)
        for k, v in b[fam].items(): print("   %-14s %s" % (k, v))
    print("holster slots, from VRPhysical.cpp:")
    for s in sl: print("   %-12s x %+.2f y %+.2f front %-5s hand %d %s" % s)
    if not os.path.exists(LOGO): print("NOTE: no logo at %s - the header has none" % LOGO)
    os.makedirs(OUT, exist_ok=True)
    for name, (page, ctx) in {
        "Controls - No One Lives Forever VR - Meta Quest 3.png": quest_picture(b),
        "Controls - No One Lives Forever VR - Steam Frame.png": frame_picture(b),
        "Controls - No One Lives Forever VR - Physical Play.png": body_picture(sl),
    }.items():
        path = os.path.join(OUT, name)
        page.render(ctx, path)
        print("wrote", path)

main()
