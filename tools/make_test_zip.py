#!/usr/bin/env python3
"""Test-only helper: builds a synthetic x3fw/kasai-style "zip3" (schemaVersion 1,
FIRM.bin.enc + info.json) around a made-up slot-0 payload, so the web UI's zip
import can be tested without anybody's real firmware.  Cipher = NinebotTEA
(public, ScooterHacking), same as the browser-side decryptor in web_ui.h.
"""
import hashlib, io, json, struct, zipfile

M = 0xFFFFFFFF
KEY = bytes([0xFE, 0x80, 0x1C, 0xB2, 0xD1, 0xEF, 0x41, 0xA6, 0xA4, 0x17, 0x31, 0xF5, 0xA0, 0x68, 0x24, 0xF0])

def _words(k): return list(struct.unpack("<4I", bytes(k)))

def _checksum(d):
    s = 0
    for i in range(0, len(d), 4): s = (s + struct.unpack("<I", d[i:i + 4])[0]) & M
    s = ((s >> 16) & 0xFFFF) | ((s & 0xFFFF) << 16)
    return (s ^ M) & M

def tea_encrypt(plain):
    d = bytes(plain) + b"\0" * ((4 - len(plain) % 4) % 4)
    if len(d) % 8 == 0: d += b"\0" * 4
    d += struct.pack("<I", _checksum(d))
    kb = bytearray(KEY); k = _words(kb); lo = hi = 0; p = 0; out = bytearray()
    for i in range(0, len(d), 8):
        if p == 1024:
            kb = bytearray((b + j) & 255 for j, b in enumerate(kb)); k = _words(kb); p = 0
        y, z = struct.unpack("<II", d[i:i + 8]); y ^= lo; z ^= hi; s = 0
        for _ in range(32):
            s = (s + 0x9E3779B9) & M
            y = (y + ((((z << 4) + k[0]) ^ (z + s) ^ ((z >> 5) + k[1])) & M)) & M
            z = (z + ((((y << 4) + k[2]) ^ (y + s) ^ ((y >> 5) + k[3])) & M)) & M
        out += struct.pack("<II", y, z); lo, hi = y, z; p += 8
    return bytes(out)

def fake_payload(n=58596, banner=b"SCOOTER_VCU_xxU2"):
    """Made-up slot-0 image: valid vector table + banner at 0x400, rest pseudo-random."""
    assert n % 8 == 4
    b = bytearray(hashlib.sha256(b"nisa-test").digest() * (n // 32 + 1))[:n]
    b[0:8] = struct.pack("<II", 0x20003D90, 0x08001189)
    b[0x400:0x410] = banner
    return bytes(b)

def make_zip(payload, board="zt3_VCU_AT32", vtype="VCU", tamper_md5=False):
    enc = tea_encrypt(payload)
    md5 = hashlib.md5(enc).hexdigest()
    if tamper_md5: md5 = "0" * 32
    info = {"schemaVersion": 1, "firmware": {"displayName": "test", "model": board.split("_")[0].lower(),
            "enforceModel": True, "type": vtype, "compatible": [board], "encryption": "encrypted", "md5": {"enc": md5}}}
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("FIRM.bin.enc", enc)
        z.writestr("info.json", json.dumps(info, indent=4))
        z.writestr("params.txt", "synthetic test package\n")
    return buf.getvalue()
