"""Turns photos of handwriting into fonts.

    python tools/make_handwriting.py              makes all three
    python tools/make_handwriting.py --check DIR  also saves pictures there, to
                                                  check each letter was found

Reads   assets/handwriting/<writer>.jpeg   (never changed)
Writes  assets/fonts/<writer>.ttf

Each photo has the same six rows. PLACES says roughly where the middle of each
character is, measured on the photo at 1500 pixels wide, so for a new photo of
the same person its places must be measured again. Each mark of ink goes to
the nearest place. "junk" is a crossing-out or a stray dot, and is left out.

The lines of writing are not level, so each character is put on the baseline by
the rules below and not by its place in the photo. Needs numpy, OpenCV, Pillow
and fontTools.
"""
import os
import sys

import cv2
import numpy as np
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from PIL import Image, ImageOps

ASSETS = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets')
ROWS = ['ABCDEFGHIJKLM', 'NOPQRSTUVWXYZ', 'abcdefghijklm', 'nopqrstuvwxyz', '0123456789', '.,\'"!?:;-—()#>/&']

PLACES = {
    'hale': [
        [(85, 60), (222, 58), (322, 65), (443, 70), (545, 80), (637, 75), (727, 82), (797, 82), (875, 78), (948, 76), (1020, 77), (1105, 78), (1193, 70)],
        [(85, 180), (223, 172), (333, 167), (438, 172), (545, 172), (627, 173), (722, 172), (798, 168), (873, 170), (946, 172), (1016, 176), (1096, 178), (1203, 178)],
        [(93, 298), (215, 283), (327, 292), (428, 282), (517, 290), (621, 280), (720, 297), (797, 266), (863, 262), (928, 290), (1002, 272), (1105, 268), (1217, 268)],
        [(100, 412), (213, 407), (321, 420), (427, 412), (512, 386), (611, 386), (695, 378), (792, 384), (868, 382), (950, 382), (1005, 382), (1088, 405), (1187, 380)],
        [(127, 503), (208, 500), (318, 495), (412, 496), (515, 490), (609, 478), (675, 478), (781, 463), (865, 463), (940, 470)],
        [(124, 594), (201, 601), (296, 560), (393, 558), (502, 567), (582, 567), (652, 565), (714, 580), (790, 567), (890, 562), (985, 560), (1058, 560), (1138, 546), (1240, 558), (1298, 562), (1420, 572)],
    ],
    'ito': [
        [(112, 92), (243, 95), (388, 102), (482, 105), (568, 103), (663, 103), (735, 118), (825, 110), (900, 110), (980, 115), (1075, 117), (1141, 118), (1218, 120)],
        [(93, 232), (233, 215), (365, 203), (470, 220), (553, 217), (630, 220), (727, 222), (817, 215), (893, 212), (970, 217), (1060, 221), (1122, 221), (1195, 226)],
        [(75, 367), (227, 355), (335, 357), (445, 340), (522, 356), (645, 338), (705, 370), (785, 325), (866, 320), (910, 340), (1000, 325), (1068, 317), (1147, 330)],
        [(67, 480), (222, 478), (318, 495), (417, 490), (498, 455), (597, 458), (675, 450), (770, 452), (848, 452), (915, 453), (985, 450), (1050, 475), (1132, 447)],
        [(78, 638), (200, 618), (297, 617), (376, 608), (471, 586), (568, 582), (648, 575), (733, 577), (822, 577), (907, 581)],
        [(89, 779), (176, 793), (280, 750), (380, 740), (475, 752), (562, 765), (629, 755), (690, 770), (785, 740), (886, 718), (975, 711), (1030, 711), (1127, 705), (1247, 708), (1315, 708), (1380, 690)],
    ],
    'rin': [
        [(93, 85), (236, 80), (357, 80), (485, 82), (575, 85), (667, 78), (750, 88), (830, 88), (905, 82), (987, 90), (1065, 88), (1131, 98), (1223, 98)],
        [(103, 207), (240, 203), (347, 203), (482, 208), (573, 192), (660, 188), (750, 185), (824, 190), (894, 187), (988, 182), (1058, 180), (1115, 186), (1217, 192)],
        [(110, 360), (250, 345), (341, 343), (460, 315), (547, 325), (658, 318), (753, 325), (836, 282), (896, 278), (962, 298), (1040, 274), (1107, 274), (1208, 282)],
        [(110, 483), (228, 479), (326, 495), (432, 478), (528, 445), (621, 450), (710, 428), (806, 427), (873, 415), (951, 412), (1036, 409), (1082, 455), (1204, 386)],
        [(107, 625), (224, 608), (322, 597), (407, 590), (514, 568), (608, 562), (701, 553), (783, 550), (853, 545), (947, 550)],
        [(117, 750), (205, 762), (306, 712), (394, 697), (473, 724), (571, 712), (674, 723), (740, 738), (840, 702), (950, 682), (1028, 671), (1085, 665), (1180, 650), (1270, 658), (1337, 646), (1408, 620)],
    ],
}
JUNK = {
    'hale': [(1345, 565)],
    'ito': [(1300, 120), (1208, 323)],
    'rin': [(1020, 547), (1063, 533)],
}
# Lines to cut along, where two characters touch: x1, y1, x2, y2.
CUTS = {
    'hale': [],
    'ito': [(666, 426, 694, 426)],  # g and t
    'rin': [],
}
# Strokes added where a gap makes a character look like another one.
JOINS = {
    'hale': [],
    'ito': [(821.5, 559.5, 819.5, 573)],  # 8 looked like 3, so 2089 looked like 2039
    'rin': [],
}
PEN = 6.0  # how wide those strokes are

ZOOM = 6        # each photo is enlarged this much, so edges come out smooth
SHARPEN = 1.6
THRESHOLD = 0.52  # higher makes the pen thinner
EM = 1000
CAP = 660       # heights, in font units
X_HEIGHT = 430
TALL = 700
EVEN = 0.65     # 0 keeps every size as it was written, 1 makes them all match
BEARING = 38    # space at each side of a character
SPACE = 270
MOST_UNDER = 320  # how far a tail can go under the letter before it
MOST_UNDER_J = 130  # less for j, which starts words


def read_ink(writer):
    """Returns the enlarged ink as 0 or 255, and how far 1500-wide places are scaled."""
    im = Image.open(os.path.join(ASSETS, 'handwriting', writer + '.jpeg'))
    rgb = np.asarray(ImageOps.exif_transpose(im).convert('RGB')).astype(np.float32)
    # Blue ink is darkest in red. Dividing by the paper takes out the shadows.
    red = cv2.GaussianBlur(rgb[:, :, 0], (0, 0), 0.6)
    paper = cv2.GaussianBlur(cv2.dilate(red, np.ones((31, 31))), (0, 0), 25)
    ink = np.clip(1.0 - red / paper, 0, 1)
    # Sharpened, or the gaps inside small letters such as e fill in.
    ink = np.clip(ink + SHARPEN * (ink - cv2.GaussianBlur(ink, (0, 0), 3.0)), 0, 1.5)
    ink = cv2.resize(ink, None, fx=ZOOM, fy=ZOOM, interpolation=cv2.INTER_CUBIC)
    ink = cv2.GaussianBlur(ink, (0, 0), ZOOM * 0.45)
    # Part of the way from the paper to the middle of a pen stroke.
    strong = np.percentile(ink[ink > 0.3], 60)
    return (ink > strong * THRESHOLD).astype(np.uint8) * 255, im.size[0] / 1500.0 * ZOOM


def find_characters(writer):
    """Returns {character: mask}, where each mask is the whole enlarged photo's
    ink for that character, cropped, with its left and top: (mask, x, y)."""
    ink, scale = read_ink(writer)
    for x1, y1, x2, y2 in CUTS[writer]:
        cv2.line(ink, (int(x1 * scale), int(y1 * scale)), (int(x2 * scale), int(y2 * scale)), 0, ZOOM // 2)
    for x1, y1, x2, y2 in JOINS[writer]:
        cv2.line(ink, (int(x1 * scale), int(y1 * scale)), (int(x2 * scale), int(y2 * scale)), 255, int(PEN * scale))
    places = [(c, p) for row, points in zip(ROWS, PLACES[writer]) for c, p in zip(row, points)]
    for row, points in zip(ROWS, PLACES[writer]):
        assert len(row) == len(points), (writer, row, len(points))
    places += [(None, p) for p in JUNK[writer]]
    middles = np.array([p for _, p in places], float) * scale

    count, labels, stats, _ = cv2.connectedComponentsWithStats(ink)
    marks = {}
    for i in range(1, count):
        x, y, w, h, area = stats[i]
        if area < (3.0 * scale) ** 2 * 0.6:
            continue  # a speck
        middle = np.array([x + w / 2, y + h / 2])
        away = np.hypot(*(middles - middle).T)
        best = int(away.argmin())
        if away[best] > 56 * scale:
            print(writer, 'left out a mark at', (middle / scale).round())
            continue
        marks.setdefault(places[best][0], []).append(i)

    found = {}
    for c, parts in marks.items():
        if c is None:
            continue
        x = min(stats[i][0] for i in parts)
        y = min(stats[i][1] for i in parts)
        r = max(stats[i][0] + stats[i][2] for i in parts)
        b = max(stats[i][1] + stats[i][3] for i in parts)
        found[c] = (np.isin(labels[y:b, x:r], parts).astype(np.uint8) * 255, x, y)
    missing = [c for row in ROWS for c in row if c not in found]
    if missing:
        print(writer, 'MISSING', missing)
    return found


def body_top(mask):
    """The top of a letter without its dot, for i and j."""
    rows = np.flatnonzero(mask.any(axis=1))
    gaps = np.flatnonzero(np.diff(rows) > 1)
    return rows[gaps[0] + 1] if len(gaps) else rows[0]


def place(c, mask, unit):
    """Returns (scale, bottom): its size, and how far its lowest ink is from the
    baseline. `unit` turns the photo's pixels into font units, on average."""
    h = mask.shape[0]

    def sized(height, pixels=h):
        natural = pixels * unit
        return unit * (height / natural) ** EVEN

    if c in 'acemnorsuvwxz':
        return sized(X_HEIGHT), 0
    if c in 'bdhklt':
        return sized(TALL * (0.86 if c == 't' else 1.0)), 0
    if c == 'i':
        return sized(X_HEIGHT + 190), 0
    if c == 'j':
        s = sized(X_HEIGHT + 230, h - body_top(mask))
        return s, X_HEIGHT - (h - body_top(mask)) * s
    if c in 'gpqy':
        s = sized(X_HEIGHT + (330 if c == 'y' else 270))
        return s, X_HEIGHT - h * s
    if c == 'f':
        s = sized(TALL + 130)
        return s, TALL - h * s
    if c == 'Q':
        s = sized(CAP + 130)
        return s, CAP - h * s
    if c.isupper() or c.isdigit() or c in '!?#&':
        return sized(CAP * (0.9 if c in '#&' else 1.0)), 0
    if c in '()/':
        return sized(CAP + 130), -100
    if c == '.':
        return unit, 0
    if c == ',':
        return unit, 70 - h * unit
    if c == ';':
        s = sized(X_HEIGHT + 80)
        return s, X_HEIGHT - 30 - h * s
    if c == ':':
        return sized(X_HEIGHT - 60), 20
    if c in '\'"':
        return unit, CAP + 20 - h * unit
    if c in '-—':
        return unit, X_HEIGHT * 0.55 - h * unit / 2
    if c == '>':
        return sized(X_HEIGHT), 60
    raise ValueError(c)


def draw(c, mask, scale, bottom):
    """Returns (glyph, width). Its edges are smooth curves."""
    pad = ZOOM
    big = cv2.copyMakeBorder(mask, pad, pad, pad, pad, cv2.BORDER_CONSTANT)
    contours, _ = cv2.findContours(big, cv2.RETR_CCOMP, cv2.CHAIN_APPROX_NONE)
    pen = TTGlyphPen(None)
    h = mask.shape[0]
    # Spaced by the part above the baseline, so that a tail goes under the
    # letter beside it, but not so far that it closes up the space before a word.
    above = mask[:int(h + bottom / scale)] if c in 'fgjpqyQ' else mask
    columns = np.flatnonzero(above.any(axis=0))
    left, right = min(columns[0], int((MOST_UNDER_J if c == 'j' else MOST_UNDER) / scale)), columns[-1] + 1
    for contour in contours:
        points = contour[:, 0, :].astype(float)
        if len(points) < ZOOM * 4:
            continue
        # Evenly spaced points, each averaged with its neighbours, so the steps
        # between pixels go. TrueType then joins them with curves.
        n = ZOOM // 2
        ring = np.concatenate([points[-n:], points, points[:n]])
        smooth = np.stack([np.convolve(ring[:, k], np.ones(2 * n + 1) / (2 * n + 1), 'valid') for k in (0, 1)], 1)
        steps = max(8, int(len(smooth) / (ZOOM * 1.1)))
        chosen = smooth[np.linspace(0, len(smooth), steps, endpoint=False).astype(int)]
        xy = [(int(round((x - pad - left) * scale + BEARING)), int(round((h - (y - pad)) * scale + bottom))) for x, y in chosen]
        pen.qCurveTo(*xy, None)
        pen.closePath()
    return pen.glyph(), int(round((right - left) * scale + 2 * BEARING))


def make_font(writer, found):
    caps = [found[c][0].shape[0] for c in 'ABDEFHIKLMNPRTXZ']
    unit = CAP / float(np.median(caps))

    empty = TTGlyphPen(None).glyph()
    glyphs = {'.notdef': empty, 'space': empty}
    widths = {'.notdef': SPACE, 'space': SPACE}
    characters = {0x20: 'space', 0xA0: 'space'}
    for c, (mask, _, _) in sorted(found.items()):
        name = 'uni%04X' % ord(c)
        glyphs[name], widths[name] = draw(c, mask, *place(c, mask, unit))
        characters[ord(c)] = name
    # Curly quotes and the short dash, in case the text ever uses them.
    for other, c in ((0x2018, "'"), (0x2019, "'"), (0x201C, '"'), (0x201D, '"'), (0x2013, '-')):
        characters[other] = 'uni%04X' % ord(c)

    builder = FontBuilder(EM, isTTF=True)
    builder.setupGlyphOrder(list(glyphs))
    builder.setupCharacterMap(characters)
    builder.setupGlyf(glyphs)
    table = builder.font['glyf']
    builder.setupHorizontalMetrics({n: (widths[n], getattr(table[n], 'xMin', 0) or 0) for n in glyphs})
    builder.setupHorizontalHeader(ascent=820, descent=-330)
    builder.setupNameTable({'familyName': writer.capitalize() + ' Handwriting', 'styleName': 'Regular'})
    builder.setupOS2(sTypoAscender=820, sTypoDescender=-330, sTypoLineGap=0, usWinAscent=900, usWinDescent=400,
                     sxHeight=X_HEIGHT, sCapHeight=CAP)
    builder.setupPost()
    out = os.path.join(ASSETS, 'fonts', writer + '.ttf')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    builder.save(out)
    print(writer + '.ttf', len(found), 'characters,', os.path.getsize(out) // 1024, 'KB')


def save_check(writer, found, folder):
    size = 130
    order = [c for row in ROWS for c in row]
    sheet = np.full((6 * size, 16 * size), 255, np.uint8)
    for r, row in enumerate(ROWS):
        for k, c in enumerate(row):
            if c not in found:
                continue
            mask = found[c][0]
            z = min(1.0, (size - 20) / max(mask.shape))
            small = cv2.resize(mask, None, fx=z, fy=z, interpolation=cv2.INTER_AREA)
            y, x = r * size + 10, k * size + 10
            sheet[y:y + small.shape[0], x:x + small.shape[1]] = 255 - small
    for r in range(7):
        sheet[min(r * size, sheet.shape[0] - 1), :] = 190
    for k in range(17):
        sheet[:, min(k * size, sheet.shape[1] - 1)] = 190
    cv2.imwrite(os.path.join(folder, writer + '_letters.png'), sheet)


def main():
    check = sys.argv[2] if len(sys.argv) == 3 and sys.argv[1] == '--check' else None
    for writer in PLACES:
        found = find_characters(writer)
        if check:
            save_check(writer, found, check)
        make_font(writer, found)


if __name__ == '__main__':
    main()
