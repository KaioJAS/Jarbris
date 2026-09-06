#!/usr/bin/env python3
"""Gera os SFX + a trilha do Jarbris por síntese (sem amostra de terceiros).

Ondas quadradas/triangulares/senoidais com envelope, mesma categoria que
Bfxr/sfxr (contexto §2 já permite "SFX gerados"). Roda 1x, grava direto em
assets/sfx/*.wav e assets/music/theme.wav — não faz parte do build, é uma
ferramenta de autoria (como o fmt do Makefile).

Uso: python3 tools/gen_audio.py
"""
import math
import struct
import wave

SR = 44100


def _env(n, attack, release):
    """Envelope linear simples: sobe em `attack` amostras, desce nas últimas
    `release`, plano no meio. Evita o clique de começar/parar uma onda no
    meio do ciclo."""
    out = [1.0] * n
    a = min(attack, n // 2)
    r = min(release, n // 2)
    for i in range(a):
        out[i] = i / a
    for i in range(r):
        out[n - 1 - i] = i / r
    return out


def square(freq, dur, vol=0.5, duty=0.5):
    n = int(SR * dur)
    period = SR / freq
    env = _env(n, int(SR * 0.003), int(SR * 0.01))
    return [vol * env[i] * (1.0 if (i % period) < period * duty else -1.0) for i in range(n)]


def triangle(freq, dur, vol=0.5):
    n = int(SR * dur)
    period = SR / freq
    env = _env(n, int(SR * 0.003), int(SR * 0.015))
    out = []
    for i in range(n):
        phase = (i % period) / period
        t = 4 * abs(phase - 0.5) - 1  # -1..1..-1 triangular
        out.append(vol * env[i] * t)
    return out


def sine(freq, dur, vol=0.5):
    n = int(SR * dur)
    env = _env(n, int(SR * 0.003), int(SR * 0.02))
    return [vol * env[i] * math.sin(2 * math.pi * freq * i / SR) for i in range(n)]


def sweep(f0, f1, dur, vol=0.5, wave_fn="triangle"):
    n = int(SR * dur)
    env = _env(n, int(SR * 0.003), int(SR * 0.02))
    out = []
    phase = 0.0
    for i in range(n):
        f = f0 + (f1 - f0) * (i / n)
        phase += f / SR
        p = phase % 1.0
        t = 4 * abs(p - 0.5) - 1 if wave_fn == "triangle" else math.sin(2 * math.pi * phase)
        out.append(vol * env[i] * t)
    return out


def concat(*segments):
    out = []
    for s in segments:
        out.extend(s)
    return out


def silence(dur):
    return [0.0] * int(SR * dur)


def mix(*tracks):
    n = max(len(t) for t in tracks)
    out = [0.0] * n
    for t in tracks:
        for i, v in enumerate(t):
            out[i] += v
    peak = max((abs(v) for v in out), default=1.0) or 1.0
    if peak > 1.0:
        out = [v / peak for v in out]
    return out


def write_wav(path, samples):
    with wave.open(path, "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(SR)
        frames = b"".join(struct.pack("<h", max(-32767, min(32767, int(v * 32767)))) for v in samples)
        f.writeframes(frames)


def gen_sfx():
    write_wav("assets/sfx/move.wav", square(320, 0.03, vol=0.35))
    write_wav("assets/sfx/rotate.wav", sweep(500, 720, 0.05, vol=0.35, wave_fn="triangle"))
    write_wav(
        "assets/sfx/lock.wav",
        concat(triangle(140, 0.05, vol=0.5), triangle(90, 0.05, vol=0.35)),
    )
    write_wav("assets/sfx/line_clear.wav", sweep(300, 900, 0.15, vol=0.4, wave_fn="triangle"))
    write_wav(
        "assets/sfx/quad.wav",
        concat(
            square(523, 0.07, vol=0.35),  # C5
            square(659, 0.07, vol=0.35),  # E5
            square(784, 0.07, vol=0.35),  # G5
            square(1047, 0.12, vol=0.4),  # C6
        ),
    )
    write_wav("assets/sfx/hold.wav", sine(440, 0.06, vol=0.3))
    write_wav(
        "assets/sfx/level_up.wav",
        concat(
            triangle(523, 0.08, vol=0.35),
            triangle(587, 0.08, vol=0.35),
            triangle(659, 0.08, vol=0.35),
            triangle(784, 0.16, vol=0.4),
        ),
    )
    write_wav(
        "assets/sfx/game_over.wav",
        sweep(420, 100, 0.5, vol=0.4, wave_fn="triangle"),
    )


NOTE = {
    "C4": 261.63, "D4": 293.66, "E4": 329.63, "G4": 392.00, "A4": 440.00,
    "C5": 523.25, "D5": 587.33, "E5": 659.25, "G5": 783.99, "A5": 880.00,
}


def gen_music():
    """Loop curto, pentatônica maior (C-D-E-G-A), lead em onda quadrada +
    baixo em triângulo uma oitava abaixo — de propósito bem diferente de
    Korobeiniki (que é menor, europeia, com o riff descendente clássico).
    8 compassos, ~100bpm, looping sem costura audível."""
    beat = 60.0 / 100.0  # 0.6s por batida
    lead_pattern = ["C5", "E5", "G5", "E5", "D5", "G4", "A4", "C5",
                     "A4", "C5", "D5", "C5", "G4", "E4", "G4", "C5"]
    lead = concat(*sum(([square(NOTE[n], beat * 0.9, vol=0.22), silence(beat * 0.1)]
                        for n in lead_pattern), []))

    bass_pattern = ["C4", "C4", "G4", "G4", "A4", "A4", "G4", "G4"]
    bass_beat = beat * 2
    bass = concat(*sum(([triangle(NOTE[n] / 2, bass_beat * 0.85, vol=0.18), silence(bass_beat * 0.15)]
                        for n in bass_pattern), []))

    n = min(len(lead), len(bass))
    track = mix(lead[:n], bass[:n])
    write_wav("assets/music/theme.wav", track)


if __name__ == "__main__":
    gen_sfx()
    gen_music()
    print("assets/sfx/*.wav e assets/music/theme.wav gerados.")
