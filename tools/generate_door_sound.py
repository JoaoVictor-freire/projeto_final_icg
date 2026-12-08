#!/usr/bin/env python3
"""Gera um efeito sonoro curto e sutil de porta rústica de madeira/dobradiça
em assets/sounds/porta.wav (PCM 16-bit mono, 44.1 kHz), compatível com o
AudioSystem (miniaudio) do projeto Fazenda 3D.
"""

from pathlib import Path
import math
import random
import struct
import wave

OUT_PATH = Path(__file__).resolve().parent.parent / "assets" / "sounds" / "porta.wav"
SAMPLE_RATE = 44100
DURATION = 0.44  # segundos


def generate_door_samples() -> list:
    rng = random.Random(2026)
    n_samples = int(SAMPLE_RATE * DURATION)
    raw = [0.0] * n_samples

    phase_creak = 0.0
    lp_noise = 0.0

    for i in range(n_samples):
        t = i / SAMPLE_RATE

        # Ruído branco suavizado por filtro passa-baixas (textura de atrito de madeira)
        white = rng.uniform(-1.0, 1.0)
        lp_noise = 0.88 * lp_noise + 0.12 * white

        # 1) Destrave inicial suave da tranqueta de madeira (0.00 s .. 0.07 s)
        latch = 0.0
        if t < 0.08:
            env = math.sin(math.pi * min(t / 0.006, 1.0) * 0.5) * math.exp(-t * 65.0)
            latch = env * (
                0.55 * math.sin(2.0 * math.pi * 155.0 * t)
                + 0.30 * math.sin(2.0 * math.pi * 310.0 * t)
                + 0.35 * lp_noise
            )

        # 2) Rangido curto e grave de dobradiça/madeira (0.04 s .. 0.34 s)
        creak = 0.0
        if 0.035 < t < 0.36:
            u = (t - 0.035) / (0.36 - 0.035)
            env = math.sin(math.pi * u) ** 1.4
            # Modulação stick-slip suave típica de madeira seca
            grain = 0.65 + 0.35 * math.sin(2.0 * math.pi * 26.0 * t)
            freq = 165.0 + 42.0 * math.sin(math.pi * u) - 18.0 * u
            phase_creak += 2.0 * math.pi * freq / SAMPLE_RATE
            creak = env * grain * (
                0.30 * math.sin(phase_creak)
                + 0.14 * math.sin(2.0 * phase_creak + 0.4)
                + 0.06 * math.sin(3.0 * phase_creak + 0.9)
                + 0.12 * lp_noise
            )

        # 3) Assentamento abafado de madeira no final (0.30 s .. 0.44 s)
        settle = 0.0
        if t > 0.29:
            dt = t - 0.29
            env = math.sin(math.pi * min(dt / 0.008, 1.0) * 0.5) * math.exp(-dt * 38.0)
            settle = env * (
                0.42 * math.sin(2.0 * math.pi * 98.0 * dt)
                + 0.20 * math.sin(2.0 * math.pi * 172.0 * dt)
                + 0.18 * lp_noise
            )

        sample = latch + creak + settle

        # Fade-in e fade-out curtos para evitar qualquer estalo nas extremidades
        if t < 0.004:
            sample *= t / 0.004
        if t > DURATION - 0.025:
            sample *= max(0.0, (DURATION - t) / 0.025)

        raw[i] = sample

    # Filtro passa-baixas suave adicional para manter o timbre quente e discreto
    filtered = [0.0] * n_samples
    acc = 0.0
    for i, x in enumerate(raw):
        acc = 0.65 * acc + 0.35 * x
        filtered[i] = acc

    peak = max(abs(x) for x in filtered) or 1.0
    target_peak = 0.38  # volume sutil e confortável em relação aos animais
    scale = (target_peak * 32767.0) / peak
    return [max(-32767, min(32767, int(round(x * scale)))) for x in filtered]


def main():
    OUT_PATH.parent.mkdir(parents=True, exist_ok=True)
    pcm = generate_door_samples()
    with wave.open(str(OUT_PATH), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(struct.pack(f"<{len(pcm)}h", *pcm))
    print(f"[{OUT_PATH.name}] {len(pcm)} amostras ({len(pcm)/SAMPLE_RATE:.2f} s), "
          f"PCM 16-bit mono {SAMPLE_RATE} Hz, pico={max(abs(x) for x in pcm)}/32767")


if __name__ == "__main__":
    main()
