"""Approximate right Spinthrow sensor positions, in watch-frame coordinates."""
import cmath
import math


def sensors(rows, rc, angle, end):
    # Each sample holds the Mario position and foot height at one watch F.
    # Use straight interpolation for a single missing watch sample.
    tails = []
    last = None
    for frame in range(rc + 10, min(end+1, rc+10+105)):
        if frame in rows:
            p, y = rows[frame][:2]
        else:
            p, y = [(a+b)/2 for a,b in zip(rows[frame-1][:2], rows[frame+1][:2])]
        step = frame - rc - 10
        k = max(0, step-9)
        if step == 9:
            tails = [last]*5
        elif step > 9:
            new = [last]
            for x,h in tails[:4]:
                diff = math.hypot(abs(p-x), y-h)
                r = 40/diff if diff else 0
                new.append((x+(p-x)*r, h+(y-h)*r))
            tails = new
        a = 330 + 3*min(step+1,10) + 8*k
        first = cmath.rect(min(60*(step+1)+175,750), math.radians(90-angle+a))
        second = cmath.rect(min(50+6*k,450), math.radians(90-angle+19*k))
        u = min(k/8, 1)
        t = (-0.5*u*u + 1.5)*u
        x, h = p + first*(1-t) + second*t, y+70
        if last is not None:
            dx, dh = x-last[0], h-last[1]
            length = math.hypot(abs(dx), dh)
            if length > 200:
                x, h = last[0]+200*dx/length, last[1]+200*dh/length
        last = (x,h)
        yield frame, [last, *tails]


def trigger(rows, rc, angle, end, cloud, radius):
    """Effective combined radius fitted to contact effects, not a BYML value."""
    for frame, points in sensors(rows, rc, angle, end):
        for index, (p, y) in enumerate(points):
            if math.hypot(abs(p-cloud), y-600) <= radius:
                return frame, index
    return None
