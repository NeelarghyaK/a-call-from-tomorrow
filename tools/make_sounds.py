"""Generates the game's placeholder sound effects as 16-bit mono WAV files.

Usage: python make_sounds.py <output_dir>
Everything is synthesised from sine waves and noise, so there are no
third-party assets and nothing to license.
"""
import math
import os
import random
import struct
import sys
import wave

RATE = 44100
random.seed(7)


def write(path, samples):
    peak = max(1e-9, max(abs(s) for s in samples))
    scale = min(1.0, 0.89 / peak)
    with wave.open(path, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b''.join(struct.pack('<h', int(s * scale * 32767)) for s in samples))


def env(i, n, attack=0.01, release=0.2):
    t = i / RATE
    total = n / RATE
    a = min(1.0, t / attack) if attack > 0 else 1.0
    r = min(1.0, (total - t) / release) if release > 0 else 1.0
    return max(0.0, a) * max(0.0, r)


def tone(duration, freq_fn, shape_fn=None, attack=0.005, release=0.1, harmonics=((1, 1.0),)):
    n = int(duration * RATE)
    out = []
    phase = 0.0
    for i in range(n):
        u = i / n
        phase += 2 * math.pi * freq_fn(u) / RATE
        v = sum(a * math.sin(phase * h) for h, a in harmonics)
        if shape_fn:
            v *= shape_fn(u)
        out.append(v * env(i, n, attack, release))
    return out


def noise(duration, attack=0.01, release=0.1, smooth=0.9):
    n = int(duration * RATE)
    out = []
    last = 0.0
    for i in range(n):
        last = smooth * last + (1 - smooth) * random.uniform(-1, 1)   # one-pole low-pass
        out.append(last * env(i, n, attack, release))
    return out


def mix(*tracks):
    n = max(len(t) for t in tracks)
    return [sum(t[i] if i < len(t) else 0.0 for t in tracks) for i in range(n)]


def gain(track, g):
    return [s * g for s in track]


def concat(*tracks):
    out = []
    for t in tracks:
        out.extend(t)
    return out


def main(out_dir):
    os.makedirs(out_dir, exist_ok=True)

    # Shift: a quick pitch swoop down and back up, with a breath of noise.
    swoop = tone(0.34, lambda u: 620 - 380 * math.sin(math.pi * u), attack=0.01, release=0.16,
                 harmonics=((1, 1.0), (2, 0.25)))
    write(os.path.join(out_dir, 'shift.wav'), mix(swoop, gain(noise(0.34, 0.02, 0.2, 0.7), 0.5)))

    # Open: a short soft blip when text appears.
    write(os.path.join(out_dir, 'open.wav'),
          tone(0.07, lambda u: 880, shape_fn=lambda u: (1 - u) ** 2, attack=0.002, release=0.03))

    # Solve: two rising notes.
    note = lambda f: tone(0.2, lambda u: f, shape_fn=lambda u: (1 - u) ** 1.5, attack=0.003, release=0.08,
                          harmonics=((1, 1.0), (2, 0.3), (3, 0.1)))
    write(os.path.join(out_dir, 'solve.wav'), concat(note(660)[:int(0.11 * RATE)], note(990)))

    # Deny: a low double buzz.
    buzz = tone(0.09, lambda u: 130, attack=0.003, release=0.03, harmonics=((1, 1.0), (3, 0.5), (5, 0.3)))
    write(os.path.join(out_dir, 'deny.wav'), concat(buzz, [0.0] * int(0.04 * RATE), buzz))

    # Pickup: a quick upward chirp.
    write(os.path.join(out_dir, 'pickup.wav'),
          tone(0.1, lambda u: 480 + 520 * u, shape_fn=lambda u: 1 - u, attack=0.003, release=0.04))

    # Door: a hiss of air and a low thump.
    thump = tone(0.22, lambda u: 90 - 40 * u, shape_fn=lambda u: (1 - u) ** 2, attack=0.004, release=0.1)
    write(os.path.join(out_dir, 'door.wav'), mix(gain(noise(0.3, 0.03, 0.2, 0.85), 1.6), thump))

    # Hum: four seconds of low drone. Every component completes a whole number
    # of cycles in four seconds, so the file loops with no click.
    n = 4 * RATE
    hum = []
    for i in range(n):
        t = i / RATE
        v = (math.sin(2 * math.pi * 55.0 * t)
             + 0.6 * math.sin(2 * math.pi * 82.5 * t)
             + 0.25 * math.sin(2 * math.pi * 110.25 * t))
        v *= 0.8 + 0.2 * math.sin(2 * math.pi * 0.25 * t)   # slow swell, one cycle per loop
        hum.append(v)
    write(os.path.join(out_dir, 'hum.wav'), hum)

    for f in sorted(os.listdir(out_dir)):
        if f.endswith('.wav'):
            print(f, os.path.getsize(os.path.join(out_dir, f)))


if __name__ == '__main__':
    main(sys.argv[1])
