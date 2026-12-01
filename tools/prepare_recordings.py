"""Turns the recordings into sounds the game can play.

    python tools/prepare_recordings.py            all of them
    python tools/prepare_recordings.py door page  only these (by game name)

Reads   assets/audio/recorded_audio/*.m4a   (never changed)
Writes  assets/audio/recorded_audio/ready/*.wav

Godot cannot play .m4a, so each one is decoded, trimmed, faded at both ends and
set to about the same loudness, as the ear hears it, as the sound it stands in
for. That way neither wins just by being louder. Needs numpy and OpenCV, and
only works on Windows, because it uses the decoder built into Windows.
"""
import os
import sys
import wave

import cv2
import numpy as np

AUDIO = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets', 'audio')
SOURCE = os.path.join(AUDIO, 'recorded_audio')
OUT = os.path.join(SOURCE, 'ready')

# game name: (recording, longest it may be in seconds, loudness)
# The loudness is a game sound to match, or a level in dB for new sounds.
SOUNDS = {
    'deny': ('deny', 0.6, 'deny'),
    'door': ('sliding door', 1.8, 'door'),
    'page': ('page', 0.7, 'page'),
    'pickup': ('pickup', 0.6, 'pickup'),
    'push_metal': ('push_metal', 0.8, 'push'),
    'push_wood': ('push_wood', 0.8, 'push'),
    'solve': ('solve', 3.2, 'solve'),
    'switch': ('switch', 0.45, -22.0),
    'keypad': ('keypad', 1.4, -24.0),
    'insert': ('insert', 0.8, -22.0),
    'unlock': ('unlock', 1.0, -22.0),
}
STEP_LOUDNESS = -30.0  # heard all the time, so quiet
HUM_LOUDNESS = -20.0   # SoundBoard then plays it 32 dB lower
HUM_JOIN = 2.0         # seconds over which the end blends into the start
MOST_LIMITING = 2.0    # how far past full volume a peak may be pushed, then softened
MUSICAL = ['solve']    # held notes, which softening would distort
PEAK = 0.89


def decode(path):
    """Returns (mono samples, rate)."""
    cap = cv2.VideoCapture()
    if not cap.open(path, cv2.CAP_MSMF, [cv2.CAP_PROP_AUDIO_STREAM, 0, cv2.CAP_PROP_VIDEO_STREAM, -1,
                                         cv2.CAP_PROP_AUDIO_DATA_DEPTH, cv2.CV_16S]):
        sys.exit('Could not read ' + path)
    base = int(cap.get(cv2.CAP_PROP_AUDIO_BASE_INDEX))
    channels = int(cap.get(cv2.CAP_PROP_AUDIO_TOTAL_CHANNELS))
    rate = int(cap.get(cv2.CAP_PROP_AUDIO_SAMPLES_PER_SECOND))
    parts = [[] for _ in range(channels)]
    while cap.grab():
        for c in range(channels):
            ok, frame = cap.retrieve(flag=base + c)
            if ok and frame is not None:
                parts[c].append(np.asarray(frame).reshape(-1).copy())
    x = np.mean([np.concatenate(p) for p in parts], axis=0) / 32768.0
    # Take out rumble too low to hear.
    spectrum = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1.0 / rate)
    return np.fft.irfft(spectrum * np.clip((f - 25.0) / 25.0, 0.0, 1.0), len(x)), rate


def read_wav(path):
    with wave.open(path) as w:
        x = np.frombuffer(w.readframes(w.getnframes()), '<i2') / 32768.0
        return x.reshape(-1, w.getnchannels()).mean(axis=1), w.getframerate()


def write_wav(name, x, rate):
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes((np.clip(x, -1, 1) * 32767).astype('<i2').tobytes())
    print(f'{name:11s} {len(x) / rate:5.2f}s  loudness {loudness(x, rate):6.1f}  peak {np.abs(x).max():.2f}')


def loudness(x, rate):
    """The loudest 50 ms in dB, A-weighted: what the ear hears less of counts less."""
    n = len(x) + rate // 10
    f = np.fft.rfftfreq(n, 1.0 / rate)
    f2 = f * f
    a = 1.2589 * (12194.0 ** 2 * f2 * f2) / ((f2 + 20.6 ** 2) * (f2 + 12194.0 ** 2)
        * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)))
    heard = np.fft.irfft(np.fft.rfft(x, n) * a, n)
    size = int(rate * 0.05)
    total = np.cumsum(np.concatenate([[0.0], heard ** 2]))
    return 10.0 * np.log10(((total[size:] - total[:-size]) / size).max() + 1e-12)


def level(x, rate, target, musical=False):
    """Sets the loudness, softening any peaks that would be too high."""
    gain = 10.0 ** ((target - loudness(x, rate)) / 20.0)
    gain = min(gain, (1.0 if musical else MOST_LIMITING) * PEAK / np.abs(x).max())
    y = x * gain
    if musical or np.abs(y).max() <= PEAK:
        return y
    knee = 0.6
    over = np.abs(y) > knee
    room = PEAK - knee
    y[over] = np.sign(y[over]) * (knee + room * np.tanh((np.abs(y[over]) - knee) / room))
    return y


def envelope(x, rate, seconds=0.01):
    n = max(1, int(rate * seconds))
    return np.sqrt(np.convolve(x ** 2, np.ones(n) / n, 'same') + 1e-14)


def trim(x, rate, longest):
    """Cuts the silence off both ends, and fades them so they cannot click."""
    env = envelope(x, rate)
    edge = int(rate * 0.1)  # skip the very ends, where the phone was touched
    noise = np.percentile(env[edge:-edge], 10)
    limit = min(max(noise * 3.0, env.max() * 0.03), env.max() * 0.3)
    loud = np.flatnonzero(env[edge:-edge] > limit) + edge
    start = max(0, loud[0] - int(rate * 0.005))
    end = min(len(x), loud[-1] + int(rate * 0.03), start + int(rate * longest))
    return fade(x[start:end].copy(), rate)


def fade(x, rate):
    fade_in = int(rate * 0.003)
    fade_out = min(len(x) // 3, int(rate * 0.25))
    x[:fade_in] *= np.linspace(0, 1, fade_in)
    x[-fade_out:] *= np.cos(np.linspace(0, np.pi / 2, fade_out)) ** 2
    return x


def steps(x, rate):
    """Splits one recording of walking into single steps."""
    env = envelope(x, rate, 0.02)
    edge = int(rate * 0.2)
    gap = int(rate * 0.4)  # steps are at least this far apart
    limit = env[edge:-edge].max() * 0.25
    found = []
    i = edge
    while i < len(x) - edge:
        if env[i] > limit:
            found.append(max(0, i - int(rate * 0.01)))
            i += gap
        else:
            i += 1
    return [fade(x[s:s + int(rate * 0.25)].copy(), rate) for s in found]


def main():
    wanted = sys.argv[1:]
    known = list(SOUNDS) + ['step', 'hum']
    for name in wanted:
        if name not in known:
            sys.exit('Unknown sound: ' + name + '. Choose from: ' + ' '.join(known))
    os.makedirs(OUT, exist_ok=True)

    for name, (recording, longest, target) in SOUNDS.items():
        if wanted and name not in wanted:
            continue
        if isinstance(target, str):
            target = loudness(*read_wav(os.path.join(AUDIO, target + '.wav')))
        x, rate = decode(os.path.join(SOURCE, recording + '.m4a'))
        write_wav(name, level(trim(x, rate, longest), rate, target, name in MUSICAL), rate)

    if not wanted or 'step' in wanted:
        x, rate = decode(os.path.join(SOURCE, 'footsteps.m4a'))
        for i, step in enumerate(steps(x, rate)):
            write_wav('step_%d' % (i + 1), level(step, rate, STEP_LOUDNESS), rate)

    if not wanted or 'hum' in wanted:
        x, rate = decode(os.path.join(SOURCE, 'hum.m4a'))
        x = x[rate // 2:-rate // 2]  # leave out the ends, where the phone was touched
        n = int(rate * HUM_JOIN)
        t = np.linspace(0, np.pi / 2, n)
        body = x[n:].copy()
        body[-n:] = body[-n:] * np.cos(t) + x[:n] * np.sin(t)
        write_wav('hum', level(body, rate, HUM_LOUDNESS), rate)


if __name__ == '__main__':
    main()
