from pathlib import Path
from collections import deque, Counter
import math
import struct

from PIL import Image


ROOT = Path(r"D:\Download\expreience\hls_test")
PROJECT = ROOT / "vs_hands_test" / "Project1"
OUT = PROJECT / "out"
MODEL = OUT / "mnist_fcnn_model.bin"
CONFIG = OUT / "runtime_config.txt"


def load_runtime_config(path):
    hidden = [32, 16, 16]
    activation = "Sigmoid"
    if path.exists():
        for line in path.read_text(encoding="utf-8", errors="ignore").splitlines():
            parts = line.strip().split()
            if not parts:
                continue
            if parts[0] == "hidden_layers":
                hidden = [int(x) for x in parts[1:]]
            elif parts[0] == "activation":
                activation = parts[1]
    return hidden, activation


def load_model(path, hidden):
    layers = [784] + hidden + [10]
    with path.open("rb") as f:
        if f.read(4) != b"FCNN":
            raise RuntimeError("bad model magic")
        layer_count = struct.unpack("<I", f.read(4))[0]
        file_layers = [struct.unpack("<i", f.read(4))[0] for _ in range(layer_count)]
        if file_layers != layers:
            raise RuntimeError(f"model layer mismatch: file={file_layers}, config={layers}")
        weights = []
        biases = []
        for li in range(layer_count - 1):
            wc = struct.unpack("<I", f.read(4))[0]
            w = list(struct.unpack("<" + "f" * wc, f.read(4 * wc)))
            bc = struct.unpack("<I", f.read(4))[0]
            b = list(struct.unpack("<" + "f" * bc, f.read(4 * bc)))
            weights.append(w)
            biases.append(b)
    return layers, weights, biases


def activate(x, kind):
    k = kind.lower()
    if k == "relu":
        return x if x > 0.0 else 0.0
    if k == "tanh":
        return math.tanh(x)
    if x > 20.0:
        return 1.0
    if x < -20.0:
        return 0.0
    return 1.0 / (1.0 + math.exp(-x))


def predict(x, layers, weights, biases, activation):
    a = x
    for li, (w, b) in enumerate(zip(weights, biases)):
        in_count = layers[li]
        out_count = layers[li + 1]
        out = []
        for j in range(out_count):
            s = b[j]
            for i in range(in_count):
                s += a[i] * w[i * out_count + j]
            out.append(s)
        if li == len(weights) - 1:
            m = max(out)
            exps = [math.exp(v - m) for v in out]
            denom = sum(exps)
            a = [v / denom for v in exps]
        else:
            a = [activate(v, activation) for v in out]
    best = max(range(10), key=lambda i: a[i])
    return best, a


def load_gray(path):
    im = Image.open(path)
    if im.mode in ("RGBA", "LA") or "transparency" in im.info:
        rgba = im.convert("RGBA")
        bg = Image.new("RGBA", rgba.size, (255, 255, 255, 255))
        bg.alpha_composite(rgba)
        im = bg.convert("L")
    else:
        im = im.convert("L")
    return im


def choose_threshold(im):
    pix = list(im.getdata())
    min_value = min(pix)
    max_value = max(pix)
    if max_value > 245:
        return 200
    if min_value < 20 and max_value < 230:
        return 60
    return (min_value + max_value) // 2


def find_components(im, threshold, min_pixels):
    w, h = im.size
    pix = im.load()
    seen = bytearray(w * h)
    comps = []
    for y in range(h):
        for x in range(w):
            idx = y * w + x
            if seen[idx] or pix[x, y] >= threshold:
                continue
            q = deque([(x, y)])
            seen[idx] = 1
            x1 = x2 = x
            y1 = y2 = y
            count = 0
            while q:
                cx, cy = q.popleft()
                count += 1
                x1 = min(x1, cx)
                y1 = min(y1, cy)
                x2 = max(x2, cx)
                y2 = max(y2, cy)
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        nx, ny = cx + dx, cy + dy
                        if nx < 0 or ny < 0 or nx >= w or ny >= h:
                            continue
                        ni = ny * w + nx
                        if not seen[ni] and pix[nx, ny] < threshold:
                            seen[ni] = 1
                            q.append((nx, ny))
            if count >= min_pixels:
                comps.append({"x1": x1, "y1": y1, "x2": x2 + 1, "y2": y2 + 1, "pixels": count})
    comps.sort(key=lambda c: (c["y1"], c["x1"]))
    return comps


def component_to_28x28(im, comp, threshold):
    pix = im.load()
    x1, y1, x2, y2 = comp["x1"], comp["y1"], comp["x2"], comp["y2"]
    found = False
    bx1 = by1 = bx2 = by2 = 0
    for y in range(y1, y2):
        for x in range(x1, x2):
            if pix[x, y] < threshold:
                if not found:
                    bx1 = bx2 = x
                    by1 = by2 = y
                    found = True
                else:
                    bx1 = min(bx1, x)
                    by1 = min(by1, y)
                    bx2 = max(bx2, x)
                    by2 = max(by2, y)
    if not found:
        return [0.0] * 784
    bx2 += 1
    by2 += 1
    bw = max(1, bx2 - bx1)
    bh = max(1, by2 - by1)
    scale = 20.0 / float(max(bw, bh))
    out_w = max(1, int(math.floor(bw * scale + 0.5)))
    out_h = max(1, int(math.floor(bh * scale + 0.5)))
    off_x = (28 - out_w) // 2
    off_y = (28 - out_h) // 2
    out = [0.0] * 784
    for oy in range(out_h):
        for ox in range(out_w):
            sx = bx1 + min(bw - 1, int((ox + 0.5) * bw / out_w))
            sy = by1 + min(bh - 1, int((oy + 0.5) * bh / out_h))
            out[(off_y + oy) * 28 + off_x + ox] = 1.0 if pix[sx, sy] < threshold else 0.0
    return out


def validate_folder_samples(base, layers, weights, biases, activation):
    failures = []
    totals = Counter()
    correct = Counter()
    for label_dir in sorted([p for p in base.iterdir() if p.is_dir()], key=lambda p: p.name):
        if not label_dir.name.isdigit():
            continue
        expected = int(label_dir.name)
        files = sorted([p for p in label_dir.rglob("*") if p.suffix.lower() in (".png", ".jpg", ".jpeg", ".bmp")])
        for path in files:
            totals[expected] += 1
            im = load_gray(path)
            th = choose_threshold(im)
            comps = find_components(im, th, 20)
            if not comps:
                failures.append((str(path), expected, "no_component", 0.0))
                continue
            comp = max(comps, key=lambda c: c["pixels"])
            x = component_to_28x28(im, comp, th)
            pred, scores = predict(x, layers, weights, biases, activation)
            if pred == expected:
                correct[expected] += 1
            else:
                failures.append((str(path), expected, pred, scores[pred]))
    return totals, correct, failures


def validate_whole_image(path, expected_order, min_pixels, layers, weights, biases, activation):
    im = load_gray(path)
    th = choose_threshold(im)
    comps = find_components(im, th, min_pixels)
    preds = []
    for comp in comps:
        x = component_to_28x28(im, comp, th)
        pred, scores = predict(x, layers, weights, biases, activation)
        preds.append(pred)
    return th, comps, preds, preds == expected_order


def main():
    hidden, activation = load_runtime_config(CONFIG)
    layers, weights, biases = load_model(MODEL, hidden)
    print(f"model: hidden={hidden}, activation={activation}")

    checks = [
        ("local_digits", PROJECT / "data" / "local_digits"),
        ("handwritten_digits_export", ROOT / "handwritten_digits_export"),
    ]
    all_failures = []
    for name, base in checks:
        totals, correct, failures = validate_folder_samples(base, layers, weights, biases, activation)
        total = sum(totals.values())
        ok = sum(correct.values())
        print(f"\n{name}: {ok}/{total} correct")
        for label in sorted(totals):
            print(f"  {label}: {correct[label]}/{totals[label]}")
        if failures:
            print(f"  failures: {len(failures)}")
            for item in failures[:30]:
                print(f"    expected={item[1]} pred={item[2]} score={item[3]} file={item[0]}")
        all_failures.extend((name,) + f for f in failures)

    whole_checks = [
        (ROOT / "digit.png", [4, 0, 8, 3, 6, 1, 5, 2, 9, 7], 50),
        (ROOT / "test.jpg", [4, 5, 3, 0, 7, 6, 2, 1, 9, 8], 150),
    ]
    for path, expected, min_pixels in whole_checks:
        th, comps, preds, ok = validate_whole_image(path, expected, min_pixels, layers, weights, biases, activation)
        print(f"\n{path.name}: threshold={th}, count={len(comps)}, recognized={preds}, expected={expected}, ok={ok}")
        if not ok:
            all_failures.append(("whole_image", str(path), expected, preds, 0.0))

    print(f"\nSUMMARY failures={len(all_failures)}")
    if all_failures:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
