# (C) 2026 see Authors.txt
#
# This file is part of MPC-Kelpie.
#
# MPC-Kelpie is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 3 of the License, or
# (at your option) any later version.
#
# MPC-Kelpie is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <http://www.gnu.org/licenses/>.

"""Sign the version file that MPC-Kelpie reads to find updates.

kelpie-version.txt has four lines:

  2.8.7.120           version of the program
  kelpie-2.8.7-1      tag of the release
  e4954050...         SHA-256 of the installer
  mFh3x0...           signature of the three lines above

The signature is ECDSA P-256 with SHA-256, stored as r and s (32 bytes each)
in Base64. The signed text always has LF line endings. The player accepts
signatures of two keys, a main and a backup key. Their public parts are in
src\\mpc-hc\\KelpieUpdateKeys.h, the private parts stay outside the repository.

  create-key KEY.pem            create a private key and its public part
  set-keys MAIN.pub.pem BACKUP.pub.pem
                                write the public keys to KelpieUpdateKeys.h
  sign --key KEY.pem --tag TAG INSTALLER
                                write kelpie-version.txt
  check [FILE]                  check the signature of kelpie-version.txt

Uses openssl from Git for Windows. It asks for the password of the key itself.
"""

import argparse
import base64
import importlib
import os
import re
import shutil
import subprocess
import sys
import tempfile

package = importlib.import_module("kelpie-package")

ROOT = package.ROOT
VERSION_FILE = os.path.join(ROOT, "kelpie-version.txt")
KEYS_HEADER = os.path.join(ROOT, "src", "mpc-hc", "KelpieUpdateKeys.h")

KEY_NAMES = ("main", "backup")

# Start of a P-256 public key in DER, followed by X and Y (32 bytes each)
P256_PREFIX = bytes.fromhex("3059301306072a8648ce3d020106082a8648ce3d03010703420004")

NUMBER = "(?:0|[1-9][0-9]{0,4})"
VERSION = re.compile(r"%s(?:\.%s){3}" % (NUMBER, NUMBER))
SHA256 = re.compile("[0-9a-f]{64}")
SIGNATURE = re.compile("[A-Za-z0-9+/]{85}[AQgw]==")

HEADER_TOP = """\
/*
 * (C) 2026 see Authors.txt
 *
 * This file is part of MPC-Kelpie.
 *
 * MPC-Kelpie is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-Kelpie is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#pragma once

// Written by contrib/kelpie-sign.py. Public keys that updates are signed with:
// X and Y of the main and of the backup key (ECDSA P-256).
constexpr unsigned char KELPIE_UPDATE_KEYS[2][64] = {
"""


class SignError(Exception):
    pass


def find_openssl():
    """Return openssl from Git for Windows, or from PATH on other systems."""
    if os.name == "nt":
        return package.require(os.path.join(os.environ["ProgramFiles"], "Git", "mingw64", "bin", "openssl.exe"))
    path = shutil.which("openssl")
    if not path:
        raise SignError("openssl not found")
    return path


def openssl(*args, quiet=False):
    """Run openssl and return True if it succeeded."""
    output = subprocess.DEVNULL if quiet else None
    sys.stdout.flush()
    return subprocess.run([find_openssl()] + list(args), stdout=output, stderr=output).returncode == 0


def require_console():
    """Stop if the input is redirected: openssl would show the password on the screen."""
    if not sys.stdin.isatty():
        raise SignError("Run this command in a console window")


def write_file(path, data):
    with open(path, "wb") as f:
        f.write(data)


def read_file(path):
    with open(path, "rb") as f:
        return f.read()


def der_from_raw(raw):
    """Convert a signature from r and s to the DER format of openssl."""
    body = b""
    for part in (raw[:32], raw[32:]):
        value = int.from_bytes(part, "big")
        data = value.to_bytes(value.bit_length() // 8 + 1, "big")
        body += bytes((0x02, len(data))) + data
    return bytes((0x30, len(body))) + body


def raw_from_der(der):
    """Convert a signature from the DER format of openssl to r and s."""
    parts = []
    pos = 2
    for _ in range(2):
        size = der[pos + 1]
        value = int.from_bytes(der[pos + 2:pos + 2 + size], "big")
        parts.append(value.to_bytes(32, "big"))
        pos += 2 + size
    raw = b"".join(parts)
    if der_from_raw(raw) != der:
        raise SignError("Unexpected signature format")
    return raw


def read_keys():
    """Return X and Y of the main and of the backup key from the header."""
    with open(package.require(KEYS_HEADER), encoding="ascii") as f:
        data = bytes(int(x, 16) for x in re.findall(r"\b0x([0-9a-f]{2})\b", f.read()))
    if len(data) != 128:
        raise SignError("Two keys expected in " + KEYS_HEADER)
    return data[:64], data[64:]


def signing_key(text, raw):
    """Return the name of the key that the signature was made with, or None."""
    with tempfile.TemporaryDirectory() as tmp:
        text_path = os.path.join(tmp, "text")
        signature_path = os.path.join(tmp, "signature")
        key_path = os.path.join(tmp, "key.pem")
        write_file(text_path, text)
        write_file(signature_path, der_from_raw(raw))
        for name, key in zip(KEY_NAMES, read_keys()):
            write_file(key_path, b"-----BEGIN PUBLIC KEY-----\n" + base64.encodebytes(P256_PREFIX + key)
                       + b"-----END PUBLIC KEY-----\n")
            if openssl("dgst", "-sha256", "-verify", key_path, "-signature", signature_path,
                       text_path, quiet=True):
                return name
    return None


def signed_text(version, tag, installer_hash):
    """Check the three values and return the text that is signed."""
    if not VERSION.fullmatch(version):
        raise SignError("Invalid version: " + version)
    base = re.escape(version.rsplit(".", 1)[0])
    if not re.fullmatch(r"kelpie-%s(?:\.%s)?-[1-9][0-9]{0,4}" % (base, NUMBER), tag):
        raise SignError("Invalid tag for version %s: %s" % (version, tag))
    if not SHA256.fullmatch(installer_hash):
        raise SignError("Invalid SHA-256: " + installer_hash)
    return ("%s\n%s\n%s\n" % (version, tag, installer_hash)).encode("ascii")


def create_key(path):
    require_console()
    path = os.path.abspath(path)
    public_path = os.path.splitext(path)[0] + ".pub.pem"
    if os.path.normcase(os.path.realpath(path)).startswith(os.path.normcase(os.path.realpath(ROOT)) + os.sep):
        raise SignError("The private key must not be in the repository")
    for p in (path, public_path):
        if os.path.exists(p):
            raise SignError("File exists: " + p)

    created = False
    try:
        print("Choose a password for the new key and enter it twice:")
        if not openssl("genpkey", "-algorithm", "EC", "-pkeyopt", "ec_paramgen_curve:P-256",
                       "-aes-256-cbc", "-out", path):
            raise SignError("The key was not created")
        if not read_file(path).startswith(b"-----BEGIN ENCRYPTED PRIVATE KEY-----"):
            raise SignError("The key is not encrypted")
        print("Enter the password again to test the key:")
        if not openssl("pkey", "-in", path, "-pubout", "-out", public_path):
            raise SignError("The key could not be opened")
        created = True
    finally:
        if not created:
            for p in (path, public_path):
                if os.path.exists(p):
                    os.remove(p)
    print("Private key: " + path)
    print("Public key:  " + public_path)


def set_keys(paths):
    keys = []
    for path in paths:
        match = re.fullmatch(rb"-----BEGIN PUBLIC KEY-----([A-Za-z0-9+/=\s]+)-----END PUBLIC KEY-----\s*",
                             read_file(package.require(path)))
        if not match:
            raise SignError("Not a public key: " + path)
        der = base64.b64decode(match.group(1))
        if len(der) != len(P256_PREFIX) + 64 or not der.startswith(P256_PREFIX):
            raise SignError("Not a P-256 key: " + path)
        if not openssl("pkey", "-pubin", "-in", path, "-pubcheck", "-noout", quiet=True):
            raise SignError("Invalid key: " + path)
        keys.append(der[-64:])
    if keys[0] == keys[1]:
        raise SignError("The main and the backup key are the same")

    lines = []
    for name, key in zip(KEY_NAMES, keys):
        lines += ["    {", "        // " + name]
        lines += ["        " + " ".join("0x%02x," % b for b in key[i:i + 16]) for i in range(0, 64, 16)]
        lines.append("    },")
    with open(KEYS_HEADER, "w", encoding="ascii") as f:
        f.write(HEADER_TOP + "\n".join(lines) + "\n};\n")
    print("Keys written to " + KEYS_HEADER)


def sign(key_path, tag, installer):
    require_console()
    version = package.file_version(package.require(installer))
    name = "MPC-Kelpie.%s.x64.exe" % version
    if os.path.basename(installer) != name:
        raise SignError("The installer must be named " + name)
    installer_hash = package.sha256(installer)
    text = signed_text(version, tag, installer_hash)
    print("Version: %s\nTag:     %s\nSHA-256: %s" % (version, tag, installer_hash))

    with tempfile.TemporaryDirectory() as tmp:
        text_path = os.path.join(tmp, "text")
        signature_path = os.path.join(tmp, "signature")
        write_file(text_path, text)
        if not openssl("dgst", "-sha256", "-sign", package.require(key_path), "-out", signature_path, text_path):
            raise SignError("The file was not signed")
        raw = raw_from_der(read_file(signature_path))

    key_name = signing_key(text, raw)
    if not key_name:
        raise SignError("The key is not one of the keys in " + KEYS_HEADER)
    write_file(VERSION_FILE, text + base64.b64encode(raw) + b"\n")
    print("Signed with the %s key: %s" % (key_name, VERSION_FILE))


def check(path):
    try:
        lines = read_file(package.require(path)).decode("ascii").replace("\r\n", "\n").split("\n")
    except UnicodeDecodeError:
        raise SignError("Unexpected characters in " + path)
    if lines[-1] == "":
        lines.pop()
    if len(lines) != 4:
        raise SignError("Four lines expected in " + path)
    text = signed_text(*lines[:3])
    if not SIGNATURE.fullmatch(lines[3]):
        raise SignError("Invalid signature format")
    key_name = signing_key(text, base64.b64decode(lines[3]))
    if not key_name:
        raise SignError("The signature is not valid")
    print("%s (%s): valid signature of the %s key" % (lines[0], lines[1], key_name))


def main():
    parser = argparse.ArgumentParser(description="Sign the version file of MPC-Kelpie.")
    commands = parser.add_subparsers(dest="command", required=True)
    p = commands.add_parser("create-key", help="create a private key and its public part")
    p.add_argument("key", help="new file, outside the repository")
    p = commands.add_parser("set-keys", help="write the public keys to KelpieUpdateKeys.h")
    p.add_argument("main", help="public part of the main key")
    p.add_argument("backup", help="public part of the backup key")
    p = commands.add_parser("sign", help="write kelpie-version.txt")
    p.add_argument("--key", required=True, help="private key")
    p.add_argument("--tag", required=True, help="tag of the release")
    p.add_argument("installer", help="installer of the release")
    p = commands.add_parser("check", help="check the signature of kelpie-version.txt")
    p.add_argument("file", nargs="?", default=VERSION_FILE)
    args = parser.parse_args()

    if args.command == "create-key":
        create_key(args.key)
    elif args.command == "set-keys":
        set_keys((args.main, args.backup))
    elif args.command == "sign":
        sign(args.key, args.tag, args.installer)
    else:
        check(args.file)


if __name__ == "__main__":
    try:
        main()
    except (SignError, package.PackageError, subprocess.CalledProcessError, OSError) as e:
        sys.exit("ERROR: %s" % e)
