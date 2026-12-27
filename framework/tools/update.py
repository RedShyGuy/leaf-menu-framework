#!/usr/bin/env python3
"""The updates of a project (leaf_add_menu with UPDATE_REPOSITORY, README.md).

    update.py source   makes the .cpp that tells the menu where to look for updates, and the public key of the releases
    update.py pack     makes update-<title>.bin, the signed file of a release for one version of the game

The build calls it (cmake/LeafMenu.cmake).
"""
import argparse
import base64
import hashlib
import pathlib
import re
import struct
import sys

# --- RSA keys with 2048 bits, as openssl writes them (.pem)
KEY_SIZE = 256
EXPONENT = 65537
INTEGER, BIT_STRING, OCTET_STRING, SEQUENCE = 0x02, 0x03, 0x04, 0x30
# the head of a SHA-256 hash in a signature (PKCS #1 v1.5)
SHA256_HEAD = bytes.fromhex('3031300d060960864801650304020105000420')


def read_der(data):
    """the entries of a sequence: [(tag, content)]"""
    entries, i = [], 0
    while i < len(data):
        tag, size = data[i], data[i + 1]
        i += 2
        if size & 0x80:
            count = size & 0x7F
            size = int.from_bytes(data[i:i + count], 'big')
            i += count
        entries.append((tag, data[i:i + size]))
        i += size
    return entries


def read_key(path, kind):
    """the numbers of a key; kind: PUBLIC (n, e) or PRIVATE (0, n, e, d, ...)"""
    text = pathlib.Path(path).read_text(encoding='ascii')
    match = re.search(rf'-----BEGIN (RSA )?{kind} KEY-----(.+?)-----END', text, re.DOTALL)
    if not match:
        sys.exit(f'{path} is not a {kind.lower()} RSA key without a password (.pem)')
    entries = read_der(read_der(base64.b64decode(match[2]))[0][1])
    if not match[1]:
        # (the key lies in the last entry, behind the name of its kind)
        tag, content = next(entry for entry in entries if entry[0] in (BIT_STRING, OCTET_STRING))
        entries = read_der(read_der(content[1:] if tag == BIT_STRING else content)[0][1])
    numbers = [int.from_bytes(content, 'big') for tag, content in entries if tag == INTEGER]
    n, e = numbers[:2] if kind == 'PUBLIC' else numbers[1:3]
    if n.bit_length() != 8 * KEY_SIZE or e != EXPONENT:
        sys.exit(f'{path}: an RSA key with {8 * KEY_SIZE} bits and the exponent {EXPONENT} is needed')
    return numbers


def signature_number(data):
    """what the signature of data is, before the private key"""
    end = SHA256_HEAD + hashlib.sha256(data).digest()
    return int.from_bytes(b'\0\1' + b'\xff' * (KEY_SIZE - 3 - len(end)) + b'\0' + end, 'big')


def sign(data, private_key, public_key):
    _, n, e, d = read_key(private_key, 'PRIVATE')[:4]
    if [n, e] != read_key(public_key, 'PUBLIC')[:2]:
        sys.exit(f'{private_key} does not belong to {public_key}: no menu would take the update')
    signature = pow(signature_number(data), d, n)
    assert pow(signature, e, n) == signature_number(data)
    return signature.to_bytes(KEY_SIZE, 'big')


# --- source

SOURCE = '''// made by tools/update.py
#include "update/dUpdate.h"

namespace leaf {{
namespace update {{
{body}}} // namespace update
}} // namespace leaf
'''
SOURCE_NONE = '''void Update() {}
'''
SOURCE_RUN = '''namespace {{
const Source SOURCE = {{
    "{repository}",
    "{version}",
    {{
{key}
    }},
}};
}} // namespace

void Update()
{{
    Run(SOURCE);
}}
'''


def check_version(version):
    """the menu compares these numbers (IsNewer in dUpdatePack.cpp)"""
    if not re.fullmatch(r'\d{1,3}\.\d{1,3}\.\d{1,3}', version):
        sys.exit(f'{version}: a project with updates needs a version like 1.2.3')


def make_source(args):
    body = SOURCE_NONE
    if args.repository:
        check_version(args.project_version)
        if not re.fullmatch(r'[\w.-]{1,39}/[\w.-]{1,100}', args.repository, re.ASCII):
            sys.exit(f'{args.repository} is not the name of a repository on GitHub (owner/name)')
        key = read_key(args.key, 'PUBLIC')[0].to_bytes(KEY_SIZE, 'big')
        lines = [' ' * 8 + ' '.join(f'0x{byte:02X},' for byte in key[i:i + 16]) for i in range(0, KEY_SIZE, 16)]
        body = SOURCE_RUN.format(repository=args.repository, version=args.project_version, key='\n'.join(lines))
    pathlib.Path(args.output).write_text(SOURCE.format(body=body), encoding='ascii', newline='\n')


# --- pack: the format is in module/include/update/dUpdatePack.h
MAGIC, FORMAT = b'LEFP', 1
VERSION_SIZE, TITLE_ID_LENGTH, PATH_SIZE, FILE_MAX = 16, 16, 92, 64
# it comes last, because the menu puts it in its place last (dUpdateFiles.h)
MODULE = 'romfs/ModuleLeafMenu.cro'


def make_pack(args):
    check_version(args.project_version)
    folder = pathlib.Path(args.folder)
    title = folder.name
    paths = sorted((pathlib.Path(file).relative_to(folder).as_posix() for file in args.files), key=lambda p: (p == MODULE, p))
    if paths[-1] != MODULE or len(paths) > FILE_MAX or len(title) != TITLE_ID_LENGTH:
        sys.exit(f'{folder}: these are not the files of a menu')
    table, content = b'', b''
    for path in paths:
        name = path.encode('ascii')
        if len(name) >= PATH_SIZE or not re.fullmatch(rb'[\w./-]+', name) or b'..' in name:
            sys.exit(f'{path}: the menu does not take such a path')
        data = (folder / path).read_bytes()
        table += struct.pack(f'<{PATH_SIZE}sI32s', name, len(data), hashlib.sha256(data).digest())
        content += data
    head = struct.pack(f'<4sI{VERSION_SIZE}s{TITLE_ID_LENGTH}sII', MAGIC, FORMAT, args.project_version.encode(), title.encode(),
                       len(paths), len(content)) + table
    pathlib.Path(args.output).write_bytes(head + sign(head, args.signing_key, args.key) + content)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(required=True)

    def command(name, function):
        result = commands.add_parser(name)
        result.set_defaults(function=function)
        result.add_argument('--project-version', required=True)
        result.add_argument('--key', help='the public key (.pem)')
        result.add_argument('--output', required=True)
        return result

    source = command('source', make_source)
    source.add_argument('--repository', help='owner/name on GitHub; without it there are no updates')
    pack = command('pack', make_pack)
    pack.add_argument('--signing-key', required=True, help='the private key (.pem)')
    pack.add_argument('--folder', required=True, help='luma/titles/<title>')
    pack.add_argument('files', nargs='+')
    args = parser.parse_args()
    args.function(args)


if __name__ == '__main__':
    main()
