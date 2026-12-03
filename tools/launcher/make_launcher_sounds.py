#!/usr/bin/env python3
"""Writes the launcher's sounds to <outdir>: a calm ambient music loop and the menu effects, in the style of the
Xbox 360 dashboard (soft glassy blips and chimes, airy swells). Every sound is synthesized here, nothing is sampled,
so the output is the same on every run (fixed seed).

usage: make_launcher_sounds.py <outdir>      (e.g. data/launcher/sounds)
"""
import os, sys, wave
import numpy as np

SR = 48000
rng = np.random.default_rng(360)


def t_axis(sec):
    return np.arange(int(sec * SR)) / SR


def hz(midi):
    return 440.0 * 2 ** ((midi - 69) / 12)


def env_ad(n, attack, decay_tau):
    """Exponential decay after a short linear attack (seconds)."""
    t = np.arange(n) / SR
    a = np.clip(t / max(attack, 1e-4), 0, 1)
    return a * np.exp(-np.maximum(t - attack, 0) / decay_tau)


def bell(freq, sec, decay=0.35, bright=1.0, attack=0.002):
    """A glassy FM bell: a sine whose index falls with the note, plus a quiet octave partial."""
    t = t_axis(sec)
    idx = bright * 1.6 * np.exp(-t / (decay * 0.35))
    mod = np.sin(2 * np.pi * freq * 3.5 * t)
    s = np.sin(2 * np.pi * freq * t + idx * mod) + 0.25 * np.sin(2 * np.pi * freq * 2.0 * t)
    return s * env_ad(len(t), attack, decay)


def lowpass(x, cutoff):
    """One-pole low-pass, run forward on each channel."""
    a = np.exp(-2 * np.pi * cutoff / SR)
    y = np.empty_like(x)
    acc = 0.0
    for i in range(len(x)):
        acc = (1 - a) * x[i] + a * acc
        y[i] = acc
    return y


def noise_swell(sec, lo, hi, peak=0.4):
    """Filtered noise rising and falling: the 'air' under a menu opening."""
    n = int(sec * SR)
    white = rng.standard_normal(n)
    # band-pass by the difference of two low-passes (vectorized via cumulative filtering in blocks)
    band = lowpass(white, hi) - lowpass(white, lo)
    t = np.arange(n) / n
    shape = np.where(t < peak, (t / peak) ** 2, ((1 - t) / (1 - peak)) ** 3)
    return band * shape


def place(dst, src, at):
    i = int(at * SR)
    m = min(len(src), len(dst) - i)
    if m > 0:
        dst[i:i + m] += src[:m]


def stereo(mono, width=0.0, delay_ms=0.0):
    """Mono to stereo with a small inter-channel delay for width."""
    d = int(delay_ms * SR / 1000)
    left = mono.copy()
    right = np.concatenate([np.zeros(d), mono[:len(mono) - d]]) if d else mono.copy()
    return np.stack([left * (1 - width * 0.5), right * (1 - width * 0.5) + left * width * 0.5], 1)


def reverb(st, mix=0.25, time=1.2, loop=False):
    """A small Schroeder-ish reverb (parallel feedback delays). With loop=True the tail wraps round, so a looping
    sound has no seam: run twice and keep the second pass."""
    out = np.zeros_like(st)
    delays = [0.0297, 0.0371, 0.0411, 0.0437]
    for ch in range(2):
        x = st[:, ch]
        wet = np.zeros(len(x))
        for k, dl in enumerate(delays):
            d = int((dl + 0.0023 * ch * (k + 1)) * SR)
            g = 10 ** (-3 * dl / time)
            buf = np.zeros(len(x))
            passes = 2 if loop else 1
            for _ in range(passes):
                for start in range(0, len(x), d):
                    end = min(start + d, len(x))
                    prev = buf[start - d:end - d] if start >= d else (buf[len(x) - d + start:len(x) - d + end] if loop else 0)
                    buf[start:end] = x[start:end] + g * prev
            wet += buf
        wet = lowpass(wet / len(delays), 5000)
        out[:, ch] = x * (1 - mix) + wet * mix
    return out


def save(path, st, gain_db=-1.0):
    st = np.asarray(st, dtype=np.float64)
    if st.ndim == 1:
        st = stereo(st)
    peak = np.max(np.abs(st)) or 1
    st = st / peak * 10 ** (gain_db / 20)
    pcm = (np.clip(st, -1, 1) * 32767).astype('<i2')
    with wave.open(path, 'wb') as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(pcm.tobytes())
    print('%-14s %5.2f s' % (os.path.basename(path), len(st) / SR))


def fade_tail(x, sec=0.02):
    n = min(int(sec * SR), len(x))
    x[-n:] *= np.linspace(1, 0, n)[:, None] if x.ndim == 2 else np.linspace(1, 0, n)
    return x


# --- effects --------------------------------------------------------------------------------------------------

def sfx_move():
    """Moving between cards: a short, soft glassy tick."""
    s = bell(hz(88), 0.12, decay=0.035, bright=0.5) * 0.8 + bell(hz(100), 0.12, decay=0.02, bright=0.3) * 0.25
    return fade_tail(reverb(stereo(s, 0.3, 4), 0.18, 0.5))


def sfx_select():
    """A: two quick rising glass notes."""
    out = np.zeros(int(0.7 * SR))
    place(out, bell(hz(81), 0.6, 0.18, 0.9), 0.0)
    place(out, bell(hz(88), 0.6, 0.25, 0.9), 0.055)
    place(out, noise_swell(0.12, 2500, 9000, 0.15) * 0.15, 0.0)
    return fade_tail(reverb(stereo(out, 0.4, 6), 0.25, 0.9))


def sfx_back():
    """B: the same glass, falling and softer."""
    out = np.zeros(int(0.6 * SR))
    place(out, bell(hz(83), 0.5, 0.12, 0.6) * 0.8, 0.0)
    place(out, bell(hz(76), 0.5, 0.2, 0.6) * 0.8, 0.06)
    return fade_tail(reverb(stereo(out, 0.4, 6), 0.25, 0.8))


def sfx_open():
    """A panel opening (settings, sign-in): an airy swell that lands on a soft chord."""
    out = np.zeros(int(1.1 * SR))
    place(out, noise_swell(0.45, 600, 6000, 0.75) * 0.5, 0.0)
    for k, m in enumerate((76, 83, 88)):
        place(out, bell(hz(m), 0.8, 0.35, 0.5, attack=0.01) * 0.45, 0.30 + 0.025 * k)
    return fade_tail(reverb(stereo(out, 0.6, 9), 0.35, 1.3))


def sfx_launch():
    """Starting a game: a rising arpeggio over a big swell."""
    out = np.zeros(int(1.8 * SR))
    place(out, noise_swell(0.8, 400, 7000, 0.85) * 0.6, 0.0)
    for k, m in enumerate((72, 76, 79, 84, 88, 91)):
        place(out, bell(hz(m), 1.2, 0.45, 0.8) * (0.4 + 0.06 * k), 0.10 + 0.07 * k)
    t = t_axis(1.4)
    pad = sum(np.sin(2 * np.pi * hz(m) * t) for m in (60, 67, 72)) * env_ad(len(t), 0.5, 0.5) * 0.25
    place(out, pad, 0.25)
    return fade_tail(reverb(stereo(out, 0.6, 10), 0.4, 1.6))


def sfx_denied():
    """A locked card ("em breve") or an error: two low, round bloops."""
    out = np.zeros(int(0.5 * SR))
    for k in range(2):
        t = t_axis(0.16)
        f = hz(57) * (1 - 0.12 * t / 0.16)
        s = np.sin(2 * np.pi * np.cumsum(f) / SR) * env_ad(len(t), 0.004, 0.05)
        place(out, s, 0.13 * k)
    return fade_tail(reverb(stereo(out, 0.2, 3), 0.2, 0.6))


def sfx_tick():
    """Each second of the countdown to the next game."""
    s = bell(hz(84), 0.25, decay=0.06, bright=0.4) * 0.7
    return fade_tail(reverb(stereo(s, 0.3, 4), 0.2, 0.6))


# --- music ----------------------------------------------------------------------------------------------------

def pad_voice(freq, n, phase_seed):
    """A soft pad note: a few detuned sines with gentle harmonics and slow vibrato."""
    t = np.arange(n) / SR
    s = np.zeros(n)
    for det in (-0.06, 0.0, 0.07):
        f = freq * 2 ** (det / 12)
        vib = 0.0015 * np.sin(2 * np.pi * 0.2 * t + phase_seed)
        ph = 2 * np.pi * f * t * (1 + vib)
        s += np.sin(ph) + 0.22 * np.sin(2 * ph) + 0.08 * np.sin(3 * ph)
    return s / 3


def music():
    """A calm ambient loop: four slow chords (Cmaj9, Am9, Fmaj9, Gsus2/6) twice, pads crossfading into each other,
    a soft sub bass, and a sparse bell melody on the pentatonic scale. Everything that rings past the end wraps
    to the start, so it loops without a seam."""
    bars = [  # (bass, chord tones)
        (36, (60, 64, 67, 71, 74)),
        (45, (57, 60, 64, 67, 71)),
        (41, (57, 60, 65, 69, 72)),
        (43, (55, 59, 62, 64, 69)),
    ]
    bar_sec = 6.0
    order = bars * 2
    total = int(len(order) * bar_sec * SR)
    L = np.zeros(total)
    R = np.zeros(total)

    def add_wrapped(buf, sig, at_sample):
        idx = (np.arange(len(sig)) + at_sample) % total
        np.add.at(buf, idx, sig)

    # pads: each chord fades in over 2.5 s and out over 3.5 s past its bar, so neighbours overlap
    note_len = int((bar_sec + 3.5) * SR)
    t = np.arange(note_len) / SR
    shape = np.clip(t / 2.5, 0, 1) ** 1.5 * np.clip((bar_sec + 3.5 - t) / 3.5, 0, 1) ** 1.5
    for b, (bass, chord) in enumerate(order):
        start = int(b * bar_sec * SR)
        for k, m in enumerate(chord):
            v = pad_voice(hz(m), note_len, b * 1.7 + k) * shape * 0.16
            pan = 0.5 + 0.35 * np.sin(k * 1.9 + b)
            add_wrapped(L, v * (1 - pan) * 2 ** 0.5, start)
            add_wrapped(R, v * pan * 2 ** 0.5, start)
        sub = np.sin(2 * np.pi * hz(bass) * t) * shape * 0.28
        add_wrapped(L, sub, start)
        add_wrapped(R, sub, start)

    # bells: a few notes per bar from the chord's pentatonic, never busy
    penta = [72, 74, 76, 79, 81, 84, 86, 88]
    beat = bar_sec / 8
    for b, (bass, chord) in enumerate(order):
        pcs = {c % 12 for c in chord}
        allowed = [m for m in penta if m % 12 in pcs] or penta
        steps = sorted(rng.choice(8, size=rng.integers(2, 4), replace=False))
        for s in steps:
            m = int(rng.choice(allowed))
            sig = bell(hz(m), 3.0, decay=0.9, bright=0.35, attack=0.004) * 0.11
            at = int((b * bar_sec + s * beat) * SR)
            pan = rng.uniform(0.25, 0.75)
            add_wrapped(L, sig * (1 - pan) * 2 ** 0.5, at)
            add_wrapped(R, sig * pan * 2 ** 0.5, at)

    st = np.stack([L, R], 1)
    # reverb over three copies, keeping the middle one: its tail and its start are the loop's own
    st = reverb(np.tile(st, (3, 1)), 0.35, 2.5)[total:2 * total]
    # very slow breathing of the level
    tt = np.arange(total) / total
    st *= (0.9 + 0.1 * np.sin(2 * np.pi * 2 * tt))[:, None]
    return st


if __name__ == '__main__':
    out = sys.argv[1] if len(sys.argv) > 1 else 'data/launcher/sounds'
    os.makedirs(out, exist_ok=True)
    save(os.path.join(out, 'move.wav'), sfx_move(), -6)
    save(os.path.join(out, 'select.wav'), sfx_select(), -3)
    save(os.path.join(out, 'back.wav'), sfx_back(), -4)
    save(os.path.join(out, 'open.wav'), sfx_open(), -3)
    save(os.path.join(out, 'launch.wav'), sfx_launch(), -2)
    save(os.path.join(out, 'denied.wav'), sfx_denied(), -4)
    save(os.path.join(out, 'tick.wav'), sfx_tick(), -6)
    save(os.path.join(out, 'music.wav'), music(), -3)
