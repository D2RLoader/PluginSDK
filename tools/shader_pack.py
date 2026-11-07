#!/usr/bin/env python3
"""Pack custom pixel shaders into a D2RLoader shader file.

A custom character shader is the file data/hd/shaders/ps_<name>.bin. It has the
same options and the same number of permutations as the native ps_models_p.bin,
because D2RLoader checks every permutation. This tool builds such a file from
the native file and from shaders that fxc compiled. It needs Python 3 (tested
with 3.12) on 64-bit Windows. It uses no module that is not in Python, but it
calls d3dcompiler_47.dll from Windows.

Example:

    fxc /nologo /T ps_5_0 /E main /O3 /Fo shader.cso shader.hlsl
    python shader_pack.py pack ps_models_p.bin ps_my_shader.bin --block 104=shader.cso --keep 130

Commands:

    info NATIVE [PERM ...]
        Print the options of the native file. Print the number of each PERM.
    pack NATIVE OUTPUT [--block PERM=FILE ...] [--keep PERM ... | --keep all]
        Write a shader file. Use --block for each permutation that has your own
        shader. FILE is the output of fxc, with its reflection data. Use --keep
        for each other permutation that your materials use, for example the alpha
        blend pass. A kept permutation uses the exact native block. A permutation
        that you do not name gets a small native block of another permutation.
        That block only passes the check of D2RLoader. A material that uses such
        a permutation draws wrong. --keep all keeps every other permutation. The
        file is then as large as the native file (12 MB).
    check NATIVE FILE
        Check a shader file against the native file.

NATIVE is the native data/hd/shaders/ps_models_p.bin of the game version that
you target. PERM is a permutation number, or option values such as
COLOR_VARIANT=1,FRESNEL=1. An option that is not named has its first value.

The check covers the main rules of D2RLoader: the same version, format, and
options as the native file, one valid block for each permutation, and for each
permutation the same shader model and signatures as the native block and no
register (t, s, b, or u) that the native block does not use. D2RLoader checks
the whole file again when it loads it, and it writes the reason in
d2rloader.log when it refuses the file.
"""

import argparse
import ctypes as c
from dataclasses import dataclass, field
from pathlib import Path
import struct
import sys


CONTAINERS = {b'SHAD', b'SYM[', b'SHMD', b'PRM['}  # The chunks that hold other chunks.
CHUNK_HEADER = struct.Struct('<4s4s5I')  # Tag, id, element count, element size, header size, data start, chunk size.
UINT32 = 0xFFFFFFFF  # Also the element size of a chunk that holds other chunks.
TAG_MINIMUM = 0x20202041  # The game accepts a tag when (tag - this) is at most TAG_RANGE.
TAG_RANGE = 0x5A5A5A39
FILE_VERSION = 3  # The element count field of the root chunk.
BLOCK_HEADER_SIZE = 0x38
BLOCK_VERSION = 3  # The first field of a block header.
DXBC_OFFSET_FIELD = 0x34  # The offset of the DXBC counts from this field.
MASK_FIELDS = (('u', 0x08, 8), ('t', 0x10, 16), ('s', 0x20, 8), ('b', 0x28, 8))  # Name, offset, and size of each register mask.
MAX_PERMUTATIONS = 65536
PROGRAM_TOKEN_MASK = 0xFFFF00FF  # The shader type and shader model in the first token of the code.
SIGNATURE_ROW_SIZE = 24


class ShaderFileError(ValueError):
	"""A file breaks a rule of the check."""


@dataclass
class Chunk:
	tag: bytes
	ident: bytes
	count: int  # The element count field. The root chunk holds the file version here.
	element_size: int
	header_size: int
	extra: bytes  # The bytes between the 28-byte header and the data start.
	payload: bytes = b''
	children: list = field(default_factory=list)

	def child(self, tag):
		return next(item for item in self.children if item.tag == tag)


def u32(data, offset):
	return struct.unpack_from('<I', data, offset)[0]


# Read and write chunk files.

def parse_chunks(data, start, end):
	chunks = []
	offset = start
	while offset < end:
		if end - offset <= CHUNK_HEADER.size:
			raise ShaderFileError(f'the chunk at byte {offset} is cut off')

		tag, ident, count, element_size, header_size, data_start, size = CHUNK_HEADER.unpack_from(data, offset)
		if (u32(tag, 0) - TAG_MINIMUM) & UINT32 > TAG_RANGE:
			raise ShaderFileError(f'the chunk at byte {offset} has an invalid tag')

		if header_size < CHUNK_HEADER.size or header_size > data_start or data_start > size or size > end - offset:
			raise ShaderFileError(f'the chunk {tag!r} at byte {offset} has an invalid size')

		if element_size not in (0, UINT32) and ((count * element_size + 3) & UINT32 & ~3) != size - data_start:
			raise ShaderFileError(f'the chunk {tag!r} at byte {offset} has a data size that does not match its element count')

		chunk = Chunk(tag, ident, count, element_size, header_size, data[offset + CHUNK_HEADER.size: offset + data_start])
		if tag in CONTAINERS:
			chunk.children = parse_chunks(data, offset + data_start, offset + size)
		else:
			chunk.payload = data[offset + data_start: offset + size]

		chunks.append(chunk)
		offset += size
	return chunks


def chunk_bytes(chunk, extra, body):
	"""Return a chunk: its header, the extra header data, and the body."""
	data_start = CHUNK_HEADER.size + len(extra)
	header = CHUNK_HEADER.pack(chunk.tag, chunk.ident, chunk.count, chunk.element_size, chunk.header_size, data_start, data_start + len(body))
	return header + extra + body


def block_chunk(template, payload):
	"""Return the bytes of a "BTCD" chunk that holds `payload`. `template` is a "BTCD" chunk of the native file."""
	if len(payload) % 4 != 0:
		raise ValueError('A shader block must have a size that is a multiple of 4.')

	chunk = Chunk(b'BTCD', template.ident, template.count, len(payload), template.header_size, template.extra)
	return chunk_bytes(chunk, chunk.extra, payload)


def read(data):
	"""Parse a shader file. Return the "SHAD" chunk."""
	chunks = parse_chunks(data, 0, len(data))
	if len(chunks) != 1 or chunks[0].tag != b'SHAD':
		raise ShaderFileError('the file is not a shader file')

	root = chunks[0]
	if root.count != FILE_VERSION:
		raise ShaderFileError(f'the file has version {root.count}, but this tool knows only version {FILE_VERSION}')

	for tag in (b'TXT[', b'SYM[', b'SHMD'):
		if sum(item.tag == tag for item in root.children) != 1:
			raise ShaderFileError('the root chunk must hold one TXT[, one SYM[, and one SHMD chunk')
	return root


def strings(root):
	text = root.child(b'TXT[')
	offsets = struct.unpack(f'<{len(text.extra) // 4}I', text.extra)
	return [text.payload[offset: text.payload.index(b'\0', offset)].decode('latin1') for offset in offsets]


def options(root):
	"""Return [(option name, [value names])] in file order."""
	names = strings(root)
	result = []
	for symbol in root.child(b'SYM[').children:
		if symbol.tag != b'SYM ' or symbol.element_size != 4 or symbol.count == 0:
			raise ShaderFileError('the SYM[ chunk must hold only options that have values')

		values = struct.unpack(f'<{symbol.count}I', symbol.payload)
		result.append((names[u32(symbol.ident, 0)], [names[value] for value in values]))
	return result


def index_chunk(root):
	"""Return the "PRM[" chunk of the single "SHMD" chunk of a file."""
	formats = root.child(b'SHMD').children
	if len(formats) != 1 or formats[0].tag != b'PRM[':
		raise ShaderFileError('the SHMD chunk must hold one PRM[ chunk')
	return formats[0]


def permutation_blocks(root):
	"""Return the "BTCD" chunk of each permutation, in permutation order. Two permutations can have the same chunk."""
	index = index_chunk(root)
	starts, position = {}, 0
	for block in index.children:
		if block.tag != b'BTCD':
			raise ShaderFileError('the PRM[ chunk must hold only BTCD chunks')

		starts[position] = block
		position += CHUNK_HEADER.size + len(block.extra) + len(block.payload)

	if len(index.extra) % 4 != 0:
		raise ShaderFileError('the permutation index has a damaged size')

	offsets = struct.unpack(f'<{len(index.extra) // 4}I', index.extra)
	missing = [number for number, offset in enumerate(offsets) if offset not in starts]
	if missing:
		raise ShaderFileError(f'permutation {missing[0]} does not point to the start of a shader block')
	return [starts[offset] for offset in offsets]


def write_shared(root, payloads, index):
	"""Return the bytes of a shader file with the strings and options of `root`.

	`payloads` are the distinct block payloads. `index` has one entry for each
	permutation: the number of the payload that the permutation uses. Each
	payload is written one time, and the entries of the table share it.
	"""
	prm = index_chunk(root)
	parts = [block_chunk(prm.children[0], payload) for payload in payloads]
	starts = [0]
	for part in parts[:-1]:
		starts.append(starts[-1] + len(part))

	table = struct.pack(f'<{len(index)}I', *(starts[number] for number in index))
	prm_bytes = chunk_bytes(prm, table, b''.join(parts))
	shmd = root.child(b'SHMD')
	body = b''.join(chunk_bytes(shmd, shmd.extra, prm_bytes) if item is shmd else serialize(item) for item in root.children)
	return chunk_bytes(root, root.extra, body)


def serialize(chunk):
	"""Return the bytes of a chunk of the native file, as the file holds it."""
	if chunk.tag not in CONTAINERS:
		return chunk_bytes(chunk, chunk.extra, chunk.payload)

	parts = [serialize(item) for item in chunk.children]
	extra = chunk.extra
	if chunk.tag == b'PRM[':
		offsets, position = [], 0
		for part in parts:
			offsets.append(position)
			position += len(part)
		extra = struct.pack(f'<{len(offsets)}I', *offsets)
	return chunk_bytes(chunk, extra, b''.join(parts))


# Permutations.

def permutation_total(option_list):
	total = 1
	for _, values in option_list:
		total *= len(values)
	return total


def describe(option_list, number):
	"""Return the option values of a permutation as text, for example `MATERIAL_THRESHOLD=0 ALPHA_THRESHOLD=0 ...`."""
	text = []
	for name, values in option_list:
		text.append(f'{name}={values[number % len(values)]}')
		number //= len(values)
	return ' '.join(text)


def parse_permutation(option_list, text):
	"""Return the permutation number of `text`: a number, or NAME=value pairs separated by commas. The first option has stride 1."""
	total = permutation_total(option_list)
	if text.isdigit():
		if int(text) >= total:
			raise ValueError(f'The file has {total} permutations, but the permutation {text} was asked for.')
		return int(text)

	chosen = {}
	for item in text.split(','):
		name, equals, value = item.partition('=')
		match = next((values for option, values in option_list if option == name), None)
		if not equals or match is None or value not in match:
			raise ValueError(f'"{item}" is not an option and one of its values. Use a permutation number, or pairs such as COLOR_VARIANT=1.')

		chosen[name] = match.index(value)

	number, stride = 0, 1
	for name, values in option_list:
		number += chosen.get(name, 0) * stride
		stride *= len(values)
	return number


# Read a block.

def block_masks(payload):
	return {name: int.from_bytes(payload[at: at + width], 'little') for name, at, width in MASK_FIELDS}


def dxbc_parts(dxbc):
	"""Return {tag: bytes} of the parts of a DXBC container. The first part of a tag wins."""
	if len(dxbc) < 32 or dxbc[:4] != b'DXBC' or u32(dxbc, 24) != len(dxbc):
		raise ShaderFileError('does not hold valid DXBC shader code')

	count = u32(dxbc, 28)
	if count > (len(dxbc) - 32) // 4:
		raise ShaderFileError('does not hold valid DXBC shader code')

	parts = {}
	for number in range(count):
		offset = u32(dxbc, 32 + 4 * number)
		if offset > len(dxbc) - 8 or u32(dxbc, offset + 4) > len(dxbc) - offset - 8:
			raise ShaderFileError('does not hold valid DXBC shader code')

		parts.setdefault(dxbc[offset: offset + 4], dxbc[offset + 8: offset + 8 + u32(dxbc, offset + 4)])
	return parts


def dxbc_of(payload):
	if len(payload) < BLOCK_HEADER_SIZE:
		raise ShaderFileError('is too small')

	version = u32(payload, 0)
	if version != BLOCK_VERSION:
		raise ShaderFileError(f'has header version {version}, expected {BLOCK_VERSION}')

	size, relative = struct.unpack_from('<Ii', payload, 0x30)
	start = DXBC_OFFSET_FIELD + relative
	if start < BLOCK_HEADER_SIZE or start > len(payload) or size > len(payload) - start:
		raise ShaderFileError('has a shader offset or size outside the block')
	return payload[start: start + size]


def signature(part):
	"""Return the elements of an ISGN or OSGN part: the name and the fields up to the component mask. The used-component byte is left out."""
	if len(part) < 8 or u32(part, 0) > (len(part) - 8) // SIGNATURE_ROW_SIZE:
		raise ShaderFileError('has a damaged input or output signature')

	rows = []
	for number in range(u32(part, 0)):
		row = 8 + number * SIGNATURE_ROW_SIZE
		name_at = u32(part, row)
		end = part.find(b'\0', name_at) if name_at < len(part) else -1
		if end < 0:
			raise ShaderFileError('has a damaged input or output signature')

		rows.append((part[name_at: end], part[row + 4: row + 21]))
	return rows


@dataclass
class Block:
	masks: dict
	program: int  # The shader type and shader model.
	signatures: list


def read_block(payload):
	parts = dxbc_parts(dxbc_of(payload))
	if b'ISGN' not in parts or b'OSGN' not in parts:
		raise ShaderFileError('has no ISGN or OSGN signature')

	code = parts.get(b'SHEX', parts.get(b'SHDR'))
	if code is None:
		raise ShaderFileError('has no shader code')

	if len(code) < 8 or u32(code, 4) * 4 > len(code):
		raise ShaderFileError('has damaged shader code')
	return Block(block_masks(payload), u32(code, 0) & PROGRAM_TOKEN_MASK, [signature(parts[b'ISGN']), signature(parts[b'OSGN'])])


@dataclass
class Layout:
	version: int
	format_id: bytes
	options: list
	blocks: list  # One Block for each permutation.


def read_layout(data):
	"""Read the layout of a shader file (bytes). Raise ShaderFileError when the file breaks a rule."""
	try:
		root = read(data)
		option_list = options(root)
		total = permutation_total(option_list)
		if total > MAX_PERMUTATIONS:
			raise ShaderFileError('the options make too many permutations')

		chunks = permutation_blocks(root)
		if len(chunks) != total:
			raise ShaderFileError(f'the permutation index has {len(chunks)} entries, but the options make {total} permutations')

		cache, blocks = {}, []
		for number, chunk in enumerate(chunks):
			if id(chunk) not in cache:
				try:
					cache[id(chunk)] = read_block(chunk.payload)
				except ShaderFileError as error:
					raise ShaderFileError(f'permutation {number} {error}') from error

			blocks.append(cache[id(chunk)])
		return Layout(root.count, root.child(b'SHMD').ident, option_list, blocks)
	except ShaderFileError:
		raise
	except (struct.error, IndexError, ValueError, StopIteration) as error:
		raise ShaderFileError('the file is damaged') from error


def extra_register(masks, native):
	"""Return the first register that `masks` uses and `native` does not, for example "t20", or None."""
	for kind in ('t', 's', 'b', 'u'):
		extra = masks[kind] & ~native[kind]
		if extra:
			return f'{kind}{(extra & -extra).bit_length() - 1}'
	return None


def check(native, data):
	"""Check that `data` can replace the shader file `native` (both bytes). Raise ShaderFileError with one reason when it cannot."""
	reference, candidate = read_layout(native), read_layout(data)
	if candidate.version != reference.version:
		raise ShaderFileError(f'the file has version {candidate.version}, expected {reference.version}')

	if candidate.format_id != reference.format_id:
		raise ShaderFileError('the file has another shader format than the native file')

	if candidate.options != reference.options:
		raise ShaderFileError('the options differ from the options of the native shader')

	for number, (block, original) in enumerate(zip(candidate.blocks, reference.blocks)):
		where = f'permutation {number} ({describe(reference.options, number)})'
		if block.program != original.program:
			raise ShaderFileError(f'{where} uses another shader type or shader model')

		if block.signatures != original.signatures:
			raise ShaderFileError(f'{where} has other inputs or outputs than the native shader')

		extra = extra_register(block.masks, original.masks)
		if extra is not None:
			raise ShaderFileError(f'{where} uses register {extra}, which the native shader does not use there')
	return candidate


# d3dcompiler_47 access (ctypes). Reflection needs the full fxc output. The packed DXBC is stripped like the native ones.

class Guid(c.Structure):
	_fields_ = [('a', c.c_uint32), ('b', c.c_uint16), ('c', c.c_uint16), ('d', c.c_ubyte * 8)]


class ShaderDesc(c.Structure):
	_fields_ = [('Version', c.c_uint32), ('Creator', c.c_char_p), ('Flags', c.c_uint32), ('ConstantBuffers', c.c_uint32), ('BoundResources', c.c_uint32), ('Rest', c.c_uint32 * 64)]


class BindDesc(c.Structure):
	_fields_ = [('Name', c.c_char_p), ('Type', c.c_uint32), ('BindPoint', c.c_uint32), ('BindCount', c.c_uint32), ('Flags', c.c_uint32), ('ReturnType', c.c_uint32), ('Dimension', c.c_uint32), ('NumSamples', c.c_uint32)]


IID_SHADER_REFLECTION = Guid(0x8D536CA1, 0x0CCA, 0x4956, (c.c_ubyte * 8)(0xA8, 0x37, 0x78, 0x69, 0x63, 0x75, 0x55, 0x84))
REGISTER_CLASS = {0: 'b', 1: 't', 2: 't', 3: 's', 5: 't', 7: 't', 4: 'u', 6: 'u', 8: 'u', 9: 'u', 10: 'u', 11: 'u'}  # D3D_SHADER_INPUT_TYPE to a register class.
STRIP_ALL = 0x1 | 0x2 | 0x4 | 0x8  # Reflection, debug data, test data, and private data.


def compiler():
	if sys.platform != 'win32':
		raise OSError('This tool needs Windows, because it uses d3dcompiler_47.dll.')
	return c.WinDLL('d3dcompiler_47.dll')


def com_method(pointer, slot, restype, *argtypes):
	table = c.cast(c.cast(pointer, c.POINTER(c.c_void_p))[0], c.POINTER(c.c_void_p))
	return c.WINFUNCTYPE(restype, c.c_void_p, *argtypes)(table[slot])


def blob_bytes(pointer):
	data = c.string_at(com_method(pointer, 3, c.c_void_p)(pointer), com_method(pointer, 4, c.c_size_t)(pointer))
	com_method(pointer, 2, c.c_ulong)(pointer)
	return data


def reflect_masks(dxbc):
	"""Return {u, t, s, b: register mask} of the resources that a compiled shader binds. `dxbc` must hold the reflection data."""
	library = compiler()
	reflection = c.c_void_p()
	result = library.D3DReflect(c.c_char_p(dxbc), c.c_size_t(len(dxbc)), c.byref(IID_SHADER_REFLECTION), c.byref(reflection))
	if result != 0:
		raise OSError(f'D3DReflect failed: {result & 0xFFFFFFFF:#x}. Pass the output of fxc without /Qstrip_reflect.')

	try:
		desc = ShaderDesc()
		com_method(reflection, 3, c.c_long, c.POINTER(ShaderDesc))(reflection, c.byref(desc))
		masks = {name: 0 for name, _, _ in MASK_FIELDS}
		get_binding = com_method(reflection, 6, c.c_long, c.c_uint32, c.POINTER(BindDesc))
		for number in range(desc.BoundResources):
			bind = BindDesc()
			get_binding(reflection, number, c.byref(bind))
			kind = REGISTER_CLASS.get(bind.Type)
			if kind is None:
				raise ValueError(f'Unsupported resource type {bind.Type} for {bind.Name.decode()}.')

			masks[kind] |= ((1 << bind.BindCount) - 1) << bind.BindPoint
		return masks
	finally:
		com_method(reflection, 2, c.c_ulong)(reflection)


def strip(dxbc):
	"""Return `dxbc` without reflection, debug, and private data, like the native shaders."""
	stripped = c.c_void_p()
	result = compiler().D3DStripShader(c.c_char_p(dxbc), c.c_size_t(len(dxbc)), STRIP_ALL, c.byref(stripped))
	if result != 0:
		raise OSError(f'D3DStripShader failed: {result & 0xFFFFFFFF:#x}.')
	return blob_bytes(stripped)


def build_payload(native_payload, dxbc, masks):
	"""Return a block payload for `dxbc`. It copies the header of `native_payload` and sets the register masks, the size, and the offset."""
	header = bytearray(native_payload[:BLOCK_HEADER_SIZE])
	for name, at, width in MASK_FIELDS:
		header[at: at + width] = masks[name].to_bytes(width, 'little')

	struct.pack_into('<Ii', header, 0x30, len(dxbc), BLOCK_HEADER_SIZE - DXBC_OFFSET_FIELD)
	return bytes(header) + dxbc


def compiled_payload(native_payload, compiled):
	"""Return the block payload of the fxc output `compiled`. Raise ValueError when it is not fxc output with reflection data.

	Without reflection data, D3DReflect finds no registers. The block would get
	empty register masks, pass the check, and bind no resources in the game.
	"""
	try:
		parts = dxbc_parts(compiled)
	except ShaderFileError:
		raise ValueError('the file is not the output of fxc') from None

	if b'RDEF' not in parts:
		raise ValueError('the file has no reflection data. Compile the shader without /Qstrip_reflect')
	return build_payload(native_payload, strip(compiled), reflect_masks(compiled))


# Pack.

def fits(candidate, reference):
	"""True when the register masks of `candidate` are a subset of the masks of `reference`."""
	return all(candidate[name] & ~reference[name] == 0 for name in candidate)


def choose(natives, custom, keep):
	"""Return (kind, source) for each permutation. The kinds are 'custom', 'native' (the exact native block), and 'filler'.

	For a 'custom' or 'native' choice, the source is the permutation itself. A
	'filler' is the smallest native block whose registers are a subset of the
	registers of the permutation. The block of the permutation itself always
	fits, so the search ends.
	"""
	masks = [block_masks(payload) for payload in natives]
	by_size = sorted(range(len(natives)), key=lambda number: (len(natives[number]), number))
	choices = []
	for number in range(len(natives)):
		if number in custom:
			choices.append(('custom', number))
		elif number in keep:
			choices.append(('native', number))
		else:
			choices.append(('filler', next(other for other in by_size if fits(masks[other], masks[number]))))
	return choices


def pack(native, custom, keep):
	"""Return (file bytes, choices). `native` is the content of the native ps_models_p.bin.

	`custom` maps a permutation number to the compiled shader (fxc output with
	reflection data). `keep` is a set of permutation numbers that use the exact
	native block.
	"""
	root = read(native)
	natives = [block.payload for block in permutation_blocks(root)]
	payloads = {}
	for number, compiled in custom.items():
		try:
			payloads[number] = compiled_payload(natives[number], compiled)
		except (OSError, ValueError) as error:
			raise ValueError(f'The shader for permutation {number}: {error}') from error

	choices = choose(natives, set(payloads), keep)
	blocks, numbers, index = [], {}, []
	for kind, source in choices:
		key = (kind == 'custom', source)
		if key not in numbers:
			numbers[key] = len(blocks)
			blocks.append(payloads[source] if kind == 'custom' else natives[source])

		index.append(numbers[key])
	return write_shared(root, blocks, index), choices


# Command line.

def split_block(text):
	number, equals, path = text.rpartition('=')  # PERM can hold "=" too, so the file name is after the last one.
	if not equals or not path:
		raise ValueError(f'"{text}" is not PERM=FILE.')
	return number, path


def command_info(arguments):
	native = read(Path(arguments.native).read_bytes())
	option_list = options(native)
	print(f'{arguments.native}: {len(option_list)} options, {permutation_total(option_list)} permutations')
	stride = 1
	for name, values in option_list:
		print(f'  {name}: values {" ".join(values)} (stride {stride})')
		stride *= len(values)

	for text in arguments.permutation:
		number = parse_permutation(option_list, text)
		print(f'{number}: {describe(option_list, number)}')
	return 0


def command_pack(arguments):
	native = Path(arguments.native).read_bytes()
	option_list = options(read(native))
	custom = {}
	for text in arguments.block:
		number, path = split_block(text)
		number = parse_permutation(option_list, number)
		if number in custom:
			raise ValueError(f'The permutation {number} has two --block values.')

		custom[number] = Path(path).read_bytes()

	keep = set(range(permutation_total(option_list))) - set(custom) if 'all' in arguments.keep else {parse_permutation(option_list, text) for text in arguments.keep}
	both = sorted(keep & set(custom))
	if both:
		raise ValueError(f'The permutation {both[0]} is in --block and in --keep.')

	if not custom:
		raise ValueError('Give at least one --block PERM=FILE.')

	data, choices = pack(native, custom, keep)
	check(native, data)
	Path(arguments.output).write_bytes(data)
	counts = {kind: len({source for other, source in choices if other == kind}) for kind in ('custom', 'native', 'filler')}
	print(f'Wrote {arguments.output} ({len(data):,} bytes): {counts["custom"]} custom, {counts["native"]} exact native, and {counts["filler"]} filler blocks. The file passes the check.')
	return 0


def command_check(arguments):
	layout = check(Path(arguments.native).read_bytes(), Path(arguments.file).read_bytes())
	print(f'{arguments.file}: the file passes the check ({len(layout.blocks)} permutations).')
	return 0


def main(argv=None):
	parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	commands = parser.add_subparsers(dest='command', required=True)
	info = commands.add_parser('info', help='print the options and permutations of the native file')
	info.add_argument('native')
	info.add_argument('permutation', nargs='*')
	pack_command = commands.add_parser('pack', help='write a shader file')
	pack_command.add_argument('native')
	pack_command.add_argument('output')
	pack_command.add_argument('--block', action='append', default=[], metavar='PERM=FILE')
	pack_command.add_argument('--keep', action='append', default=[], metavar='PERM')
	check_command = commands.add_parser('check', help='check a shader file against the native file')
	check_command.add_argument('native')
	check_command.add_argument('file')
	arguments = parser.parse_args(argv)
	handlers = {'info': command_info, 'pack': command_pack, 'check': command_check}
	try:
		return handlers[arguments.command](arguments)
	except (OSError, ValueError) as error:
		print(f'error: {error}', file=sys.stderr)
		return 1


if __name__ == '__main__':
	sys.exit(main())
