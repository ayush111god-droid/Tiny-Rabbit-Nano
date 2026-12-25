"""Part 2: Trading, Quant & Finance (20 tools)"""
import math

def tr_sma(prices: list, period: int) -> list:
    p = int(period)
    if p <= 0 or p > len(prices): return []
    return [round(sum(prices[i:i+p]) / p, 6) for i in range(len(prices) - p + 1)]

def tr_ema(prices: list, period: int) -> list:
    p = int(period)
    if not prices or p <= 0: return []
    k = 2.0 / (p + 1.0)
    out = [round(float(prices[0]), 6)]
    for x in prices[1:]:
        out.append(round(x * k + out[-1] * (1.0 - k), 6))
    return out

def tr_rsi(prices: list, period: int = 14) -> float:
    p = int(period)
    if len(prices) <= p: return 50.0
    deltas = [prices[i] - prices[i-1] for i in range(1, len(prices))]
    ag = sum(max(0.0, d) for d in deltas[:p]) / p
    al = sum(max(0.0, -d) for d in deltas[:p]) / p
    for d in deltas[p:]:
        ag = (ag * (p - 1) + max(0.0, d)) / p
        al = (al * (p - 1) + max(0.0, -d)) / p
    return 100.0 if al == 0 else round(100.0 - (100.0 / (1.0 + (ag / al))), 4)

def tr_macd(prices: list, fast: int = 12, slow: int = 26, signal: int = 9) -> dict:
    ef, es = tr_ema(prices, fast), tr_ema(prices, slow)
    line = [round(ef[i] - es[i], 6) for i in range(len(prices))]
    sig = tr_ema(line, signal)
    hist = [round(line[i] - sig[i], 6) for i in range(len(line))]
    return {"macd": line[-1] if line else 0.0, "signal": sig[-1] if sig else 0.0, "hist": hist[-1] if hist else 0.0}

def tr_bollinger(prices: list, period: int = 20, k: float = 2.0) -> dict:
    win = prices[-int(period):] if len(prices) >= int(period) else prices
    if not win: return {"mid": 0.0, "upper": 0.0, "lower": 0.0}
    mu = sum(win) / len(win)
    sd = math.sqrt(sum((x - mu) ** 2 for x in win) / len(win))
    return {"mid": round(mu, 6), "upper": round(mu + k * sd, 6), "lower": round(mu - k * sd, 6)}

def tr_atr(highs: list, lows: list, closes: list, period: int = 14) -> float:
    n = min(len(highs), len(lows), len(closes))
    if n < 2: return 0.0
    trs = [max(highs[i] - lows[i], abs(highs[i] - closes[i-1]), abs(lows[i] - closes[i-1])) for i in range(1, n)]
    win = trs[-min(len(trs), int(period)):]
    return round(sum(win) / len(win), 6)

def tr_vwap(prices: list, volumes: list) -> float:
    n = min(len(prices), len(volumes))
    tv = sum(volumes[:n])
    return 0.0 if tv == 0 else round(sum(prices[i] * volumes[i] for i in range(n)) / tv, 6)

def tr_pivot_points(high: float, low: float, close: float) -> dict:
    p = (high + low + close) / 3.0
    return {"P": round(p, 4), "R1": round(2*p - low, 4), "S1": round(2*p - high, 4), "R2": round(p + (high - low), 4), "S2": round(p - (high - low), 4)}

def tr_fib_retracement(high: float, low: float) -> dict:
    d = high - low
    return {k: round(high - d * r, 4) for k, r in [("23.6%", 0.236), ("38.2%", 0.382), ("50.0%", 0.5), ("61.8%", 0.618), ("78.6%", 0.786)]}

def tr_position_size(capital: float, risk_pct: float, entry: float, stop_loss: float) -> float:
    dist = abs(entry - stop_loss)
    return 0.0 if dist == 0 else round((capital * (risk_pct / 100.0)) / dist, 4)

def tr_risk_reward(entry: float, stop_loss: float, target: float) -> float:
    risk = abs(entry - stop_loss)
    return 0.0 if risk == 0 else round(abs(target - entry) / risk, 4)

def tr_kelly_fraction(win_rate: float, win_loss_ratio: float) -> float:
    return 0.0 if win_loss_ratio <= 0 else round(max(0.0, win_rate - ((1.0 - win_rate) / win_loss_ratio)), 4)

def tr_max_drawdown(equity: list) -> float:
    if not equity: return 0.0
    peak, mdd = equity[0], 0.0
    for v in equity:
        if v > peak: peak = v
        dd = (peak - v) / peak if peak > 0 else 0.0
        if dd > mdd: mdd = dd
    return round(mdd * 100.0, 4)

def tr_sharpe_ratio(returns: list, rf_per_period: float = 0.0, periods_per_year: int = 252) -> float:
    if len(returns) < 2: return 0.0
    ex = [r - rf_per_period for r in returns]
    mu = sum(ex) / len(ex)
    sd = math.sqrt(sum((x - mu) ** 2 for x in ex) / (len(ex) - 1))
    return 0.0 if sd == 0 else round((mu / sd) * math.sqrt(periods_per_year), 4)

def tr_cagr(start_val: float, end_val: float, years: float) -> float:
    if start_val <= 0 or end_val <= 0 or years <= 0: return 0.0
    return round(((end_val / start_val) ** (1.0 / years) - 1.0) * 100.0, 4)

def tr_compound_interest(principal: float, rate_pct: float, years: float, n: int = 12) -> float:
    return round(principal * ((1.0 + (rate_pct / 100.0) / n) ** (n * years)), 2)

def tr_emi_calc(principal: float, annual_rate_pct: float, months: int) -> float:
    r = (annual_rate_pct / 100.0) / 12.0
    if r == 0: return round(principal / months, 2)
    f = (1.0 + r) ** months
    return round(principal * r * f / (f - 1.0), 2)

def tr_sip_future_value(monthly: float, annual_rate_pct: float, years: float) -> float:
    r = (annual_rate_pct / 100.0) / 12.0
    m = int(round(years * 12))
    return round(monthly * m, 2) if r == 0 else round(monthly * (((1.0 + r) ** m - 1.0) / r) * (1.0 + r), 2)

def tr_pnl_pct(entry: float, exit_price: float, side: str = "long") -> float:
    if entry == 0: return 0.0
    diff = (exit_price - entry) if side.lower() == "long" else (entry - exit_price)
    return round((diff / entry) * 100.0, 4)

def tr_liquidation_price(entry: float, leverage: float, side: str = "long", mmr: float = 0.005) -> float:
    lev = max(1.0, float(leverage))
    return round(entry * (1.0 - (1.0 / lev) + mmr), 4) if side.lower() == "long" else round(entry * (1.0 + (1.0 / lev) - mmr), 4)
