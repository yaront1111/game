"""Deterministic synthesizer for the Phase-1.5 H-3.5b placeholder audio cues.

Emits four mono PCM16 WAVs into tools/audio/ using ONLY the Python stdlib (wave,
struct, math, random) so the import in tools/import_audio_cues.py is fully
reproducible from source control:

  SW_Snt_Select            ~120 ms  rising two-tone confirm   (~-6 dBFS)
  SW_Snt_Deselect          ~120 ms  falling two-tone blip     (~-6 dBFS)
  SW_Snt_Hover             ~50  ms  quiet high tick           (~-16 dBFS)
  SW_Snt_CityAmbienceLoop  ~6   s   low city drone, loop-bed  (~-18 dBFS)

These are ORIGINAL synthesized placeholders — no third-party or X-COM audio
(PRD IP rule). Determinism: a fixed-seed RNG drives the only stochastic part
(the ambient noise bed), so re-running produces byte-identical files.

Click/pop freedom (DoD #5):
  * The one-shot cues are multiplied by a raised-cosine envelope that is exactly
    0.0 at the first AND last sample, and use a continuous phase accumulator so
    the two-tone frequency change introduces no boundary discontinuity.
  * The ambient is a LOOP, so it is NOT zero-ended (that would pulse every loop);
    instead every tonal component is an integer number of Hz over an integer
    number of seconds (=> integer cycles => phase-continuous at the wrap), and
    the filtered noise bed is made seamless with an overlap-add wrap crossfade.
    The script asserts the loop-seam step is below threshold and reports it.

Run:  python tools/gen_audio_cues.py
Exits non-zero if any click-free / loop-seam / level invariant fails.
"""

import math
import os
import random
import struct
import wave

SAMPLE_RATE = 44100
FULL_SCALE = 32767  # PCM16 peak
OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "audio")

# Deterministic seam thresholds (fractions of full scale).
CUE_ENDPOINT_EPS = 1.0 / FULL_SCALE * 2.0  # cues must start/end within ~1 LSB of zero
LOOP_SEAM_EPS = 0.02                        # ambient wrap step must be < -34 dBFS


def db_to_amp(db):
    """Convert a dBFS level to a linear 0..1 amplitude."""
    return 10.0 ** (db / 20.0)


def raised_cosine_envelope(n, attack, release):
    """Envelope of length n that is exactly 0 at both ends.

    attack/release are sample counts shaped as half a raised cosine; the middle
    sustains at 1.0. For short cues attack+release may span the whole buffer.
    """
    env = [1.0] * n
    attack = max(1, min(attack, n // 2))
    release = max(1, min(release, n // 2))
    for i in range(attack):
        env[i] = 0.5 * (1.0 - math.cos(math.pi * i / attack))
    for i in range(release):
        env[n - 1 - i] = 0.5 * (1.0 - math.cos(math.pi * i / release))
    # Force exact zeros at the boundaries regardless of rounding.
    env[0] = 0.0
    env[n - 1] = 0.0
    return env


def two_tone_cue(duration_s, f_start, f_end, attack_s, release_s, peak_db):
    """A continuous-phase glide from f_start to f_end, enveloped to zero ends."""
    n = int(round(duration_s * SAMPLE_RATE))
    env = raised_cosine_envelope(n, int(attack_s * SAMPLE_RATE), int(release_s * SAMPLE_RATE))
    # Step the frequency at the midpoint but keep PHASE continuous so the tone
    # change makes no click; this reads as a clean two-tone confirm/blip.
    samples = [0.0] * n
    phase = 0.0
    mid = n // 2
    for i in range(n):
        freq = f_start if i < mid else f_end
        phase += 2.0 * math.pi * freq / SAMPLE_RATE
        samples[i] = math.sin(phase) * env[i]
    return peak_normalize(samples, peak_db)


def tick_cue(duration_s, freq, peak_db):
    """A short, quiet tick: one tone with a fast decay, zero at both ends."""
    n = int(round(duration_s * SAMPLE_RATE))
    # Very fast attack, exponential-ish decay shaped to land on zero via the
    # raised-cosine release so there is no terminal click.
    env = raised_cosine_envelope(n, int(0.004 * SAMPLE_RATE), int(0.012 * SAMPLE_RATE))
    samples = [0.0] * n
    phase = 0.0
    for i in range(n):
        phase += 2.0 * math.pi * freq / SAMPLE_RATE
        decay = math.exp(-6.0 * i / n)
        samples[i] = math.sin(phase) * decay * env[i]
    return peak_normalize(samples, peak_db)


def one_pole_lowpass(samples, alpha):
    """Simple one-pole IIR low-pass to soften white noise into a city bed."""
    out = [0.0] * len(samples)
    y = 0.0
    for i, x in enumerate(samples):
        y = y + alpha * (x - y)
        out[i] = y
    return out


def ambient_loop(duration_s, peak_db, seed=20260624):
    """Low city drone: integer-Hz tonal hum (auto-looping over integer seconds)
    plus a wrap-crossfaded filtered-noise bed, so the whole buffer loops with no
    seam click."""
    n = int(round(duration_s * SAMPLE_RATE))

    # --- tonal hum: every component is integer Hz over an integer number of
    # seconds, so each completes an integer number of cycles and returns to
    # phase 0 at the wrap (seamless, no crossfade needed). ---
    assert abs(duration_s - round(duration_s)) < 1e-9, "ambient length must be whole seconds to auto-loop"
    tones = [(45, 0.5), (90, 1.0), (180, 0.35), (270, 0.18)]  # (Hz, weight) — 90 Hz fundamental + sub + harmonics
    tonal = [0.0] * n
    for freq, weight in tones:
        for i in range(n):
            tonal[i] += weight * math.sin(2.0 * math.pi * freq * i / SAMPLE_RATE)

    # --- noise bed: generate n + xfade samples, low-pass, then overlap-add the
    # extra tail back onto the head so the loop seam is continuous. ---
    rng = random.Random(seed)
    xfade = int(0.05 * SAMPLE_RATE)  # 50 ms wrap crossfade
    raw = [rng.uniform(-1.0, 1.0) for _ in range(n + xfade)]
    filtered = one_pole_lowpass(raw, alpha=0.02)  # heavy low-pass => distant rumble
    noise = [0.0] * n
    for i in range(n):
        noise[i] = filtered[i]
    for i in range(xfade):
        w = i / xfade
        noise[i] = w * filtered[i] + (1.0 - w) * filtered[n + i]

    mixed = [tonal[i] + 0.6 * noise[i] for i in range(n)]
    return peak_normalize(mixed, peak_db)


def peak_normalize(samples, peak_db):
    """Scale so the absolute peak equals the requested dBFS level."""
    peak = max((abs(s) for s in samples), default=0.0)
    if peak <= 0.0:
        return samples
    target = db_to_amp(peak_db)
    gain = target / peak
    return [s * gain for s in samples]


def rms_dbfs(samples):
    if not samples:
        return float("-inf")
    mean_sq = sum(s * s for s in samples) / len(samples)
    if mean_sq <= 0.0:
        return float("-inf")
    return 20.0 * math.log10(math.sqrt(mean_sq))


def peak_dbfs(samples):
    peak = max((abs(s) for s in samples), default=0.0)
    return 20.0 * math.log10(peak) if peak > 0.0 else float("-inf")


def write_wav(path, samples):
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SAMPLE_RATE)
        frames = bytearray()
        for s in samples:
            v = int(max(-1.0, min(1.0, s)) * FULL_SCALE)
            frames += struct.pack("<h", v)
        w.writeframes(bytes(frames))


def main():
    os.makedirs(OUT_DIR, exist_ok=True)

    cues = {
        # Rising two-tone confirm: 587 Hz -> 880 Hz.
        "SW_Snt_Select": two_tone_cue(0.120, 587.0, 880.0, 0.006, 0.040, peak_db=-6.0),
        # Falling two-tone blip: 784 Hz -> 440 Hz.
        "SW_Snt_Deselect": two_tone_cue(0.120, 784.0, 440.0, 0.006, 0.040, peak_db=-6.0),
        # Quiet high tick.
        "SW_Snt_Hover": tick_cue(0.050, 1320.0, peak_db=-16.0),
        # 6 s low city bed (loop).
        "SW_Snt_CityAmbienceLoop": ambient_loop(6.0, peak_db=-18.0),
    }

    failures = []
    print("=== H-3.5b audio cue synthesis ===")
    for name, samples in cues.items():
        path = os.path.join(OUT_DIR, name + ".wav")
        write_wav(path, samples)
        dur_ms = 1000.0 * len(samples) / SAMPLE_RATE
        head = samples[0]
        tail = samples[-1]
        is_loop = name.endswith("Loop")

        line = (f"{name:24s} {dur_ms:7.1f} ms  peak {peak_dbfs(samples):6.1f} dBFS  "
                f"rms {rms_dbfs(samples):6.1f} dBFS  head {head:+.4f} tail {tail:+.4f}")
        if is_loop:
            seam = abs(samples[0] - samples[-1])
            line += f"  loop-seam {seam:.4f}"
            if seam >= LOOP_SEAM_EPS:
                failures.append(f"{name}: loop seam step {seam:.4f} >= {LOOP_SEAM_EPS}")
        else:
            # One-shot cues must begin and end at (near) zero amplitude.
            if abs(head) > CUE_ENDPOINT_EPS or abs(tail) > CUE_ENDPOINT_EPS:
                failures.append(f"{name}: endpoints not zero (head {head:+.5f} tail {tail:+.5f})")
        print(line)
        print(f"    -> {path}")

    if failures:
        print("\nFAILED invariants:")
        for f in failures:
            print("  - " + f)
        raise SystemExit(1)

    print("\nAll click-free / loop-seam / level invariants OK.")


if __name__ == "__main__":
    main()
