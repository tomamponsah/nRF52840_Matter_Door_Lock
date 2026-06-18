#!/usr/bin/env python3
"""Generate the Matter SPAKE2+ verifier AND manual pairing code for a passcode.

Whenever you change CONFIG_CHIP_DEVICE_SPAKE2_PASSCODE, run this and paste the
printed verifier into CONFIG_CHIP_DEVICE_SPAKE2_TEST_VERIFIER -- otherwise PASE
(commissioning) fails. It also prints the 11-digit manual pairing code you type
into Apple Home. Both are self-tested against the known NCS defaults first.

Usage: python gen_spake2p.py [passcode] [discriminator] [iterations] [salt_b64]
"""
import sys
import base64
from cryptography.hazmat.primitives.kdf.pbkdf2 import PBKDF2HMAC
from cryptography.hazmat.primitives import hashes
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat

# secp256r1 (P-256) group order
N = 0xFFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551


def verifier(passcode, iterations, salt):
    ws = PBKDF2HMAC(algorithm=hashes.SHA256(), length=80, salt=salt,
                    iterations=iterations).derive(passcode.to_bytes(4, "little"))
    w0 = int.from_bytes(ws[:40], "big") % N
    w1 = int.from_bytes(ws[40:80], "big") % N
    L = ec.derive_private_key(w1, ec.SECP256R1()).public_key().public_bytes(
        Encoding.X962, PublicFormat.UncompressedPoint)
    return base64.b64encode(w0.to_bytes(32, "big") + L).decode()


# Verhoeff checksum (used by Matter manual pairing codes)
_VD = [[0, 1, 2, 3, 4, 5, 6, 7, 8, 9], [1, 2, 3, 4, 0, 6, 7, 8, 9, 5],
       [2, 3, 4, 0, 1, 7, 8, 9, 5, 6], [3, 4, 0, 1, 2, 8, 9, 5, 6, 7],
       [4, 0, 1, 2, 3, 9, 5, 6, 7, 8], [5, 9, 8, 7, 6, 0, 4, 3, 2, 1],
       [6, 5, 9, 8, 7, 1, 0, 4, 3, 2], [7, 6, 5, 9, 8, 2, 1, 0, 4, 3],
       [8, 7, 6, 5, 9, 3, 2, 1, 0, 4], [9, 8, 7, 6, 5, 4, 3, 2, 1, 0]]
_VP = [[0, 1, 2, 3, 4, 5, 6, 7, 8, 9], [1, 5, 7, 6, 2, 8, 3, 0, 9, 4],
       [5, 8, 0, 3, 7, 9, 6, 1, 4, 2], [8, 9, 1, 6, 0, 4, 3, 5, 2, 7],
       [9, 4, 5, 3, 1, 2, 6, 8, 7, 0], [4, 2, 8, 6, 5, 7, 3, 9, 0, 1],
       [2, 7, 9, 3, 8, 0, 6, 4, 1, 5], [7, 0, 4, 6, 9, 1, 3, 2, 5, 8]]
_VINV = [0, 4, 3, 2, 1, 5, 6, 7, 8, 9]


def verhoeff(num):
    c = 0
    for i, ch in enumerate(reversed(num)):
        c = _VD[c][_VP[(i + 1) % 8][int(ch)]]
    return str(_VINV[c])


def manual_code(passcode, discriminator):
    c1 = (discriminator >> 10) & 0x3
    c2 = (((discriminator >> 8) & 0x3) << 14) | (passcode & 0x3FFF)
    c3 = (passcode >> 14) & 0x1FFF
    digits = f"{c1:01d}{c2:05d}{c3:04d}"
    return digits + verhoeff(digits)


if __name__ == "__main__":
    passcode = int(sys.argv[1]) if len(sys.argv) > 1 else 11223344
    disc = int(sys.argv[2], 0) if len(sys.argv) > 2 else 0xF00
    iters = int(sys.argv[3]) if len(sys.argv) > 3 else 1000
    salt = base64.b64decode(sys.argv[4] if len(sys.argv) > 4 else "U1BBS0UyUCBLZXkgU2FsdA==")

    dsalt = base64.b64decode("U1BBS0UyUCBLZXkgU2FsdA==")
    known_v = ("uWFwqugDNGiEck/po7KHwwMwwqZgN10XuyBajPGuyzUEV/iree4lOrao5GuwnlQ65CJz"
               "beUB49s31EH+NEkg0JVI5MGCQGMMT/SRPFNRODm3wH/MBiehuFc6FJ/NH6Rmzw==")
    print("verifier   self-test:", "OK" if verifier(20202021, 1000, dsalt) == known_v else "FAIL")
    print("manualcode self-test:", "OK" if manual_code(20202021, 0xF00) == "34970112332" else "FAIL")
    print()
    print(f"passcode:      {passcode}")
    print(f"discriminator: {disc} (0x{disc:X})")
    print(f"manual code:   {manual_code(passcode, disc)}")
    print(f"verifier:      {verifier(passcode, iters, salt)}")
