#!/usr/bin/env python3
"""Make the files of the game out of our .json files.

    assets.py messages   the texts (assets/Str) -> .umsbt, in the languages of a version of the game
    assets.py layout     a window (assets/Layout) -> .arc

The build calls it (cmake/LeafMenu.cmake).
"""
import argparse
import json
import pathlib
import re
import struct

# --- messages: {"Label": {"en": "...", "es": "...", "ja": "..."}}. A .umsbt is a table of 6 offsets and sizes and one message
# binary (.msbt) per language, in the order of the version of the game. A language that is missing gets the English text.
# [漢字|かんじ] is a word with its reading above it (ruby). --define NAME=VALUE replaces @NAME@ in the texts.

LANGUAGE_FALLBACK = 'en'
LANGUAGE_MAX = 6
LABEL_GROUPS = 101
# (an attribute block of the game has 11 bytes per message; 0 is the default)
ATTRIBUTE_SIZE = 11
RUBY = re.compile(r'\[([^][|]+)\|([^][|]+)\]')


def ruby_tag(match):
    """the tag of the game for a reading (group 0, index 0): the sizes of both texts, the reading; the word follows"""
    word, reading = match.groups()
    return '\x0E\0\0' + chr(4 + 2 * len(reading)) + chr(2 * len(word)) + chr(2 * len(reading)) + reading + word


def block(magic, content):
    data = struct.pack('<4sI8x', magic, len(content)) + content
    return data + b'\xAB' * (-len(data) % 16)


def label_group(label):
    value = 0
    for char in label.encode('ascii'):
        value = (value * 0x492 + char) & 0xFFFFFFFF
    return value % LABEL_GROUPS


def message_binary(texts):
    """the .msbt of [(label, text)]"""
    groups = [b''] * LABEL_GROUPS
    counts = [0] * LABEL_GROUPS
    for index, (label, _) in enumerate(texts):
        group = label_group(label)
        name = label.encode('ascii')
        groups[group] += bytes([len(name)]) + name + struct.pack('<I', index)
        counts[group] += 1
    offset = 4 + 8 * LABEL_GROUPS
    table = struct.pack('<I', LABEL_GROUPS)
    for count, group in zip(counts, groups):
        table += struct.pack('<II', count, offset)
        offset += len(group)

    strings = [text.encode('utf-16-le') + b'\0\0' for _, text in texts]
    offset = 4 + 4 * len(strings)
    offsets = b''
    for string in strings:
        offsets += struct.pack('<I', offset)
        offset += len(string)
    count = struct.pack('<I', len(texts))
    blocks = (block(b'LBL1', table + b''.join(groups)) +
              block(b'ATR1', count + struct.pack('<I', ATTRIBUTE_SIZE) + bytes(ATTRIBUTE_SIZE * len(texts))) +
              block(b'TXT2', count + offsets + b''.join(strings)))
    # little endian, UTF-16, version 3, 3 blocks
    header = struct.pack('<8sHHBBHHI10x', b'MsgStdBn', 0xFEFF, 0, 1, 3, 3, 0, 0x20 + len(blocks))
    return header + blocks


def message_file(binaries):
    """the .umsbt of the binaries of the languages"""
    table, content = b'', b''
    offset = 8 * LANGUAGE_MAX
    for binary in binaries:
        table += struct.pack('<II', offset + len(content), len(binary))
        content += binary
    return table.ljust(offset, b'\0') + content


def make_messages(args):
    languages = json.loads(args.version.read_text(encoding='utf-8'))['languages']
    messages = json.loads(args.input.read_text(encoding='utf-8'))
    defines = [define.split('=', 1) for define in args.define]

    def text(label, language):
        result = messages[label].get(language) or messages[label][LANGUAGE_FALLBACK]
        for name, value in defines:
            result = result.replace(f'@{name}@', value)
        return RUBY.sub(ruby_tag, result)

    for language in languages:
        missing = [label for label, texts in messages.items() if language not in texts]
        if missing:
            print(f'{args.input}: English instead of "{language}" for {", ".join(missing)}')
    args.output.write_bytes(message_file([message_binary([(label, text(label, language)) for label in messages])
                                          for language in languages]))


# --- layout: the layout (.bclyt) in an archive. It names the textures of the game, it does not contain them. A pane has:
#
#   type          pane (default), picture, text, bounding (touch area), pill (round ends), panel (round corners of "radius")
#   pos, size     relative to the parent, y goes up; base: the point of the pane that lies on pos
#   color         RRGGBB or RRGGBBAA; gradient: the colors at the top and at the bottom
#   fade          the children fade with the pane
#   repeat, step  copies of the pane; # in the names becomes 00, 01...
#
# {"include": "name"} in the place of a pane: the panes and the materials of parts/name.json, which several layouts share.
#
# "materials" are a texture (without .bclim), the colors that its black and white become, wrap and scale.

LAYOUT_VERSION = 0x02020000
WRAP = {'clamp': 0, 'repeat': 1, 'mirror': 2}
LINEAR = 1 << 2
BASE = {'top-left': 0, 'top': 1, 'top-right': 2, 'left': 3, 'center': 4, 'right': 5,
        'bottom-left': 6, 'bottom': 7, 'bottom-right': 8}
FLAG_VISIBLE, FLAG_INHERIT_ALPHA = 1, 2
FILE_ALIGNMENT = 0x80
PANE_KEYS = {'type', 'name', 'pos', 'size', 'base', 'scale', 'rotate', 'alpha', 'visible', 'fade', 'children', 'repeat', 'step'}
OWN_KEYS = {'pane': set(), 'bounding': set(), 'picture': {'material', 'color', 'gradient', 'uv'},
            'pill': {'color', 'gradient'}, 'panel': {'color', 'gradient', 'radius', 'parts'},
            'text': {'font', 'color', 'gradient', 'font_size', 'align', 'char_space', 'line_space'}}


class LayoutError(Exception):
    pass


def name_bytes(name, size):
    data = name.encode('ascii')
    if len(data) > size:
        raise LayoutError(f'the name {name} is longer than {size} characters')
    return data.ljust(size, b'\0')


def read_layout(path):
    """the description of a layout with its parts"""
    source = json.loads(path.read_text(encoding='utf-8'))
    materials = {}

    def expand(panes):
        result = []
        for pane in panes:
            if 'include' in pane:
                part = json.loads((path.parent / 'parts' / (pane['include'] + '.json')).read_text(encoding='utf-8'))
                materials.update(part['materials'])
                result += expand(part['panes'])
            else:
                result.append({**pane, 'children': expand(pane['children'])} if 'children' in pane else pane)
        return result

    source['panes'] = expand(source['panes'])
    source['materials'] = {**materials, **source['materials']}
    return source


def color(text):
    data = bytes.fromhex(text)
    if len(data) == 3:
        data += b'\xff'
    if len(data) != 4:
        raise LayoutError(f'{text} is not a color (RRGGBB or RRGGBBAA)')
    return data


def mix(first, second, rate):
    return bytes(round(a + (b - a) * rate) for a, b in zip(color(first), color(second))).hex()


def layout_block(kind, body):
    body += b'\0' * (-len(body) % 4)
    return kind.encode() + struct.pack('<I', len(body) + 8) + body


def name_list(kind, names):
    offsets, strings = [], b''
    for name in names:
        offsets.append(4 * len(names) + len(strings))
        strings += name.encode('ascii') + b'\0'
    return layout_block(kind, struct.pack(f'<HH{len(names)}I', len(names), 0, *offsets) + strings)


class Builder:
    def __init__(self, source):
        self.source, self.blocks = source, []
        self.textures, self.fonts, self.materials, self.names = [], [], [], set()
        self.descriptions = dict(source['materials'])
        # what pills and panels are made of (the texture of the cap is a whole circle)
        self.descriptions['$cap'] = {'texture': source['pill']['cap'], 'black': 'FFFFFF00', 'white': 'FFFFFFFF',
                                     'wrap': ['mirror', 'mirror']}
        self.descriptions['$fill'] = {'texture': source['pill']['fill'], 'black': 'FFFFFF00', 'white': 'FFFFFFFF'}

    @staticmethod
    def index(entries, entry):
        if entry not in entries:
            entries.append(entry)
        return entries.index(entry)

    def material(self, name, pane_name):
        """a material of its own for every pane, like in the layouts of the game (they can be animated)"""
        if name == '$text':
            colors, flags, parts = [bytes(4)] + [b'\xff' * 4] * 6, 0, b''
        else:
            if name not in self.descriptions:
                raise LayoutError(f'{pane_name}: no material {name}')
            source = self.descriptions[name]
            colors = [color(source.get('black', '00000000')), color(source.get('white', 'FFFFFFFF'))] + [b'\xff' * 4] * 5
            wrap = [WRAP[mode] | LINEAR for mode in source.get('wrap', ['clamp', 'clamp'])]
            # one texture, one texture SRT, one texture coordinate generator
            flags = 1 | 1 << 2 | 1 << 4
            parts = struct.pack('<HBB', self.index(self.textures, source['texture'] + '.bclim'), *wrap)
            parts += struct.pack('<5f', *source.get('translate', (0, 0)), 0, *source.get('scale', (1, 1))) + bytes(4)
        self.materials.append(name_bytes(pane_name, 20) + b''.join(colors) + struct.pack('<I', flags) + parts)
        return len(self.materials) - 1

    def pane(self, pane, index=None):
        kind = pane.get('type', 'pane')
        if kind not in OWN_KEYS:
            raise LayoutError(f'no pane type {kind}')
        unknown = set(pane) - PANE_KEYS - OWN_KEYS[kind]
        if unknown:
            raise LayoutError(f'{pane["name"]}: unknown {", ".join(sorted(unknown))}')
        if 'repeat' in pane:
            step = pane.get('step', (0, 0))
            for i in range(pane['repeat']):
                copy = {key: value for key, value in pane.items() if key not in ('repeat', 'step')}
                x, y = pane.get('pos', (0, 0))
                copy['pos'] = x + i * step[0], y + i * step[1]
                self.pane(copy, i)
            return
        name = pane['name'] if index is None else pane['name'].replace('#', f'{index:02}')
        if name in self.names:
            raise LayoutError(f'two panes have the name {name}')
        self.names.add(name)
        children = pane.get('children', [])
        size = pane.get('size', (0, 0))
        base = BASE[pane.get('base', 'center')]
        flags = (FLAG_VISIBLE if pane.get('visible', True) else 0) | (FLAG_INHERIT_ALPHA if pane.get('fade') else 0)
        body = struct.pack('<4B', flags, base, pane.get('alpha', 255), 0) + name_bytes(name, 16) + bytes(8)
        body += struct.pack('<10f', *pane.get('pos', (0, 0)), 0, 0, 0, pane.get('rotate', 0), *pane.get('scale', (1, 1)), *size)
        top, bottom = pane.get('gradient', [pane.get('color', 'FFFFFFFF')] * 2)

        if kind == 'picture':
            u0, v0, u1, v1 = pane.get('uv', (0, 0, 1, 1))
            body += color(top) * 2 + color(bottom) * 2 + struct.pack('<HBB', self.material(pane['material'], name), 1, 0)
            body += struct.pack('<8f', u0, v0, u1, v0, u0, v1, u1, v1)
            self.blocks.append(layout_block('pic1', body))
        elif kind == 'text':
            font = self.index(self.fonts, pane.get('font', self.source['font']) + '.bcfnt')
            align = BASE[pane.get('align', 'left')]
            body += struct.pack('<4HBBxxI', 0, 0, self.material('$text', name), font, align, 0, 0x74)
            body += color(top) + color(bottom)
            body += struct.pack('<4f', *pane['font_size'], pane.get('char_space', 0), pane.get('line_space', 0))
            self.blocks.append(layout_block('txt1', body))
        elif kind == 'bounding':
            self.blocks.append(layout_block('bnd1', body))
        else:
            self.blocks.append(layout_block('pan1', body))
            if kind == 'pill':
                if base != BASE['center']:
                    raise LayoutError(f'{name}: a pill has its position in the center')
                width, height = size
                cap = height / 2
                look = {'gradient': [top, bottom]}
                middle = width / 2 - cap / 2
                children = [
                    {'type': 'picture', 'name': name + '_L', 'material': '$cap', 'pos': (-middle, 0),
                     'size': (cap, height), 'uv': (0, 0, 0.5, 1), **look},
                    {'type': 'picture', 'name': name + '_C', 'material': '$fill', 'size': (width - 2 * cap, height), **look},
                    {'type': 'picture', 'name': name + '_R', 'material': '$cap', 'pos': (middle, 0),
                     'size': (cap, height), 'uv': (0.5, 0, 1, 1), **look},
                ] + children
            elif kind == 'panel':
                children = self.panel_parts(name, base, size, pane['radius'], top, bottom, pane.get('parts', 'TCB')) + children
        if children:
            self.blocks.append(layout_block('pas1', b''))
            for child in children:
                self.pane(child, index)
            self.blocks.append(layout_block('pae1', b''))

    def panel_parts(self, name, base, size, radius, top, bottom, shown):
        """a box with round corners: a strip with two corners above (T) and below (B), and the middle (C); parts that are
        behind something else can be left out"""
        if base != BASE['center']:
            raise LayoutError(f'{name}: a panel has its position in the center')
        width, height = size
        rate = radius / height
        upper, lower = mix(top, bottom, rate), mix(top, bottom, 1 - rate)
        x, y = (width - radius) / 2, (height - radius) / 2
        parts = [{'type': 'picture', 'name': name + '_C', 'material': '$fill', 'size': (width, height - 2 * radius),
                  'gradient': [upper, lower]}] if 'C' in shown else []
        for part, sign, v, look in (('T', 1, 0, [top, upper]), ('B', -1, 0.5, [lower, bottom])):
            if part not in shown:
                continue
            parts += [
                {'type': 'picture', 'name': f'{name}_{part}L', 'material': '$cap', 'pos': (-x, sign * y),
                 'size': (radius, radius), 'uv': (0, v, 0.5, v + 0.5), 'gradient': look},
                {'type': 'picture', 'name': f'{name}_{part}C', 'material': '$fill', 'pos': (0, sign * y),
                 'size': (width - 2 * radius, radius), 'gradient': look},
                {'type': 'picture', 'name': f'{name}_{part}R', 'material': '$cap', 'pos': (x, sign * y),
                 'size': (radius, radius), 'uv': (0.5, v, 1, v + 0.5), 'gradient': look},
            ]
        return parts

    def build(self):
        size = self.source['size']
        self.pane({'name': 'RootPane', 'size': size, 'children': self.source['panes']})
        offset = 0xC + 4 * len(self.materials)
        offsets = []
        for data in self.materials:
            offsets.append(offset)
            offset += len(data)
        count = len(self.materials)
        head = [layout_block('lyt1', struct.pack('<4B2f', 1, 0, 0, 0, *size)), name_list('txl1', self.textures),
                name_list('fnl1', self.fonts),
                layout_block('mat1', struct.pack(f'<HH{count}I', count, 0, *offsets) + b''.join(self.materials))]
        blocks = head + self.blocks + [layout_block('grp1', name_bytes('RootGroup', 16) + bytes(4))]
        body = b''.join(blocks)
        return struct.pack('<4sHHIII', b'CLYT', 0xFEFF, 0x14, LAYOUT_VERSION, 0x14 + len(body), len(blocks)) + body


def archive(directories):
    """a DARC archive of {directory: {file: data}}"""
    entries = [['', True, 0, 0], ['.', True, 0, 0]]
    files = []
    for directory, content in sorted(directories.items()):
        entry = [directory, True, 1, 0]
        entries.append(entry)
        for name, data in sorted(content.items()):
            files.append((len(entries), data))
            entries.append([name, False, 0, len(data)])
        entry[3] = len(entries)
    entries[0][3] = entries[1][3] = len(entries)
    names, name_offsets = b'', []
    for name, *_ in entries:
        name_offsets.append(len(names))
        names += name.encode('utf-16-le') + b'\0\0'
    table_size = 12 * len(entries) + len(names)
    offset = start = -(-(0x1C + table_size) // FILE_ALIGNMENT) * FILE_ALIGNMENT
    body = b''
    for index, data in files:
        padding = -len(body) % FILE_ALIGNMENT
        body += bytes(padding)
        entries[index][2] = start + len(body)
        body += data
    table = b''.join(struct.pack('<3I', name | is_dir << 24, first, second)
                     for name, (_, is_dir, first, second) in zip(name_offsets, entries))
    out = struct.pack('<4sHHIIIII', b'darc', 0xFEFF, 0x1C, 0x01000000, start + len(body), 0x1C, table_size, offset)
    return (out + table + names).ljust(start, b'\0') + body


def make_layout(args):
    try:
        layout = Builder(read_layout(args.input)).build()
    except LayoutError as error:
        raise SystemExit(f'{args.input}: {error}')
    args.output.write_bytes(archive({'blyt': {args.input.stem + '.bclyt': layout}}))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(required=True)
    for name, function in (('messages', make_messages), ('layout', make_layout)):
        command = commands.add_parser(name)
        command.set_defaults(function=function)
        command.add_argument('--input', type=pathlib.Path, required=True)
        command.add_argument('--output', type=pathlib.Path, required=True)
        if function is make_messages:
            command.add_argument('--version', type=pathlib.Path, required=True, help='config/<title>/version.json')
            command.add_argument('--define', action='append', default=[], metavar='NAME=VALUE')
    args = parser.parse_args()
    args.function(args)


if __name__ == '__main__':
    main()
