"""Reproduce the Snow Gym's rigid, fully submerged two-ski reference case."""

from math import asin, cos, degrees, isclose, radians, sin


MASS = 80.0  # kg, including equipment
GRAVITY = 9.81  # m/s²
SLOPE = radians(30)
LENGTH = 1.75  # m
WIDTH = 0.22  # m, sum of both ski widths
DEPTH = 1.20  # m, normal to the slope
DENSITY = 45.0  # kg/m³
STIFFNESS = 16_000.0  # Pa, illustrative linear law
DYNAMIC_COEFFICIENT = 1.0  # illustrative
WEIGHT_NORMAL = MASS * GRAVITY * cos(SLOPE)
DRIVE = MASS * GRAVITY * sin(SLOPE)


def equilibrium(aft, speed):
    """Return pitch (rad) and mid-ski sink (m) for a nose-up input moment."""
    if aft < 0 or speed < 0:
        raise ValueError("This case assumes forward travel and neutral or aft input")
    moment = WEIGHT_NORMAL * aft
    sine = 12 * moment * DEPTH / (STIFFNESS * WIDTH * LENGTH**3)
    if sine >= 1:
        raise ValueError("No small-angle trim solution")
    pitch = asin(sine)
    mean_pressure = WEIGHT_NORMAL / (WIDTH * LENGTH * cos(pitch))
    dynamic_pressure = DYNAMIC_COEFFICIENT * DENSITY * (speed * sine)**2
    sink = DEPTH * (mean_pressure - dynamic_pressure) / STIFFNESS
    if sink <= LENGTH * sine / 2 or sink + LENGTH * sine / 2 >= DEPTH:
        raise ValueError("Partial or bed contact requires a different solution")
    return pitch, sink


def check_strips(aft, speed):
    """Independently sum strip loads, moments and absorbed power at steady trim."""
    pitch, sink = equilibrium(aft, speed)
    count = 1024
    step = LENGTH / count
    support = drag = moment = absorbed = 0.0
    for index in range(count):
        along = (index + 0.5) * step - LENGTH / 2
        depth = sink - along * sin(pitch)
        closing = speed * sin(pitch)
        pressure = STIFFNESS * depth / DEPTH + DYNAMIC_COEFFICIENT * DENSITY * closing**2
        force = pressure * WIDTH * step
        support += force * cos(pitch)
        drag += force * sin(pitch)
        moment += force * along
        absorbed += force * closing
    # Midpoint integration of the quadratic moment integrand has O(count^-2) error.
    assert isclose(support, WEIGHT_NORMAL, rel_tol=1e-10)
    assert isclose(moment, -WEIGHT_NORMAL * aft, rel_tol=2e-6, abs_tol=1e-9)
    assert isclose(absorbed, speed * drag, rel_tol=1e-10)
    assert absorbed >= 0
    acceleration = (DRIVE - drag) / MASS
    offset = LENGTH * sin(pitch) / 2
    print(f"{speed:5.1f} {100*aft:5.1f} {degrees(pitch):6.2f} "
          f"{100*(sink-offset):6.2f} {100*sink:6.2f} {100*(sink+offset):6.2f} "
          f"{drag:6.1f} {acceleration:6.2f}")


if __name__ == "__main__":
    print("Speed and acceleration in SI, distances in cm, pitch in degrees, drag in N")
    print("speed   aft  pitch    tip    mid   tail   drag  accel")
    for speed in (6.0, 12.0, 18.0):
        for aft in (0.0, 0.06, 0.12):
            check_strips(aft, speed)
