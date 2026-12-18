#!/usr/bin/env python3
"""Fit a small mono LSTM readout from a local pair of aligned dry and wet WAVs."""
import argparse
import json
import os
import struct
from pathlib import Path
import tempfile

import numpy as np
from scipy.io import wavfile
from scipy.signal import lfilter
from scipy.special import expit, logit


def read_wav(path, channel):
    if path.stat().st_size > 128 * 1024**2:
        raise ValueError(f"{path} exceeds 128 MiB. Export a shorter region.")
    rate, x = wavfile.read(path)
    if not 32000 <= rate <= 192000:
        raise ValueError(f"{path} must use a sample rate between 32 and 192 kHz")
    if x.ndim == 2 and x.shape[1] == 2:
        if not channel and not np.array_equal(x[:, 0], x[:, 1]):
            raise ValueError(f"{path} is stereo. Select --channel left or --channel right.")
        x = x[:, 1 if channel == "right" else 0]
    elif x.ndim != 1:
        raise ValueError(f"{path} must be mono or stereo")
    if x.dtype.kind == "i":
        # SciPy presents 24-bit PCM left-justified in int32.
        x = x.astype(np.float64) / (2 ** (8 * x.dtype.itemsize - 1))
    elif x.dtype.kind == "f":
        x = x.astype(np.float64, copy=False)
    else:
        raise ValueError(f"{path} must contain signed PCM or floating-point samples")
    if len(x) < rate:
        raise ValueError(f"{path} must contain at least one second of audio")
    if not np.all(np.isfinite(x)) or np.max(np.abs(x)) > 4:
        raise ValueError(f"{path} has non-finite or out-of-range samples")
    return rate, x


def recordings(args):
    sr, dry = read_wav(args.dry, args.channel)
    wet_sr, wet = read_wav(args.wet, args.channel)
    if sr != wet_sr or len(dry) != len(wet):
        raise ValueError("Both files must have the same sample rate and frame count")
    split = len(dry) * 4 // 5
    return sr, (dry[:split], wet[:split]), (dry[split:], wet[split:])


def demo():
    """Distinct excitation and validation phrases through a synthetic nonlinear filter."""
    sr = 48000
    t = np.arange(2 * sr) / sr
    rng = np.random.default_rng(39)
    excitation = (.31 * np.sin(2*np.pi*(82*t + 640*t*t)) + .09 * rng.standard_normal(len(t)))
    excitation *= .18 + .82 * np.exp(-3.1 * (t * 5 % 1))
    t = np.arange(sr) / sr
    validation = (.29 * np.sin(2*np.pi*113*t) + .17 * np.sin(2*np.pi*261*t)
                  + .07 * np.sin(2*np.pi*1919*t)) * np.exp(-2.2 * (t * 7 % 1))

    def target(x):
        clipped = .60 * np.tanh(6.7*x) + .18 * np.tanh(16*x) + .05 * np.tanh(7.5*x)**2
        fast = lfilter([.49], [1, -.51], clipped)
        slow = lfilter([.032], [1, -.968], clipped)
        return .54 * fast - .18 * slow + .15 * clipped

    return sr, (excitation, target(excitation)), (validation, target(validation))


class Cells:
    """Fixed LSTM gates. Only the linear output weights are trained."""
    def __init__(self, sr, dry):
        # The scale comes only from the training region. Peak file levels and
        # validation data are never used to normalise either side of the pair.
        scale = np.clip(np.quantile(np.abs(dry), .98), .005, 1)
        slopes = np.array([.5, 1.8, 5., 14.]) / scale
        poles = np.array([.015, .46, .78, .965, .993]) ** (48000 / sr)
        # 20 odd-symmetric cells plus 4 signal-dependent input gates for
        # asymmetric clipping. No candidate bias, so silence settles to zero.
        asymmetric = np.tile(slopes[1:3], 2)
        drive = np.r_[np.tile(slopes, 5), asymmetric]
        gate = np.r_[np.zeros(20), asymmetric]
        forget = np.r_[np.repeat(poles, 4), np.repeat(poles[:2], 2)]
        self.size = d = len(forget)
        self.matrix = np.zeros((4*d, 1+d), dtype=np.float32)
        self.matrix[:d, 0] = gate
        self.matrix[2*d:3*d, 0] = drive
        self.bias = np.r_[logit(.35 * (1-forget)), logit(forget), np.zeros(d),
                          np.full(d, 3.)].astype(np.float32)

    def batches(self, signal):
        # With constant forget gates and zero recurrent matrix, each LSTM
        # memory is an exact one-pole recurrence. Keep its state across chunks.
        d = self.size
        state = np.zeros(d)
        i, f, _, o = np.split(self.bias.astype(float), 4)
        w_i, _, w_g, _ = np.split(self.matrix[:, 0].astype(float), 4)
        for start in range(0, len(signal), 8192):
            x = signal[start:start+8192, None]
            memory = expit(i + x*w_i) * np.tanh(x*w_g)
            for j, pole in enumerate(expit(f)):
                memory[:, j], tail = lfilter([1.], [1., -pole], memory[:, j], zi=[state[j]])
                state[j] = tail[0]
            yield start, expit(o) * np.tanh(memory)

    def fit(self, dry, wet):
        gram = np.zeros((self.size, self.size))
        rhs = np.zeros(self.size)
        for start, h in self.batches(dry):
            gram += h.T @ h
            rhs += h.T @ wet[start:start+len(h)]
        # Ridge penalty scales with the amount and energy of training data.
        damping = 1e-5 * np.trace(gram) / self.size
        return np.linalg.solve(gram + damping*np.eye(self.size), rhs).astype(np.float32)

    def export(self, sr, readout):
        # NAM cell layout: row-major [x,h] weights for i,f,g,o, combined biases,
        # initial h,c, then the scalar readout weights and zero output bias.
        weights = np.r_[self.matrix.ravel(), self.bias, np.zeros(2*self.size), readout, 0.]
        if not np.all(np.isfinite(weights)) or np.max(np.abs(weights)) > 1e5:
            raise ValueError("Unstable fit. Check input gain, output gain and alignment.")
        return {"version": "0.5.4", "architecture": "LSTM", "sample_rate": sr,
                "config": {"num_layers": 1, "input_size": 1, "hidden_size": self.size},
                "weights": weights.tolist()}


def train(rate, training, validation, self_test):
    for name, pair in [("training", training), ("validation", validation)]:
        for side, signal in zip(["dry", "wet"], pair):
            if np.std(signal) < 1e-6:
                raise ValueError(f"Silent or constant {side} {name} signal. Trim the WAVs together.")
    dry, wet = training
    cells = Cells(rate, dry)
    readout = cells.fit(dry, wet)
    baseline = (dry @ wet) / (dry @ dry)
    x, y = validation
    error, peak = 0., 0.
    for start, h in cells.batches(x):
        prediction = h @ readout
        residual = prediction - y[start:start+len(h)]
        error += residual @ residual
        peak = max(peak, np.max(np.abs(prediction)))
    energy = y @ y
    esr = error / energy
    linear = np.sum((x*baseline-y)**2) / energy
    print(f"{cells.size} cells at {rate} Hz, {len(dry)} training and {len(x)} validation frames")
    print(f"Validation ESR {esr:.6g} ({10*np.log10(max(esr, 1e-30)):.2f} dB), "
          f"gain-only ESR {linear:.6g}, output peak {peak:.4f}")
    if not np.isfinite(esr) or peak > 4:
        raise ValueError("Unstable validation output. Check gain and alignment.")
    if self_test and not (esr < .01 and esr < .2 * linear):
        raise ValueError("Synthetic validation failed")
    if esr >= linear:
        print("Warning: the model did not beat a fixed gain. Check alignment and input levels.")
    return cells.export(rate, readout)


def save(path, model, force):
    path.parent.mkdir(parents=True, exist_ok=True)
    data = json.dumps(model, allow_nan=False, separators=(",", ":")) + "\n"
    if not force:
        with path.open("x", encoding="utf-8") as file:
            file.write(data)
        return
    temporary = tempfile.NamedTemporaryFile(dir=path.parent, delete=False, mode="w", encoding="utf-8")
    try:
        with temporary:
            temporary.write(data)
        os.replace(temporary.name, path)
    finally:
        Path(temporary.name).unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--demo", "--self-test", action="store_true", help="use synthetic training and test signals")
    parser.add_argument("--dry", type=Path, help="aligned dry input WAV")
    parser.add_argument("--wet", type=Path, help="aligned processed target WAV")
    parser.add_argument("--channel", choices=("left", "right"), help="channel to read from stereo WAVs")
    parser.add_argument("-o", "--output", type=Path, required=True, help="destination .nam file")
    parser.add_argument("--force", action="store_true", help="replace an existing output")
    args = parser.parse_args()
    if args.demo and (args.dry or args.wet or args.channel):
        parser.error("--demo cannot be combined with WAV options")
    if not args.demo and not (args.dry and args.wet):
        parser.error("provide both --dry and --wet or use --demo")
    if args.output.suffix.lower() != ".nam":
        parser.error("--output must end in .nam")
    try:
        if args.output.exists() and not args.force:
            parser.error("destination exists. Choose a new name or pass --force.")
        for source in (args.dry, args.wet):
            if source and source.resolve() == args.output.resolve():
                parser.error("the output must be separate from the recordings")
        data = demo() if args.demo else recordings(args)
        model = train(*data, self_test=args.demo)
        save(args.output, model, args.force)
        print(f"Saved {args.output}")
    except (OSError, ValueError, EOFError, struct.error, np.linalg.LinAlgError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
