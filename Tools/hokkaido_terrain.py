"""Hokkaido relief in slope-local metres. X downhill, Y skier's right."""

import numpy as np

SIZE = 4096
STEP = 4
SIDE = SIZE // STEP + 1
X = np.arange(SIDE)[:, None] * STEP
Y = X.T - SIZE // 2

# Cross-section stations of the old crater wall and its eroded lava flows.
# Each spine has its own strike, taper, scarp aspect and saddle openings.
STATIONS = [0, 380, 840, 1350, 1900, 2440, 3150, 3800, 4096]
SPINES = (
    # Crest offsets, relief, half width, scarp side, traversable cols
    ([-1550, -1600, -1580, -1700, -1790, -1770, -1850, -2000, -2050], 172, 255, 1, (650, 1960)),
    ([-810, -880, -1060, -1180, -1350, -1260, -1150, -1360, -1420], 135, 205, -1, (1350, 2740)),
    ([-400, -370, -510, -570, -690, -810, -785, -710, -580], 112, 180, 1, (920, 2300)),
    ([-68, -88, -110, -90, -140, -86, -160, -310, -400], 51, 88, 1, (570, 1400, 2700)),
    ([112, 180, 214, 260, 228, 250, 310, 265, 230], 99, 155, -1, (760, 1850, 3040)),
    ([495, 470, 565, 720, 860, 890, 770, 630, 550], 131, 194, -1, (1170, 2130)),
    ([820, 940, 1100, 1120, 1270, 1390, 1470, 1410, 1370], 151, 224, 1, (780, 1690)),
    ([1410, 1370, 1510, 1700, 1790, 1720, 1830, 1940, 1970], 190, 290, -1, (1050, 2670)),
)

# Drop, fall-line offsets and hand-paced hit spacing. The summit line joins
# Birch Glade at its drop. The other entrances have independent runouts.
LINES = {
    "Summit Ridge": (
        [(4, 0), (232, 12), (444, -14), (680, 2), (928, 60), (1172, 8), (1428, -30)],
        [64, 144, 228, 304, 396, 480, 544, 628, 696, 784, 872, 948, 1020, 1108, 1196, 1268, 1352]),
    "North Bowl": (
        [(268, -160), (576, -178), (972, -252), (1380, -205), (1820, -281),
         (2180, -360), (2580, -301), (3100, -485), (3572, -516), (4052, -468)],
        [332, 412, 496, 588, 664, 736, 816, 904, 988, 1056, 1144, 1224]),
    "East Pillows": (
        [(348, 360), (420, 360), (548, 360), (628, 340), (940, 394), (1216, 369), (1692, 480),
         (2200, 542), (2752, 490), (3180, 544), (3640, 447), (4052, 390)],
        [620, 708, 780, 844, 916, 1004, 1080, 1156]),
    "Birch Glade": (
        [(1428, -30), (1700, 3), (1920, -20), (2380, 70), (2880, 38),
         (3160, -39), (3456, 31), (3840, 85), (4052, 36)],
        [1492, 1576, 1644, 1732, 1820, 1884, 1960, 2040, 2128, 2204]),
    "Village Traverse": (
        [(2888, -1080), (3120, -1052), (3436, -1002), (3628, -1008), (3872, -978), (4052, -990)],
        [2952, 3024, 3104, 3192, 3256, 3332, 3412, 3496, 3584, 3656, 3728, 3820, 3900, 3968]),
}

# Descending links over four saddles. Anchor to the two adjoining runs.
TRAVERSES = (
    ("North Saddle", "Summit Ridge", 420, "North Bowl", 720),
    ("Crater Rim", "Summit Ridge", 560, "East Pillows", 960),
    ("Birch Cut", "Birch Glade", 2480, "North Bowl", 2900),
    ("East Col", "Birch Glade", 2840, "East Pillows", 3240),
)


def smooth(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


def mound(t):
    return np.maximum(0, 1 - t * t) ** 2


def centre(points, x):
    return np.interp(x, *zip(*points))


def traverses():
    for name, first, start, last, end in TRAVERSES:
        yield name, [(start, centre(LINES[first][0], start)), (end, centre(LINES[last][0], end))]


def profile(z, points, stations, shift=0):
    return np.array([np.interp(y, Y[0], z[x // STEP])
                     for x, y in zip(stations, centre(points, stations) + shift)])


def drift_noise(rng, length, width):
    """Anisotropic interpolated snow and rock variation, in metres."""
    x = X / length
    y = (Y + SIZE // 2) / width
    samples = rng.uniform(-1, 1, (int(x.max()) + 2, int(y.max()) + 2))
    i, j = x.astype(int), y.astype(int)
    u, v = smooth(x - i), smooth(y - j)
    return ((1 - u) * ((1 - v) * samples[i, j] + v * samples[i, j + 1]) +
            u * ((1 - v) * samples[i + 1, j] + v * samples[i + 1, j + 1]))


def massif():
    # Steep headwall, receding benches in the birches, shallow alluvial fan.
    grade = np.interp(X, STATIONS, [-.06, -.16, -.08, -.025, .02, -.04, .035, .14, .23])
    base = 73 + STEP * np.cumsum(grade, axis=0)
    alpine = 1 - smooth((X - 460) / 3280)
    rock = .22 + .78 * alpine
    z = base + rock * (15 * np.cos(Y / 139 + X / 335) - 18 * np.cos(Y / 303 - X / 266))

    rng = np.random.default_rng(1962)
    fracture = drift_noise(rng, 64, 45) + .43 * drift_noise(rng, 21, 16)
    for i, (path, height, width, sign, cols) in enumerate(SPINES):
        # Dissect the rim with branching ribs running obliquely into the bowl.
        phase = i * 2.36
        crest = np.interp(X, STATIONS, path) + 9 * np.sin(X / 86 + phase) + 3 * np.cos(X / 27 + phase)
        distance = (Y - crest) * sign + 7 * fracture
        shoulder = width * (1 + .16 * np.sin(X / 156 - phase))
        reach = distance / np.where(distance > 0, .73 * shoulder, 1.38 * shoulder)
        profile = np.maximum(1 - np.abs(reach), 0)
        ribs = X - .86 * np.abs(distance) + 12 * np.sin(distance / 37 + phase)
        # A pair of broken basalt benches, a wind-loaded edge, then talus.
        ledge = distance + 4 * np.sin(ribs / 16)
        cap = smooth((13 - ledge) / 9) * smooth((distance + 52) / 49)
        band = mound((ledge - 34) / 17) * smooth((56 - ribs % 93) / 17) * smooth((ribs % 93) / 16)
        relief = height * profile ** 1.55 * (.82 + .12 * np.sin(X / 120 + phase))
        relief += (9 * cap + 6 * band + 5 * np.cos(ribs / 23) + 2 * np.cos(ribs / 9)) * profile
        for col in cols:
            relief *= 1 - .94 * mound((X + distance * .54 - col) / 325)
        z += rock * relief

        # Satellite ridges fork off the windward flank and curl around a bowl.
        for root, spread in [(140 + 78 * (i % 4), 1.15), (1240 + 138 * (i % 3), 1.5)]:
            branch = (X - root) / 720
            fork = distance + spread * shoulder * np.sin(np.clip(branch, 0, 1) * 2)
            ribs = np.maximum(1 - np.abs(fork) / (.57 * width), 0)
            z += rock * height * .45 * ribs ** 1.5 * mound((branch - .5) * 2)

    # Tributaries run down the flanks and converge in the deeper creek bed.
    for start, end, width in [(-1910, -1630, 42), (-1020, -915, 70), (-580, -580, 52),
                              (31, 0, 44), (660, 457, 65), (1170, 985, 42), (1870, 1610, 58)]:
        stream = start + (end - start) * X / SIZE + 63 * np.sin(X / 285 + start)
        bank = (Y - stream - 12 * np.sin(X / 78)) / width
        z -= (8 + 10 * alpine) * mound(bank) + 3.5 * mound(bank / .29)

    # Fold wind-drifted snow over the rock. Shorter wavelengths fade on the fan.
    rake = X + .31 * Y + 12 * np.sin(Y / 43 - X / 107) + 20 * fracture
    z += rock * (.9 * np.sin(rake / 19) + .48 * np.sin(rake / 8 + Y / 21))
    z += rock * (8 * drift_noise(rng, 117, 63) + 4 * fracture + 1.3 * drift_noise(rng, 11, 9))

    # Broken wind rows throughout the unmarked faces. Vary the strike,
    # span and spacing independently for each catchment.
    for left in range(-2048, 2048, 56):
        cols = slice((left + 2048) // STEP, (left + 2048 + 116) // STEP)
        for x in range(int(rng.integers(44, 118)), 4016, int(rng.integers(70, 101))):
            rows = slice((x - 44) // STEP, (x + 44) // STEP)
            y = Y[:, cols] - left - rng.uniform(37, 73)
            along = X[rows] - x + rng.uniform(-14, 14) + y * rng.uniform(-.53, .53)
            crest = smooth(1 + along / 22) * smooth(1 - along / rng.uniform(5, 12))
            z[rows, cols] += rng.uniform(1.2, 3.2) * crest * mound(y / rng.uniform(25, 36))
    return z


def hits(name):
    points, stations = LINES[name]
    stations = stations.copy()
    index = list(LINES).index(name)
    rng = np.random.default_rng(819 + index)
    while stations[-1] < points[-1][0] - 160:
        stations.append(stations[-1] + 4 * int(rng.integers(16, 24)))
    # The three original entrance hits are now the high-resolution chain.
    # Retain the seeded shapes downstream of the apron.
    replaced = 3 if name == "East Pillows" else 0
    rng.random(2 * replaced)
    for i, x in enumerate(stations, start=replaced):
        kind = ("lip", "pillow", "bank", "lip", "gap", "pillow", "roller")[(i + index) % 7]
        if name == "East Pillows" and i % 3 == 0:
            kind = "pillow"
        yield x, kind, rng.uniform(-6, 6), rng.uniform(.86, 1.15), (-1) ** i


def shape_line(z, name):
    points, _ = LINES[name]
    start, end = points[0][0], points[-1][0]
    offset = Y - centre(points, X)
    width = 26 + 6 * np.cos(X / 74)
    # Recessed floor with a shallow transverse grade. Blend into the eroded
    # flank beyond the outside bank. Leave alternate shoulders to bypass airs.
    floor = profile(z, points, X[:, 0])
    padded = np.pad(floor, 16, mode="edge")
    weights = np.hanning(33)
    bed = np.convolve(padded, weights / weights.sum(), "valid")[:, None]
    bank = offset / width
    channel = bed + np.minimum(bank ** 2, 3) * (1.4 + .7 * np.cos(X / 72))
    channel += .72 * np.sin((X + .43 * offset) / 18) + .21 * np.sin((X - .38 * offset) / 7)
    feather = smooth((X - start + 87) / 72) * smooth((end + 90 - X) / 80)
    z += feather * smooth((2.25 - np.abs(bank)) / 1.47) * (channel - z)

    # Frame each entrance with a projecting buttress. The first cleft sits
    # within the streamed foreground even when the panorama is out of view.
    side = -1 if name in ("Summit Ridge", "East Pillows") else 1
    along = X - start
    face = side * offset - 40 - 5 * np.cos(along / 27) - 1.8 * np.sin(along / 7)
    ledge = smooth((face + 6) / 9) * smooth((46 - face) / 40)
    z += (13 * mound((along - 61) / 103) + 7 * mound((along - 159) / 54)) * ledge

    for x, kind, shift, scale, sign in hits(name):
        # Work locally. The lee-side trough is followed by a long, falling
        # apron rather than the opposing face of a symmetrical noise bump.
        rows = slice((x - 40) // STEP, (x + 60) // STEP + 1)
        y = offset[rows] - shift
        along = X[rows] - x - np.clip(sign * y, -24, 24) * .16
        cross = mound(y / (24 * scale))
        lip = smooth((along + 20) / 20) * smooth((6 - along) / 6)
        landing = mound((along - 14) / 32)
        if kind == "lip":
            feature = (2.25 * lip - .84 * landing) * cross
        elif kind == "gap":
            creek = mound((along - 7) / 10)
            feature = (1.8 * lip - 2.45 * creek - .85 * landing) * mound(y / 37)
        elif kind == "pillow":
            feature = (2.9 * smooth((along + 26) / 24) * smooth((6 - along) / 6) - landing) * cross
            for step in (1, 2):
                feature += 1.35 * mound((along - step * 12) / 10) * mound((y - sign * step * 10) / 11)
        elif kind == "bank":
            feature = 4.8 * mound((along + sign * y * .72) / 20) * mound((y - sign * 12) / 22)
            feature -= 1.8 * landing * mound((y + sign * 5) / 13)
        else:
            feature = 1.55 * mound((along + .32 * y) / 16) * mound(y / 31)
        # Stagger an optional side hit on the steeper shoulder.
        feature += 2.4 * mound((y + sign * 29) / 12) * mound((along - 19) / 15)
        z[rows] += scale * feature


def cut_saddle(z, points):
    start, end = points[0][0], points[-1][0]
    rows = slice(start // STEP, end // STEP + 1)
    x = X[rows]
    across = Y - centre(points, x)
    raw = profile(z, points, x[:, 0])
    weights = np.hanning(23)
    bench = np.convolve(np.pad(raw, 11, mode="edge"), weights / weights.sum(), "valid")
    # Fill small reversals on the traverse before feathering into each run.
    rise = .22 * x[:, 0]
    bench = rise + np.maximum.accumulate((bench - rise)[::-1])[::-1]
    fade = smooth((x - start) / 60) * smooth((end - x) / 60)
    z[rows] += fade * smooth((30 - np.abs(across)) / 21) * (bench[:, None] - z[rows])


def east_shelf(z):
    # The 24 degree slope frame accounts for part of the pitch. Another
    # atan(.555) gives a 53 degree headwall beneath the runtime pillows.
    fade = smooth((X - 224) / 116) * smooth((604 - X) / 56)
    across = smooth((Y - 304) / 40) * smooth((416 - Y) / 40)
    wall = 47 - .555 * (X - 348)
    approach = 49.22 + .18 * (X - 344)
    # Roll out of the wall over 20 m, then coast back into the lower bowl.
    distance = np.clip(X - 420, 0, 20)
    exit_floor = 7.04 - .555 * distance + .795 * distance ** 2 / 40
    exit_floor += .22 * np.maximum(X - 440, 0)
    shelf = np.where(X < 344, approach, np.where(X <= 420, wall, exit_floor))
    z += fade * across * (shelf - z)


def heights_cm():
    z = massif()
    for name in LINES:
        shape_line(z, name)
    for _, points in traverses():
        cut_saddle(z, points)
    # Snow accumulates at the foot of a cut and fills uphill dead ends.
    # Limit relief grades relative to the inclined plane before quantizing.
    # Spread deep deposits laterally so a small notch on a crest cannot
    # leave a straight groove running hundreds of metres back up the face.
    rise = .29 * X
    fill = rise + np.maximum.accumulate((z - rise)[::-1], axis=0)[::-1]
    weights = np.hanning(15)
    padded = np.pad(fill, ((0, 0), (7, 7)), mode="edge")
    spread = np.array([np.convolve(row, weights / weights.sum(), "valid") for row in padded])
    variation = drift_noise(np.random.default_rng(471), 53, 32)
    z = fill + smooth((fill - z) / 9) * (spread + variation - fill)
    east_shelf(z)
    rise = .345 * X
    z = rise + np.maximum.accumulate((z - rise)[::-1], axis=0)[::-1]
    fall = .97 * X
    z = np.maximum.accumulate(z + fall, axis=0) - fall
    cm = np.rint(z * 100)
    if not np.all(np.isfinite(cm) & (np.abs(cm) <= 32767)):
        raise ValueError("Relief must fit signed centimetres")
    return cm.astype("<i2")


def validate_lines(cm):
    """Measure the actual quantized contact profiles in slope coordinates."""
    z = cm / 100
    if np.max(np.diff(z, axis=0)) / STEP >= .35:
        raise ValueError("An uphill bench blocks a fall-line exit")
    for name, (points, _) in LINES.items():
        # The entrance chain is measured at ski resolution in HokkaidoTests.
        last = 548 if name == "East Pillows" else points[0][0]
        for x, kind, shift, _, _ in hits(name):
            stations = np.arange(x - 16, x + 45, STEP)
            grade = np.diff(profile(z, points, stations, shift)) / STEP
            if not 60 <= x - last <= 96 or grade[:4].max() - grade[4:7].min() < .1:
                raise ValueError(f"{name} {x} m: missing or mistimed {kind}")
            # 28 m of falling apron, 16-44 m past the takeoff.
            apron = grade[8:]
            if apron.max() > .35 or apron.min() < -.4 or np.abs(np.diff(apron)).max() > .15:
                raise ValueError(f"{name} {x} m: abrupt landing after {kind}")
            last = x
    for name, points in traverses():
        stations = np.arange(points[0][0], points[-1][0] + 1, STEP)
        if np.diff(profile(z, points, stations)).max() / STEP > .44:
            raise ValueError(f"{name}: traverse loses its downhill exit")
