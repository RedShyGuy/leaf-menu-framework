#!/usr/bin/env python3
"""Make the code of the mod for one version of the game (config/<title>/version.json, symbols.txt).

    module.py imports   gives the objects the addresses of the game functions they use
    module.py cro       makes ModuleLeafMenu.cro of the linked module
    module.py ips       makes code.ips of the linked loader, the hooks and the changes

The build calls it (cmake/LeafMenu.cmake).
"""
import argparse
import collections
import hashlib
import json
import struct
import sys

# --- the versions of the game


class Version:
    """config/<title>/version.json"""

    def __init__(self, path):
        with open(path, encoding='utf-8') as file:
            data = json.load(file)
        self.name = data['name']
        # .text, .rodata and .data with .bss of code.bin: (begin, end)
        self.segments = [(int(begin, 16), int(end, 16)) for begin, end in data['segments']]
        # the place of the loader; "replaces": a function that the game never calls and that is overwritten
        patch = data['patch']
        self.patch_address, self.patch_size = int(patch['address'], 16), int(patch['size'], 16)
        self.hooks = [(int(hook['address'], 16), hook['target']) for hook in data['hooks']]
        # single words of code.bin that get another value
        self.changes = [(int(change['address'], 16), int(change['value'], 16)) for change in data['changes']]

    def is_code(self, address):
        begin, end = self.segments[0]
        return begin <= address < end


def load_symbols(paths):
    """symbol -> address (bit 0 is set for a Thumb function)"""
    symbols = {}
    for path in paths:
        with open(path, encoding='utf-8') as file:
            for line in file:
                fields = line.split('#')[0].split()
                if len(fields) == 2:
                    symbols[fields[1]] = int(fields[0].rstrip('!'), 16)
    return symbols


# --- ELF files (32 bit, little endian)
SHT_SYMTAB, SHT_NOBITS, SHT_REL = 2, 8, 9
SHN_UNDEF, SHN_ABS = 0, 0xFFF1

Section = collections.namedtuple('Section', 'name type address size link info data')
Symbol = collections.namedtuple('Symbol', 'name value section')


class Elf:
    def __init__(self, path):
        with open(path, 'rb') as file:
            data = file.read()
        if data[:6] != b'\x7fELF\x01\x01':
            sys.exit(f'{path} is not a 32 bit ELF file')
        table, = struct.unpack_from('<I', data, 0x20)
        entry_size, count, names = struct.unpack_from('<3H', data, 0x2E)
        headers = [struct.unpack_from('<10I', data, table + i * entry_size) for i in range(count)]

        def text(strings, offset):
            begin = headers[strings][4] + offset
            return data[begin:data.index(b'\0', begin)].decode()

        self.sections = [
            Section(text(names, name), kind, address, size, link, info,
                    b'' if kind == SHT_NOBITS else data[offset:offset + size])
            for name, kind, _, address, offset, size, link, info, _, _ in headers]
        self.symbols = []
        for section in self.sections:
            if section.type == SHT_SYMTAB:
                for name, value, _, _, _, index in struct.iter_unpack('<IIIBBH', section.data):
                    self.symbols.append(Symbol(text(section.link, name), value, index))
        self.by_name = {symbol.name: symbol for symbol in self.symbols}

    def section(self, name):
        """(index, section)"""
        return next(((i, s) for i, s in enumerate(self.sections) if s.name == name), (None, None))

    def relocations(self, index):
        """(address, type, symbol) of a section"""
        for section in self.sections:
            if section.type == SHT_REL and section.info == index:
                for address, info in struct.iter_unpack('<II', section.data):
                    yield address, info & 0xFF, self.symbols[info >> 8]


# --- imports: the addresses for the objects

# defined by the linker script
LINKER_SYMBOLS = {'__init_array_start', '__init_array_end'}


def make_imports(args):
    """module: an assembler file. A call goes through a thunk (code.bin is too far away for a branch, and the module can lie
    anywhere); its address word becomes an import from the static module (make_cro). Data is an absolute symbol.
    loader: a linker script with the plain addresses, because the loader is a part of code.bin, and with its place."""
    version = Version(args.version)
    known = load_symbols(args.symbols)
    needed, defined = set(), set()
    for path in args.objects:
        for symbol in Elf(path).symbols:
            (needed if symbol.section == SHN_UNDEF else defined).add(symbol.name)
    needed = sorted(needed - defined - LINKER_SYMBOLS - {''})
    missing = [symbol for symbol in needed if symbol not in known]
    if missing:
        sys.exit(f'{version.name}: these need an address in symbols.txt (README.md, "Functions of the game"):\n    '
                 + '\n    '.join(missing))

    lines = []
    if args.format == 'loader':
        lines.append(f'MEMORY {{ PATCH (rx) : ORIGIN = 0x{version.patch_address:08X}, LENGTH = 0x{version.patch_size:X} }}')
    for symbol in needed:
        address = known[symbol]
        if args.format == 'loader':
            if address & 1 and version.is_code(address):
                sys.exit(f'{symbol} is a Thumb function: the loader cannot call it directly')
            lines.append(f'{symbol} = 0x{address:08X};')
        elif version.is_code(address):
            lines += [f'.section .text.thunk.{symbol}, "ax", %progbits', '.arm', '.align 2', f'.global {symbol}',
                      f'.type {symbol}, %function', f'{symbol}:', '    ldr pc, [pc, #-4]',
                      f'    .word __static_{symbol}', f'.global __static_{symbol}',
                      f'__static_{symbol} = 0x{address:08X}', '']
        else:
            lines += [f'.global {symbol}', f'{symbol} = 0x{address:08X}', '']
    with open(args.output, 'w', encoding='utf-8', newline='\n') as file:
        file.write('\n'.join(lines) + '\n')


# --- cro: a module of the game, in the format and the order of the tables of its own modules. An absolute symbol in a
# relocation is an import from the static module (code.bin) by segment and offset, everything else is an internal relocation

PAGE = 0x1000
HEADER_SIZE = 0x180
SEGMENTS = ('.text', '.rodata', '.data', '.bss')
TEXT, RODATA, DATA, BSS = range(4)
# nn::ro puts the list of exit functions behind .bss (SetUpFunctionList), so the module asks for room for it
FUNCTION_LIST_SIZE = 0x20
CONTROL_OBJECT = b'nnroControlObject_'
# the export trie of a module whose only export is the control object
EXPORT_TRIE = bytes.fromhex('ffff0100000000000000008001800000')
R_ABS32 = 2
ABSOLUTE = (2, 38)          # R_ARM_ABS32, R_ARM_TARGET1
RELATIVE = (3, 28, 29, 40, 42)  # R_ARM_REL32, CALL, JUMP24, V4BX, PREL31: need nothing inside of a segment
V4BX = 40


def tag(segment, offset):
    return offset << 4 | segment


def align(value, alignment):
    return (value + alignment - 1) // alignment * alignment


def static_tag(version, address):
    for segment, (begin, end) in enumerate(version.segments):
        if begin <= address < end:
            return tag(segment, address - begin)
    sys.exit(f'0x{address:08X} is not in code.bin')


class Module:
    def __init__(self, path, version):
        self.version = version
        self.elf = Elf(path)
        self.base, self.size, self.data, self.index = [], [], [], {}
        for number, name in enumerate(SEGMENTS):
            index, section = self.elf.section(name)
            self.base.append(section.address if section else 0)
            self.size.append(section.size if section else 0)
            self.data.append(bytearray(section.data) if section else bytearray())
            if section:
                self.index[index] = number
        self.imports = {}   # address in code.bin -> [(tag, addend)]
        self.internal = []  # (tag, segment, addend)
        for index, number in self.index.items():
            for reloc in self.elf.relocations(index):
                self.add(number, *reloc)

    def symbol(self, name):
        found = self.elf.by_name.get(name)
        if not found:
            sys.exit(f'{name} is missing')
        return tag(TEXT, found.value - self.base[TEXT])

    def add(self, segment, address, kind, symbol):
        offset = address - self.base[segment]
        section = symbol.section
        where = f'{SEGMENTS[segment]}+0x{offset:X} ({symbol.name})'
        if kind == V4BX:
            return
        if kind in RELATIVE:
            if self.index.get(section) != segment:
                sys.exit(f'{where}: a relative reference to another segment')
            return
        if kind not in ABSOLUTE:
            sys.exit(f'{where}: relocation type {kind} is not supported')
        word = struct.unpack_from('<I', self.data[segment], offset)[0]
        struct.pack_into('<I', self.data[segment], offset, 0)
        static = self.elf.by_name.get(f'__static_{symbol.name}')
        if static:
            # the address of a game function (not a call): the real one, not that of its thunk (make_imports). The game
            # compares such addresses, e.g. the states of state::Mode
            address = static.value
            self.imports.setdefault(address, []).append((tag(segment, offset), (word - symbol.value) & 0xFFFFFFFF))
            return
        if section == SHN_ABS:
            address = symbol.value
            self.imports.setdefault(address, []).append((tag(segment, offset), (word - address) & 0xFFFFFFFF))
        elif section in self.index:
            source = self.index[section]
            self.internal.append((tag(segment, offset), source, (word - self.base[source]) & 0xFFFFFFFF))
        elif section == SHN_UNDEF and word == 0:
            return      # a weak symbol that is not there
        else:
            sys.exit(f'{where}: the symbol lies in no segment')

    def build(self, name):
        out = bytearray(HEADER_SIZE)
        assert self.base[TEXT] == HEADER_SIZE
        out += self.data[TEXT]
        rodata = align(len(out), PAGE)
        out += bytes(rodata - len(out)) + self.data[RODATA]
        assert not self.size[RODATA] or self.base[RODATA] == rodata
        out += bytes(align(len(out), PAGE) - len(out))
        code_size = len(out) - HEADER_SIZE
        header = {}

        def table(key, content, count=None, alignment=4):
            out.extend(bytes(align(len(out), alignment) - len(out)))
            header[key] = (len(out), len(content) if count is None else count)
            out.extend(content)

        module_name = name.encode() + b'\0'
        table('name', module_name)
        # (the data segment is known after the tables)
        table('segments', bytes(12 * 5), 5)
        segments = header['segments'][0]
        exports = len(out)
        strings = exports + 8 + len(EXPORT_TRIE)
        table('exports', struct.pack('<II', strings, self.symbol(CONTROL_OBJECT.decode())), 1)
        table('trie', EXPORT_TRIE, 2)
        table('indexed exports', b'', 0)
        table('export strings', CONTROL_OBJECT + b'\0')
        table('import modules', bytes(20), 1)
        relocs, entries = bytearray(), bytearray()
        first = len(out)
        for address, places in sorted(self.imports.items()):
            entries += struct.pack('<II', static_tag(self.version, address), first + len(relocs))
            for i, (target, addend) in enumerate(places):
                relocs += struct.pack('<IBBBBI', target, R_ABS32, i == len(places) - 1, 0, 0, addend)
        table('import relocs', relocs, len(relocs) // 12)
        table('named imports', b'', 0)
        table('indexed imports', b'', 0)
        table('anonymous imports', entries, len(entries) // 8)
        table('import strings', b'|static|\0')
        struct.pack_into('<5I', out, header['import modules'][0], header['import strings'][0],
                         header['indexed imports'][0], 0, header['anonymous imports'][0], len(entries) // 8)
        table('static anonymous symbols', b'', 0)
        internal = b''.join(struct.pack('<IBBBBI', t, R_ABS32, s, 0, 0, a) for t, s, a in self.internal)
        table('internal relocs', internal, len(self.internal))
        table('static relocs', b'', 0)
        table('data', self.data[DATA])
        for i, entry in enumerate(((HEADER_SIZE, self.size[TEXT], TEXT), (rodata, self.size[RODATA], RODATA),
                                   (header['data'][0], self.size[DATA], DATA), (0, self.size[BSS], BSS), (0, 0, 0))):
            struct.pack_into('<III', out, segments + 12 * i, *entry)
        out.extend(b'\xCC' * (align(len(out), PAGE) - len(out)))

        struct.pack_into('<4s7I', out, 0x80, b'CRO0', header['name'][0], 0, 0, len(out), self.size[BSS] + FUNCTION_LIST_SIZE, 0, 0)
        struct.pack_into('<4I', out, 0xA0, *(self.symbol(s) for s in (
            'nnroControlObject_', 'nnroOnLoad_', 'nnroOnExit_', 'nnroOnUnresolved_')))
        order = [(HEADER_SIZE, code_size)] + [header[key] for key in (
            'data', 'name', 'segments', 'exports', 'indexed exports', 'export strings', 'trie', 'import modules',
            'import relocs', 'named imports', 'indexed imports', 'anonymous imports', 'import strings',
            'static anonymous symbols', 'internal relocs', 'static relocs')]
        for i, pair in enumerate(order):
            struct.pack_into('<II', out, 0xB0 + 8 * i, *pair)
        data = header['data'][0]
        for i, (begin, end) in enumerate(((0x80, 0x180), (0x180, 0x180 + code_size), (header['name'][0], data),
                                          (data, data + self.size[DATA]))):
            out[0x20 * i:0x20 * i + 0x20] = hashlib.sha256(out[begin:end]).digest()
        return bytes(out)


def make_cro(args):
    module = Module(args.input, Version(args.version))
    cro = module.build(args.name)
    # (what the loader needs: the file and behind it .data and .bss)
    total = len(cro) + align(module.size[DATA], 8) + module.size[BSS] + FUNCTION_LIST_SIZE
    if total > args.max_size:
        sys.exit(f'the module needs 0x{total:X} bytes, more than the 0x{args.max_size:X} of its memory')
    with open(args.output, 'wb') as file:
        file.write(cro)
    print(f'{args.name}: 0x{total:X} of 0x{args.max_size:X} bytes')


# --- ips: a record is a 3 byte offset, a 2 byte size (both big endian) and the bytes. Luma3DS applies the file to the
# decompressed code.bin

CODE_BASE = 0x00100000
EOF_OFFSET = 0x454F46       # a record at this offset looks like the end of the file


def branch_link(source, target):
    distance = target - (source + 8)
    if not -0x2000000 <= distance < 0x2000000 or distance & 3:
        sys.exit(f'0x{source:08X} cannot call 0x{target:08X}')
    return 0xEB000000 | distance >> 2 & 0xFFFFFF


def record(address, data):
    offset = address - CODE_BASE
    if offset == EOF_OFFSET or not 0 <= offset < 0x1000000 or not 0 < len(data) < 0x10000:
        sys.exit(f'0x{address:08X}: not possible in an IPS file')
    return offset.to_bytes(3, 'big') + len(data).to_bytes(2, 'big') + data


def make_ips(args):
    version = Version(args.version)
    elf = Elf(args.input)
    _, loader = elf.section('.patch')
    changes = [(loader.address, loader.data)]
    for address, name in version.hooks:
        target = elf.by_name.get(name)
        if not target:
            sys.exit(f'{name} is not in the loader')
        changes.append((address, struct.pack('<I', branch_link(address, target.value))))
    changes += [(address, struct.pack('<I', value)) for address, value in version.changes]
    with open(args.output, 'wb') as file:
        file.write(b'PATCH' + b''.join(record(*change) for change in sorted(changes)) + b'EOF')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(required=True)

    def command(name, function):
        result = commands.add_parser(name)
        result.set_defaults(function=function)
        result.add_argument('--version', required=True)
        result.add_argument('--output', required=True)
        return result

    imports = command('imports', make_imports)
    imports.add_argument('--symbols', required=True, action='append', help='can be given more than once')
    imports.add_argument('--format', choices=('module', 'loader'), required=True)
    imports.add_argument('objects', nargs='+')
    cro = command('cro', make_cro)
    cro.add_argument('--name', required=True)
    cro.add_argument('--max-size', type=lambda v: int(v, 0), required=True, help='of the file and .bss in memory')
    cro.add_argument('--input', required=True)
    ips = command('ips', make_ips)
    ips.add_argument('--input', required=True)
    args = parser.parse_args()
    args.function(args)


if __name__ == '__main__':
    main()
