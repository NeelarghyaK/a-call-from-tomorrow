"""Generates the music and the sounds for the time shift, voice messages,
doors, turning pages, pushing crates and typing the code.

Usage: python make_music.py <output_dir> [name ...]
With no names it makes them all: shift radio door page push keypad music. It replaces
any .wav there with the same name, so give names to keep the others.
Needs numpy. Everything is synthesised, so there is nothing to license. The
game's other, simpler sounds come from make_sounds.py.

Everything is in A minor, to match the room hum (A and E).
"""
import os
import sys
import wave

import numpy as np

TAU = 2 * np.pi
rng = np.random.default_rng(7)


def write(path, sound, rate, peak):
    """`sound` is one channel, or an array of shape (2, samples) for stereo."""
    sound = sound / np.max(np.abs(sound)) * peak
    data = np.atleast_2d(sound).T
    with wave.open(path, 'wb') as w:
        w.setnchannels(data.shape[1])
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes((data * 32767).astype('<i2').tobytes())
    print(os.path.basename(path), round(data.shape[0] / rate, 2), 'seconds')


def note(semitones_from_a4):
    return 440.0 * 2 ** (semitones_from_a4 / 12)


def band(sound, rate, low, high):
    """Keeps the frequencies from `low` to `high`, with soft edges."""
    f = np.fft.rfftfreq(sound.shape[-1], 1 / rate)
    keep = 1 / (1 + (f / high) ** 6)
    if low > 0:
        keep = keep * (1 - 1 / (1 + (f / low) ** 6))
    return np.fft.irfft(np.fft.rfft(sound) * keep, sound.shape[-1])


def fade(sound, rate, attack, release):
    n = sound.shape[-1]
    t = np.arange(n) / rate
    rise = np.clip(t / attack, 0, 1)
    fall = np.clip((n / rate - t) / release, 0, 1)
    return sound * np.sin(rise * np.pi / 2) ** 2 * np.sin(fall * np.pi / 2) ** 2


def echo_tail(rate, seconds, high):
    """Noise that dies away. Convolving a sound with it adds reverb."""
    n = int(rate * seconds)
    t = np.arange(n) / rate
    tail = band(rng.normal(size=n), rate, 120, high) * np.exp(-t * 6.0 / seconds)
    tail *= np.clip(t / 0.015, 0, 1)
    return tail / np.sqrt(np.sum(tail ** 2))


# ---------------------------------------------------------------- time shift

def shift_sound():
    """Clock ticks race and time is sucked backwards; then it lands in another
    time with a deep, soft hit and a shimmer of echoes."""
    rate = 44100
    n = int(rate * 1.5)
    t = np.arange(n) / rate
    hit = 0.26
    out = np.zeros(n)

    # Ticks, faster and faster.
    for i, at in enumerate((0.0, 0.085, 0.15, 0.197, 0.23)):
        s = t - at
        tick = np.sin(TAU * (1500 if i % 2 == 0 else 1150) * s) * np.exp(-s * 190)
        out += np.where(s >= 0, tick, 0) * (0.3 + 0.07 * i)

    # A reversed swell: it grows, then stops dead at the hit.
    u = np.clip(t / hit, 0, 1)
    swell = band(rng.normal(size=n), rate, 250, 2200)
    swell /= np.max(np.abs(swell))
    rising = np.sin(TAU * np.cumsum(140 + 420 * u ** 2) / rate)
    stop = np.clip((hit + 0.02 - t) / 0.02, 0, 1)
    out += (0.55 * swell + 0.3 * rising) * u ** 2.5 * stop

    # The hit: a deep note that falls.
    s = np.clip(t - hit, 0, None)
    on = np.clip((t - hit) / 0.008, 0, 1)
    fall = np.sin(TAU * np.cumsum(55 + 75 * np.exp(-s * 14)) / rate)
    out += 0.95 * fall * on * np.exp(-s * 5.0)

    # The shimmer: soft bells, each repeated as two quieter echoes.
    for k, semitones in enumerate((0, 7, 12)):
        f = note(semitones)
        for repeat in range(3):
            s = t - (hit + 0.03 * k + 0.19 * repeat)
            bell = np.sin(TAU * f * s) + 0.25 * np.sin(TAU * f * 2.01 * s)
            attack = np.clip(s / 0.012, 0, 1)
            out += np.where(s >= 0, bell * attack * np.exp(-np.clip(s, 0, None) * 6.5), 0) * 0.15 * 0.5 ** repeat

    wet = np.convolve(out, echo_tail(rate, 0.8, 3000))[:n]
    out = band(out + 0.22 * wet, rate, 30, 5000)
    return fade(out, rate, 0.002, 0.4), rate


# -------------------------------------------------------------- voice signal

def radio_sound():
    """A slow, deep heartbeat under a thin, glassy tone that flickers, as if
    someone is alive on the other end."""
    rate = 44100
    n = int(rate * 3.0)
    t = np.arange(n) / rate
    out = np.zeros(n)
    for at, level in ((0.05, 1.0), (0.36, 0.65), (1.35, 0.9), (1.66, 0.55)):
        s = np.clip(t - at, 0, None)
        beat = np.sin(TAU * (58 * s + 1.3 * (1 - np.exp(-s * 28))))
        out += 0.75 * level * beat * np.clip(s / 0.01, 0, 1) * np.exp(-s * 10) * (t >= at)

    glass = np.sin(TAU * note(7) * t) + 0.7 * np.sin(TAU * (note(7) + 1.6) * t) + 0.5 * np.sin(TAU * note(0) * t)
    shape = np.sin(np.pi * np.clip(t / 3.0, 0, 1)) ** 2
    for at in (1.02, 1.16, 2.1):
        shape = shape * (1 - 0.85 * np.exp(-((t - at) / 0.03) ** 2))
    out += 0.085 * glass * shape

    out += 0.45 * np.convolve(out, echo_tail(rate, 1.6, 2000))[:n]
    return fade(band(out, rate, 40, 2000), rate, 0.01, 0.9), rate


# ------------------------------------------------------ doors, pages, crates

def door_sound():
    """A sliding door: a soft breath of air, then it settles gently."""
    rate = 44100
    n = int(rate * 0.75)
    t = np.arange(n) / rate
    air = band(rng.normal(size=n), rate, 140, 750)
    air /= np.max(np.abs(air))
    out = 0.5 * air * np.exp(-((t - 0.2) / 0.11) ** 2)
    out += 0.18 * np.sin(TAU * np.cumsum(95 + 30 * t) / rate) * np.exp(-((t - 0.2) / 0.13) ** 2)
    s = np.clip(t - 0.36, 0, None)
    out += 0.55 * np.sin(TAU * (62 * s + 1.2 * (1 - np.exp(-s * 25)))) * np.clip(s / 0.015, 0, 1) * np.exp(-s * 13)
    return fade(band(out, rate, 35, 1100), rate, 0.03, 0.2), rate


def page_sound():
    """A soft tap, like a fingertip on glass."""
    rate = 44100
    n = int(rate * 0.12)
    t = np.arange(n) / rate
    out = np.sin(TAU * 620 * t) * np.exp(-t * 55) + 0.35 * np.sin(TAU * 1240 * t) * np.exp(-t * 95)
    tap = band(rng.normal(size=n), rate, 300, 1800)
    out += 0.25 * tap / np.max(np.abs(tap)) * np.exp(-t * 160)
    return fade(band(out, rate, 150, 2500), rate, 0.003, 0.04), rate


def keypad_sound():
    """Typing a code: six soft keys, no two quite the same, then a deeper Enter.
    It ends just before the 1.4 seconds that entering the code takes."""
    rate = 44100
    n = int(rate * 1.36)
    t = np.arange(n) / rate
    out = np.zeros(n)

    def knock(at, pitch, loud):
        s = np.clip(t - at, 0, None)
        on = np.clip((t - at) / 0.0015, 0, 1)
        click = band(rng.normal(size=n), rate, 700, 3200)
        click /= np.max(np.abs(click))
        body = np.sin(TAU * pitch * s) * np.exp(-s * 85)
        return loud * on * (body + 0.55 * click * np.exp(-s * 230))

    for at in (0.03, 0.20, 0.34, 0.53, 0.67, 0.83):
        pitch = 330 * rng.uniform(0.88, 1.14)
        out += knock(at, pitch, rng.uniform(0.7, 0.9))
        out += knock(at + rng.uniform(0.055, 0.07), pitch * 1.35, 0.22)  # the key coming back up
    out += knock(1.08, 205, 1.0)
    out += knock(1.17, 290, 0.28)
    return fade(band(out, rate, 110, 3600), rate, 0.003, 0.08), rate


def push_sound():
    """A heavy crate rubbing across the floor. It catches and slips many times
    a second, which is what makes it sound like rubbing and not like wind."""
    rate = 44100
    n = int(rate * 0.5)
    t = np.arange(n) / rate

    grip = np.zeros(n)
    at = 0.0
    while at < 0.5:
        s = t - at
        grip += np.where(s >= 0, np.clip(s / 0.003, 0, 1) * np.exp(-np.clip(s, 0, None) * 75), 0) * rng.uniform(0.5, 1.0)
        at += rng.uniform(0.014, 0.030)

    scrape = band(rng.normal(size=n), rate, 180, 1000)
    scrape /= np.max(np.abs(scrape))
    rumble = band(rng.normal(size=n), rate, 50, 170)
    rumble /= np.max(np.abs(rumble))
    # Strongest while the crate is moving, then it settles.
    move = np.clip(t / 0.03, 0, 1) * (1 / (1 + np.exp((t - 0.27) / 0.035)))
    out = (0.75 * scrape * (0.25 + grip) + 0.55 * rumble) * move
    s = np.clip(t - 0.27, 0, None)
    out += 0.3 * np.sin(TAU * 75 * s) * np.clip(s / 0.01, 0, 1) * np.exp(-s * 24)
    return fade(band(out, rate, 45, 1500), rate, 0.01, 0.12), rate


# --------------------------------------------------------------------- music

RATE = 22050
BEAT = 60 / 72
BARS = 24
BAR = 4 * BEAT
TOTAL = int(round(BARS * BAR * RATE))

# The bass note, then the chord, in semitones from A4. One line per bar. The
# eight bars repeat.
CHORDS = [
    (-24, (-12, -9, -5, 2)),    # Am9
    (-24, (-12, -9, -5, 2)),
    (-28, (-16, -12, -9, -5)),  # Fmaj7
    (-28, (-16, -12, -9, -5)),
    (-33, (-9, -5, -2, 5)),     # C add9
    (-33, (-9, -5, -2, 5)),
    (-29, (-17, -14, -10, -7)), # Em7
    (-29, (-17, -14, -10, -7)),
]

# The "promise" tune: (beat, length in beats, semitones from A4).
TUNE = [
    (0, 1.5, 7), (1.5, 0.5, 3), (2, 3, 2), (6, 1, 0), (7, 1, 2),
    (8, 1.5, 3), (9.5, 0.5, 2), (10, 4, 0),
    (16, 1.5, 7), (17.5, 0.5, 3), (18, 3, 2), (22, 1, 3), (23, 1, 5),
    (24, 2, 7), (26, 1, 5), (27, 5, 2),
]


class Track:
    """A stereo track that wraps round: whatever rings on past the end is
    added to the start, so the music loops with no gap or click."""

    def __init__(self):
        self.data = np.zeros((2, TOTAL))

    def add(self, seconds, sound, pan=0.0, level=1.0):
        where = (int(round(seconds * RATE)) + np.arange(len(sound))) % TOTAL
        angle = (pan + 1) * np.pi / 4
        self.data[0, where] += sound * level * np.cos(angle)
        self.data[1, where] += sound * level * np.sin(angle)


def times(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def pad_note(f, seconds):
    t = times(seconds)
    sound = np.zeros_like(t)
    for detune in (0.9965, 1.0, 1.0035):
        for h, a in ((1, 1.0), (2, 0.32), (3, 0.14), (4, 0.05)):
            sound += a * np.sin(TAU * f * detune * h * t + rng.uniform(0, TAU))
    return fade(sound, RATE, 1.8, 2.2)


def bell_note(f, seconds):
    t = times(seconds)
    sound = np.sin(TAU * f * t + 0.8 * np.exp(-t * 5) * np.sin(TAU * f * 2 * t))
    return fade(sound * np.exp(-t * 2.0), RATE, 0.012, 0.3)


def pluck_note(f):
    t = times(0.5)
    sound = np.sin(TAU * f * t) + 0.3 * np.sin(TAU * f * 2 * t)
    return fade(sound * np.exp(-t * 9), RATE, 0.008, 0.1)


def bass_note(f, seconds):
    t = times(seconds)
    sound = np.sin(TAU * f * t) + 0.35 * np.sin(TAU * f * 2 * t) + 0.12 * np.sin(TAU * f * 3 * t)
    return fade(sound * np.exp(-t * 0.5), RATE, 0.05, 0.4)


def heartbeat():
    t = times(0.4)
    sound = np.sin(TAU * np.cumsum(46 + 55 * np.exp(-t * 28)) / RATE)
    return fade(sound * np.exp(-t * 11), RATE, 0.006, 0.1)


def music():
    """80 seconds in three parts of eight bars: calm, then a pulse like a
    working machine, then the tune over a slow heartbeat."""
    pads, rhythm, tune = Track(), Track(), Track()
    beat = heartbeat()

    for bar in range(BARS):
        part = bar // 8
        start = bar * BAR
        root, chord = CHORDS[bar % 8]

        if bar % 2 == 0:
            for i, n in enumerate(chord):
                pads.add(start - 0.6, pad_note(note(n), BAR * 2 + 2.0), pan=-0.6 + 0.4 * i, level=0.024)
            rhythm.add(start, bass_note(note(root), BAR * 2), level=0.20 if part else 0.13)

        # The pulse fades in through the second part, and out at the end.
        if part >= 1:
            strength = min(1.0, (bar - 7) / 4) * (min(1.0, (BARS - bar) / 3))
            steps = (0, 2, 1, 3, 2, 1, 3, 2)
            for i, step in enumerate(steps):
                accent = 1.0 if i % 4 == 0 else 0.65
                rhythm.add(start + i * BEAT / 2, pluck_note(note(chord[step] + 12)),
                           pan=0.45 if i % 2 else -0.45, level=0.11 * strength * accent)

        if part == 2 or bar >= 12:
            soft = 0.7 if part < 2 or bar >= BARS - 2 else 1.0
            rhythm.add(start, beat, level=0.50 * soft)
            rhythm.add(start + 0.32, beat, level=0.28 * soft)

    # The whole tune in the last part; only its first notes, far away, in the first.
    for at, length, n in TUNE:
        tune.add(16 * BAR + at * BEAT, bell_note(note(n), length * BEAT + 1.6), pan=0.1, level=0.21)
        if at < 6:
            tune.add(4 * BAR + at * BEAT, bell_note(note(n), length * BEAT + 1.6), pan=-0.3, level=0.10)

    # Echoes three quarters of a beat apart, swapping sides.
    for k in range(1, 4):
        source = tune.data if k % 2 == 0 else tune.data[::-1]
        pads.data += np.roll(source, int(k * 0.75 * BEAT * RATE), axis=1) * 0.42 ** k

    # Reverb, joined end to end like everything else.
    dry = pads.data + rhythm.data + tune.data
    send = pads.data + 0.25 * rhythm.data + 0.8 * tune.data
    wet = np.zeros_like(dry)
    for side in range(2):
        tail = np.zeros(TOTAL)
        impulse = echo_tail(RATE, 3.2, 3200)
        tail[:len(impulse)] = impulse
        wet[side] = np.fft.irfft(np.fft.rfft(send[side]) * np.fft.rfft(tail), TOTAL)

    return band(dry + 0.45 * wet, RATE, 32, 5500), RATE


# How each is made, and how loud its loudest moment is (1 is the most).
SOUNDS = {
    'shift': (shift_sound, 0.8),
    'radio': (radio_sound, 0.8),
    'door': (door_sound, 0.5),
    'page': (page_sound, 0.35),
    'push': (push_sound, 0.6),
    'keypad': (keypad_sound, 0.5),
    'music': (music, 0.8),
}


def main(out_dir, names):
    global rng
    unknown = [name for name in names if name not in SOUNDS]
    if unknown:
        sys.exit('No such sound: ' + ', '.join(unknown))
    os.makedirs(out_dir, exist_ok=True)
    for name in names or SOUNDS:
        # Each starts from the same point, so it does not depend on the others.
        rng = np.random.default_rng(7)
        make, peak = SOUNDS[name]
        sound, rate = make()
        write(os.path.join(out_dir, name + '.wav'), sound, rate, peak)


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2:])
