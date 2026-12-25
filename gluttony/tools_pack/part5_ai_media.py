"""Part 5: AI/ML Math, BitNet b1.58, Media & Productivity (20 tools)"""
import math

def ml_softmax(logits: list) -> list:
    if not logits: return []
    m = max(logits)
    ex = [math.exp(x - m) for x in logits]
    s = sum(ex)
    return [round(v / s, 6) for v in ex]

def ml_sigmoid(x: float) -> float:
    return round(1.0 / (1.0 + math.exp(-max(-500.0, min(500.0, float(x))))), 6)

def ml_relu(xs: list) -> list:
    return [max(0.0, float(x)) for x in xs]

def ml_gelu(x: float) -> float:
    x = float(x)
    return round(0.5 * x * (1.0 + math.tanh(math.sqrt(2.0 / math.pi) * (x + 0.044715 * (x ** 3)))), 6)

def ml_dot(a: list, b: list) -> float:
    return round(sum(x * y for x, y in zip(a, b)), 6)

def ml_l2_norm(v: list) -> float:
    return round(math.sqrt(sum(x * x for x in v)), 6)

def ml_cosine_sim(a: list, b: list) -> float:
    na, nb = ml_l2_norm(a), ml_l2_norm(b)
    return 0.0 if (na == 0 or nb == 0) else round(sum(x * y for x, y in zip(a, b)) / (na * nb), 6)

def ml_kl_divergence(p: list, q: list) -> float:
    return round(sum(pi * math.log(pi / qi) for pi, qi in zip(p, q) if pi > 0 and qi > 0), 6)

def ml_cross_entropy(probs: list, target_idx: int) -> float:
    return round(-math.log(max(1e-12, float(probs[int(target_idx)]))), 6)

def ml_quantize_int8(vals: list) -> dict:
    if not vals: return {"scale": 1.0, "q": []}
    mx = max(abs(x) for x in vals)
    scale = (mx / 127.0) if mx > 0 else 1.0
    return {"scale": round(scale, 6), "q": [max(-127, min(127, int(round(x / scale)))) for x in vals]}

def ml_quantize_b158(vals: list) -> dict:
    if not vals: return {"gamma": 0.0, "trits": []}
    gamma = sum(abs(x) for x in vals) / len(vals)
    if gamma == 0: return {"gamma": 0.0, "trits": [0] * len(vals)}
    return {"gamma": round(gamma, 6), "trits": [max(-1, min(1, int(round(x / gamma)))) for x in vals]}

def ml_b158_matvec(ternary_rows: list, x: list, gamma: float = 1.0) -> list:
    out = []
    for row in ternary_rows:
        acc = 0.0
        for w, xi in zip(row, x):
            if w == 1: acc += xi
            elif w == -1: acc -= xi
        out.append(round(acc * gamma, 6))
    return out

def ml_kmeans_1d(vals: list, k: int = 2, iters: int = 10) -> list:
    if not vals or k < 1: return []
    s = sorted(vals); k = min(int(k), len(s))
    centers = [s[int(i * (len(s) - 1) / max(1, k - 1))] for i in range(k)]
    for _ in range(int(iters)):
        clusters = [[] for _ in range(k)]
        for v in vals: clusters[min(range(k), key=lambda i: abs(v - centers[i]))].append(v)
        centers = [round(sum(c) / len(c), 4) if c else centers[i] for i, c in enumerate(clusters)]
    return sorted(centers)

def ml_tfidf_score(tf: float, df: int, n_docs: int) -> float:
    return round(float(tf) * math.log((n_docs + 1.0) / (df + 1.0) + 1.0), 6)

def ml_bm25_term(tf: float, df: int, n_docs: int, dl: int, avgdl: float, k1: float = 1.5, b: float = 0.75) -> float:
    idf = math.log((n_docs - df + 0.5) / (df + 0.5) + 1.0)
    return round(idf * ((tf * (k1 + 1.0)) / max(1e-9, tf + k1 * (1.0 - b + b * (dl / max(1.0, avgdl))))), 6)

def ml_token_estimate(text: str) -> int:
    return max(1, int(round(len(text) / 4.0))) if text else 0

def media_aspect_fit(src_w: int, src_h: int, max_w: int, max_h: int) -> list:
    if src_w <= 0 or src_h <= 0: return [0, 0]
    sc = min(max_w / src_w, max_h / src_h)
    return [int(round(src_w * sc)), int(round(src_h * sc))]

def media_video_bitrate_kbps(size_mb: float, duration_s: float, audio_kbps: float = 128.0) -> float:
    return 0.0 if duration_s <= 0 else round(max(64.0, (size_mb * 8192.0) / duration_s - audio_kbps), 2)

def media_srt_timestamp(seconds: float) -> str:
    ms_total = max(0, int(round(float(seconds) * 1000)))
    h, rem = divmod(ms_total, 3600000); m, rem = divmod(rem, 60000); s, ms = divmod(rem, 1000)
    return f"{h:02d}:{m:02d}:{s:02d},{ms:03d}"

def prod_pomodoro_plan(total_min: int, focus_min: int = 25, break_min: int = 5) -> dict:
    rem, sessions, focus_total = max(0, int(total_min)), 0, 0
    while rem >= focus_min:
        sessions += 1; focus_total += focus_min; rem -= focus_min
        if rem >= break_min: rem -= break_min
    return {"sessions": sessions, "focus_min": focus_total, "leftover_min": rem}
