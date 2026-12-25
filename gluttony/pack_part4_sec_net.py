#!/usr/bin/env python3
"""Part 4: Defensive Security, Forensics & Network (20 real tested tools)"""
import hashlib, json, time
from pathlib import Path

ROOT = Path.cwd()
PACK_DIR = ROOT / "gluttony" / "tools_pack"
ORGAN_MAP = ROOT / "gluttony" / "organs" / "organ_map.json"
PACK_DIR.mkdir(parents=True, exist_ok=True)
ORGAN_MAP.parent.mkdir(parents=True, exist_ok=True)

SRC = '''"""Part 4: Defensive Security, Forensics & Network (20 tools)"""
import base64, hashlib, hmac, ipaddress, json, math, re, struct, urllib.parse

def sec_password_entropy(pw: str) -> dict:
    pool = (26 if any(c.islower() for c in pw) else 0) + (26 if any(c.isupper() for c in pw) else 0) + (10 if any(c.isdigit() for c in pw) else 0) + (32 if any(not c.isalnum() for c in pw) else 0)
    bits = round(len(pw) * math.log2(pool), 2) if pool and pw else 0.0
    return {"bits": bits, "grade": "strong" if bits >= 60 else ("medium" if bits >= 40 else "weak"), "length": len(pw)}

def sec_scan_secrets(text: str) -> list:
    pats = [("github_token", r"gh[pousr]_[A-Za-z0-9]{20,}"), ("aws_key", r"AKIA[0-9A-Z]{16}"),
            ("google_api", r"AIza[0-9A-Za-z\\-_]{30,}"), ("slack_token", r"xox[baprs]-[0-9A-Za-z-]{10,}"),
            ("private_key", r"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----"),
            ("bearer_jwt", r"eyJ[A-Za-z0-9_-]{10,}\\.eyJ[A-Za-z0-9_-]{10,}\\.[A-Za-z0-9_-]{10,}")]
    return [name for name, pat in pats if re.search(pat, text)]

def sec_jwt_decode(token: str) -> dict:
    parts = token.strip().split(".")
    if len(parts) < 2: return {"valid": False}
    def b64u(s):
        return json.loads(base64.urlsafe_b64decode(s + "=" * ((4 - len(s) % 4) % 4)).decode("utf-8"))
    return {"valid": True, "header": b64u(parts[0]), "payload": b64u(parts[1]), "has_sig": len(parts) == 3 and bool(parts[2])}

def sec_totp_code(secret_b32: str, unix_ts: int, step: int = 30, digits: int = 6) -> str:
    s = secret_b32.strip().upper().replace(" ", "")
    key = base64.b32decode(s + "=" * ((8 - len(s) % 8) % 8))
    h = hmac.new(key, struct.pack(">Q", int(unix_ts) // int(step)), hashlib.sha1).digest()
    off = h[-1] & 0x0F
    return str((struct.unpack(">I", h[off:off+4])[0] & 0x7FFFFFFF) % (10 ** int(digits))).zfill(int(digits))

def sec_hash_identify(h: str) -> list:
    s = h.strip()
    if not re.fullmatch(r"[0-9a-fA-F]+", s): return ["NOT_HEX"]
    return {32:["MD5","NTLM"],40:["SHA-1","RIPEMD-160"],56:["SHA-224"],64:["SHA-256","BLAKE2s"],96:["SHA-384"],128:["SHA-512","BLAKE2b"]}.get(len(s), ["UNKNOWN"])

def sec_defang_ioc(text: str) -> str:
    return text.replace("http://", "hxxp://").replace("https://", "hxxps://").replace(".", "[.]")

def sec_refang_ioc(text: str) -> str:
    return text.replace("hxxp://", "http://").replace("hxxps://", "https://").replace("[.]", ".")

def sec_extract_iocs(log_text: str) -> dict:
    return {"ips": sorted(set(re.findall(r"\\b(?:\\d{1,3}\\.){3}\\d{1,3}\\b", log_text))),
            "sha256": sorted(set(re.findall(r"\\b[0-9a-fA-F]{64}\\b", log_text))),
            "urls": sorted(set(re.findall(r"https?://[^\\s\\\"'<>]+", log_text)))}

def sec_audit_http_headers(headers: dict) -> dict:
    low = {k.lower(): v for k, v in headers.items()}
    req = ["strict-transport-security", "content-security-policy", "x-content-type-options", "x-frame-options", "referrer-policy"]
    missing = [h for h in req if h not in low]
    return {"score": round(((len(req) - len(missing)) / len(req)) * 100, 1), "missing": missing}

def sec_sanitize_filename(name: str) -> str:
    return re.sub(r"[^A-Za-z0-9._-]", "_", name.replace("\\\\", "/").split("/")[-1]).lstrip(".") or "unnamed_file"

def sec_safe_url_check(url: str) -> bool:
    u = urllib.parse.urlparse(url.strip())
    if u.scheme not in ("http", "https") or not u.hostname: return False
    host = u.hostname.lower()
    if host in ("localhost", "127.0.0.1", "0.0.0.0", "::1"): return False
    try:
        ip = ipaddress.ip_address(host)
        if ip.is_private or ip.is_loopback or ip.is_link_local: return False
    except ValueError: pass
    return True

def sec_chmod_octal_to_rwx(octal_str: str) -> str:
    bits = {"0":"---","1":"--x","2":"-w-","3":"-wx","4":"r--","5":"r-x","6":"rw-","7":"rwx"}
    return "".join(bits.get(c, "---") for c in str(octal_str).strip()[-3:].zfill(3))

def sec_chmod_rwx_to_octal(rwx: str) -> str:
    s, vals = rwx.strip()[-9:], {"r":4,"w":2,"x":1,"-":0}
    return "".join(str(sum(vals.get(c, 0) for c in s[i:i+3])) for i in (0, 3, 6))

def net_subnet_info(cidr: str) -> dict:
    net = ipaddress.IPv4Network(cidr.strip(), strict=False)
    return {"network": str(net.network_address), "broadcast": str(net.broadcast_address),
            "netmask": str(net.netmask), "prefix": net.prefixlen, "usable_hosts": max(0, net.num_addresses - 2)}

def net_ip_classify(ip: str) -> str:
    a = ipaddress.ip_address(ip.strip())
    return "loopback" if a.is_loopback else ("private" if a.is_private else ("link_local" if a.is_link_local else ("multicast" if a.is_multicast else "public")))

def net_port_service(port: int) -> str:
    return {21:"FTP",22:"SSH",23:"TELNET",25:"SMTP",53:"DNS",80:"HTTP",110:"POP3",123:"NTP",143:"IMAP",443:"HTTPS",445:"SMB",1883:"MQTT",3306:"MySQL",3389:"RDP",5432:"PostgreSQL",6379:"Redis",8080:"HTTP-ALT",8443:"HTTPS-ALT",27017:"MongoDB"}.get(int(port), "UNKNOWN")

def net_parse_url(url: str) -> dict:
    u = urllib.parse.urlparse(url.strip())
    return {"scheme": u.scheme, "host": u.hostname or "", "port": u.port, "path": u.path, "query": dict(urllib.parse.parse_qsl(u.query))}

def net_bandwidth_time_s(size_mb: float, speed_mbps: float) -> float:
    return 0.0 if speed_mbps <= 0 else round((size_mb * 8.0) / speed_mbps, 4)

def net_ipv6_compress(ip6: str) -> str:
    return str(ipaddress.IPv6Address(ip6.strip()))

def net_domain_valid(domain: str) -> bool:
    d = domain.strip().rstrip(".")
    return 1 <= len(d) <= 253 and "." in d and all(re.fullmatch(r"[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?", lbl) for lbl in d.split("."))
'''

TESTS = {
    "sec_password_entropy": "sec_password_entropy('Tr!9xQ#2mZ8kP')['grade']=='strong'",
    "sec_scan_secrets": "'aws_key' in sec_scan_secrets('key=AKIAIOSFODNN7EXAMPLE')",
    "sec_jwt_decode": "sec_jwt_decode('eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiJha20ifQ.sig')['payload']['sub']=='akm'",
    "sec_totp_code": "sec_totp_code('GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ', 59, 30, 8)=='94287082'",
    "sec_hash_identify": "'SHA-256' in sec_hash_identify('a'*64)",
    "sec_defang_ioc": "sec_defang_ioc('https://evil.com')=='hxxps://evil[.]com'",
    "sec_refang_ioc": "sec_refang_ioc('hxxps://evil[.]com')=='https://evil.com'",
    "sec_extract_iocs": "'1.2.3.4' in sec_extract_iocs('src=1.2.3.4')['ips']",
    "sec_audit_http_headers": "sec_audit_http_headers({'Strict-Transport-Security':'1'})['score']==20.0",
    "sec_sanitize_filename": "sec_sanitize_filename('../../etc/passwd')=='passwd'",
    "sec_safe_url_check": "sec_safe_url_check('https://example.com')==True and sec_safe_url_check('http://127.0.0.1')==False",
    "sec_chmod_octal_to_rwx": "sec_chmod_octal_to_rwx('755')=='rwxr-xr-x'",
    "sec_chmod_rwx_to_octal": "sec_chmod_rwx_to_octal('rwxr-xr-x')=='755'",
    "net_subnet_info": "net_subnet_info('192.168.4.0/24')['usable_hosts']==254",
    "net_ip_classify": "net_ip_classify('192.168.4.1')=='private' and net_ip_classify('8.8.8.8')=='public'",
    "net_port_service": "net_port_service(443)=='HTTPS'",
    "net_parse_url": "net_parse_url('https://a.com:8443/x?k=1')['port']==8443",
    "net_bandwidth_time_s": "net_bandwidth_time_s(100, 100)==8.0",
    "net_ipv6_compress": "net_ipv6_compress('2001:0db8:0000:0000:0000:0000:0000:0001')=='2001:db8::1'",
    "net_domain_valid": "net_domain_valid('github.com')==True and net_domain_valid('-bad.com')==False",
}

mod = PACK_DIR / "part4_sec_net.py"
mod.write_text(SRC, encoding="utf-8")
ns = {}
exec(compile(SRC, str(mod), "exec"), ns)
omap = json.loads(ORGAN_MAP.read_text(encoding="utf-8")) if ORGAN_MAP.exists() else {}
sha = hashlib.sha256(SRC.encode("utf-8")).hexdigest()[:12]
ts, ok, fail = int(time.time()), 0, []
for name, expr in TESTS.items():
    try:
        if eval(expr, ns):
            ok += 1
            omap[name] = {"file": "gluttony/tools_pack/part4_sec_net.py", "sha": sha, "origin": "gluttony_part4_sec_net", "category": "security_net", "test": expr, "ts": ts}
        else: fail.append((name, "false"))
    except Exception as e: fail.append((name, str(e)))
ORGAN_MAP.write_text(json.dumps(omap, indent=2), encoding="utf-8")
print(json.dumps({"part": "4_security_net", "passed": ok, "failed": len(fail), "total_tools": len(omap)}, indent=2))
