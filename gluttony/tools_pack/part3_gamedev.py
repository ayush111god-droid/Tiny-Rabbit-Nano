"""Part 3: Game Dev, Physics & Procedural Gen (20 tools)"""
import heapq, math

def gd_aabb_3d_overlap(a: list, b: list) -> bool:
    return not (a[3]<b[0] or b[3]<a[0] or a[4]<b[1] or b[4]<a[1] or a[5]<b[2] or b[5]<a[2])

def gd_sphere_overlap(c1: list, r1: float, c2: list, r2: float) -> bool:
    return sum((c1[i] - c2[i]) ** 2 for i in range(3)) <= (r1 + r2) ** 2

def gd_ray_sphere_hit(ro: list, rd: list, center: list, r: float) -> float:
    oc = [ro[i] - center[i] for i in range(3)]
    a = sum(rd[i] * rd[i] for i in range(3))
    b = 2.0 * sum(oc[i] * rd[i] for i in range(3))
    c = sum(oc[i] * oc[i] for i in range(3)) - r * r
    disc = b * b - 4 * a * c
    if disc < 0 or a == 0: return -1.0
    t = (-b - math.sqrt(disc)) / (2.0 * a)
    if t < 0: t = (-b + math.sqrt(disc)) / (2.0 * a)
    return round(t, 6) if t >= 0 else -1.0

def gd_ray_plane_hit(ro: list, rd: list, p0: list, normal: list) -> float:
    denom = sum(rd[i] * normal[i] for i in range(3))
    if abs(denom) < 1e-9: return -1.0
    t = sum((p0[i] - ro[i]) * normal[i] for i in range(3)) / denom
    return round(t, 6) if t >= 0 else -1.0

def gd_quat_mul(q1: list, q2: list) -> list:
    x1, y1, z1, w1 = q1; x2, y2, z2, w2 = q2
    return [round(w1*x2 + x1*w2 + y1*z2 - z1*y2, 6), round(w1*y2 - x1*z2 + y1*w2 + z1*x2, 6),
            round(w1*z2 + x1*y2 - y1*x2 + z1*w2, 6), round(w1*w2 - x1*x2 - y1*y2 - z1*z2, 6)]

def gd_quat_from_euler(pitch_deg: float, yaw_deg: float, roll_deg: float) -> list:
    p, y, r = math.radians(pitch_deg)/2, math.radians(yaw_deg)/2, math.radians(roll_deg)/2
    cp, sp, cy, sy, cr, sr = math.cos(p), math.sin(p), math.cos(y), math.sin(y), math.cos(r), math.sin(r)
    return [round(sp*cy*cr - cp*sy*sr, 6), round(cp*sy*cr + sp*cy*sr, 6),
            round(cp*cy*sr - sp*sy*cr, 6), round(cp*cy*cr + sp*sy*sr, 6)]

def gd_quat_slerp(q1: list, q2: list, t: float) -> list:
    dot = sum(q1[i] * q2[i] for i in range(4))
    b = [-x for x in q2] if dot < 0 else list(q2)
    dot = abs(dot)
    if dot > 0.9995:
        res = [q1[i] + t * (b[i] - q1[i]) for i in range(4)]
        l = math.sqrt(sum(x*x for x in res))
        return [round(x/l, 6) for x in res]
    th0 = math.acos(max(-1.0, min(1.0, dot)))
    th = th0 * t
    s0, s1 = math.cos(th) - dot * math.sin(th) / math.sin(th0), math.sin(th) / math.sin(th0)
    return [round(s0*q1[i] + s1*b[i], 6) for i in range(4)]

def gd_bezier_quad(p0: list, p1: list, p2: list, t: float) -> list:
    u = 1.0 - t
    return [round(u*u*p0[i] + 2*u*t*p1[i] + t*t*p2[i], 6) for i in range(2)]

def gd_bezier_cubic(p0: list, p1: list, p2: list, p3: list, t: float) -> list:
    u = 1.0 - t
    return [round((u**3)*p0[i] + 3*(u**2)*t*p1[i] + 3*u*(t**2)*p2[i] + (t**3)*p3[i], 6) for i in range(2)]

def _hash2(ix: int, iy: int, seed: int) -> float:
    h = (ix * 374761393 + iy * 668265263 + seed * 1442695041) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((h ^ (h >> 16)) & 0xFFFFFF) / float(0xFFFFFF)

def gd_value_noise_2d(x: float, y: float, seed: int = 42) -> float:
    ix, iy = math.floor(x), math.floor(y)
    fx, fy = x - ix, y - iy
    ux, uy = fx*fx*(3 - 2*fx), fy*fy*(3 - 2*fy)
    a, b = _hash2(ix, iy, seed), _hash2(ix+1, iy, seed)
    c, d = _hash2(ix, iy+1, seed), _hash2(ix+1, iy+1, seed)
    return round((a + (b-a)*ux) + ((c + (d-c)*ux) - (a + (b-a)*ux)) * uy, 6)

def gd_fbm_2d(x: float, y: float, octaves: int = 4, seed: int = 42) -> float:
    val, amp, freq, norm = 0.0, 0.5, 1.0, 0.0
    for o in range(max(1, int(octaves))):
        val += amp * gd_value_noise_2d(x * freq, y * freq, seed + o * 17)
        norm += amp; amp *= 0.5; freq *= 2.0
    return round(val / norm, 6) if norm else 0.0

def gd_astar_grid(grid: list, start: list, goal: list) -> list:
    h, w = len(grid), len(grid[0]) if grid else 0
    s, g = tuple(start), tuple(goal)
    pq, came, gscore = [(0, s)], {}, {s: 0}
    while pq:
        _, cur = heapq.heappop(pq)
        if cur == g:
            path = [list(cur)]
            while cur in came: cur = came[cur]; path.append(list(cur))
            return path[::-1]
        for dr, dc in ((1,0),(-1,0),(0,1),(0,-1)):
            nr, nc = cur[0]+dr, cur[1]+dc
            if 0 <= nr < h and 0 <= nc < w and grid[nr][nc] == 0:
                nxt, ng = (nr, nc), gscore[cur] + 1
                if ng < gscore.get(nxt, 10**9):
                    came[nxt] = cur; gscore[nxt] = ng
                    heapq.heappush(pq, (ng + abs(nr-g[0]) + abs(nc-g[1]), nxt))
    return []

def gd_projectile_range(v0: float, angle_deg: float, g: float = 9.80665) -> dict:
    rad = math.radians(angle_deg)
    return {"range_m": round((v0*v0*math.sin(2*rad))/g, 4), "max_height_m": round(((v0*math.sin(rad))**2)/(2*g), 4), "flight_time_s": round((2*v0*math.sin(rad))/g, 4)}

def gd_elastic_1d(m1: float, v1: float, m2: float, v2: float) -> list:
    mt = m1 + m2
    return [v1, v2] if mt == 0 else [round(((m1-m2)*v1 + 2*m2*v2)/mt, 6), round(((m2-m1)*v2 + 2*m1*v1)/mt, 6)]

def gd_spring_damper(pos: float, vel: float, target: float, stiffness: float = 50.0, damping: float = 8.0, dt: float = 0.016) -> list:
    nvel = vel + (stiffness * (target - pos) - damping * vel) * dt
    return [round(pos + nvel * dt, 6), round(nvel, 6)]

def gd_xp_for_level(level: int, base: int = 100, growth: float = 1.5) -> int:
    return int(round(base * (max(1, int(level)) ** growth)))

def gd_damage_calc(atk: float, defense: float, crit_mult: float = 1.0) -> float:
    return round(max(1.0, atk * (100.0 / (100.0 + max(0.0, defense))) * crit_mult), 2)

def gd_loot_roll(table: list, seed: int = 1) -> str:
    total = sum(float(w) for _, w in table)
    if total <= 0: return ""
    r, acc = _hash2(int(seed), len(table), 997) * total, 0.0
    for item, w in table:
        acc += float(w)
        if r <= acc: return str(item)
    return str(table[-1][0])

def gd_fov_to_focal(fov_deg: float, sensor_mm: float = 36.0) -> float:
    return round(sensor_mm / (2.0 * math.tan(math.radians(fov_deg) / 2.0)), 4)

def gd_fps_frame_budget_ms(target_fps: float) -> float:
    return round(1000.0 / max(1.0, float(target_fps)), 4)
