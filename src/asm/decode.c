/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * decode.c - one instruction: operand formats, decoding, mnemonics, text;
 *            interface in asm.h
 *
 * The operand formats of the base instructions are those of src/vm/
 * ops_base.c (RdU8 / RdU16 / RdU32 after the opcode); the 1.667+
 * superinstructions follow docs/dev/versions.md.  The family instructions
 * (0x80 .. 0xFF) take nothing from the code stream but their second byte.
 *
 * The mnemonic lookups (Asm_OpName, Asm_LookupName) work on the generated
 * table kAsmOpNames (opnames.c); which opcodes a generation defines comes
 * from kOpSet (version.h).  Asm_Format writes an instruction so that the
 * assembler reads it back to the same bytes under the same generation.
 */
#include "bgi/asm.h"

// ---- families ----------------------------------------------------------------------------

// a family dispatcher byte with its mnemonic prefix and its opcode set
typedef struct FamName
{
	int byte;         // the first byte of the instruction (0x80 for "sys")
	const char* name; // the prefix in the listing ("sys" in "sys.yield")
	OpFamily_t fam;   // the index into kOpSet; OPFAM_COUNT when the family has no set
} FamName_t;

// every family byte the listing knows; "user" (0xFF) is the script-defined instructions
static const FamName_t kFamilies[] = {
	{0x7f, "sys7f", OPFAM_7F},
	{0x80, "sys", OPFAM_80},
	{0x81, "sys81", OPFAM_81},
	{0x90, "gfx0", OPFAM_90},
	{0x91, "gfx1", OPFAM_91},
	{0x92, "gfx2", OPFAM_92},
	{0xa0, "snd", OPFAM_A0},
	{0xb0, "ext0", OPFAM_B0},
	{0xc0, "ext1", OPFAM_C0},
	{0xd0, "eval", OPFAM_D0},
	{0xe0, "ext2", OPFAM_E0},
	{OBGI_BYTE, "obgi", OPFAM_OBGI}, // the OpenBGI extensions
	{0xff, "user", OPFAM_COUNT},
};

// the mnemonic prefix of a family byte ("sys" for 0x80); NULL when the byte is not a family
const char* Asm_FamilyName(int fam)
{
	size_t i;
	for(i = 0; i < BGI_COUNTOF(kFamilies); i++)
		if(kFamilies[i].byte == fam)
			return kFamilies[i].name;
	return NULL;
}

// the family byte of a prefix (`len` bytes of `name`); -1 when it is not one
int Asm_FamilyByte(const char* name, size_t len)
{
	size_t i;
	for(i = 0; i < BGI_COUNTOF(kFamilies); i++)
		if(strlen(kFamilies[i].name) == len && memcmp(kFamilies[i].name, name, len) == 0)
			return kFamilies[i].byte;
	return -1;
}

// the opcode-set family of a family byte (OPFAM_COUNT for the user instructions, which have no set)
static OpFamily_t FamilyOfByte(int fam)
{
	size_t i;
	if(fam == 0)
		return OPFAM_MAIN;
	for(i = 0; i < BGI_COUNTOF(kFamilies); i++)
		if(kFamilies[i].byte == fam)
			return kFamilies[i].fam;
	return OPFAM_COUNT;
}

/* 1 when the generation defines the opcode: a base instruction (fam 0) in
 * the main table, a family instruction in its family's set.  A user
 * instruction ("FF xx") is always defined, since the script fills those
 * slots itself.  gen GEN_COUNT accepts every opcode any build has. */
static int Defined(int fam, int op, EngineGen_t gen)
{
	OpFamily_t f = FamilyOfByte(fam);
	if(fam == 0xff)
		return 1; // user instructions: any slot
	if(f == OPFAM_COUNT)
		return 0;
	if(gen == GEN_COUNT)
		return kOpSet[f][op] != 0; // defined in some build
	return OpSet_Has(f, op, gen);
}

/* 1 when an entry that is valid up to generation `to` describes a later form
 * of the opcode than generation `gen` has (Engine_OtherFormUpTo): the two
 * oldest builds have some opcodes with other arguments, and no name here */
static int LaterForm(int fam, int op, EngineGen_t gen, EngineGen_t to)
{
	size_t i;
	OpFamily_t f = OPFAM_MAIN;
	int other;
	for(i = 0; fam && i < BGI_COUNTOF(kFamilies); i++)
		if(kFamilies[i].byte == fam)
			f = kFamilies[i].fam;
	other = Engine_OtherFormUpTo(f, op);
	return (int)gen <= other && (int)to > other;
}

/* the mnemonic of an opcode in a generation, NULL when it has none; under
 * GEN_COUNT a reused number gets the name still valid in the newest build,
 * else the first name the table lists for it */
const char* Asm_OpName(int fam, int op, EngineGen_t gen)
{
	size_t i;
	const char* any = NULL;
	for(i = 0; i < kAsmOpNameCount; i++)
	{
		const AsmOpName_t* n = &kAsmOpNames[i];
		if(n->fam != fam || n->op != op)
			continue;
		if(gen == GEN_COUNT)
		{
			if(!any || n->to == GEN_LAST)
				any = n->name; // the newest meaning
			continue;
		}
		if(gen >= n->from && gen <= n->to && !LaterForm(fam, op, gen, n->to))
			return n->name;
	}
	return any;
}

/* The opcode of a mnemonic: an optional family prefix and a dot, then a
 * name or a hexadecimal number ("push_i8", "sys.yield", "sys.0x5f",
 * "0x3c").  An unknown prefix fails; a bare number is a base opcode and
 * must be below 0x80 (the family dispatchers are not instructions of their
 * own).  A name is looked up in `gen`, the newest meaning winning when
 * several entries match; a name no entry of `gen` has is looked up again
 * in every generation so that a listing of another build still assembles
 * (the assembler warns about the opcode afterwards).  1 with `*fam` (0 for
 * a base instruction) and `*op` set, 0 when unknown. */
int Asm_LookupName(const char* name, size_t len, EngineGen_t gen, int* fam, int* op)
{
	const char* dot = memchr(name, '.', len);
	size_t i;
	int f = 0;
	const char* rest = name;
	size_t restLen = len;
	if(dot)
	{
		f = Asm_FamilyByte(name, (size_t)(dot - name));
		if(f < 0)
			return 0;
		rest = dot + 1;
		restLen = len - (size_t)(dot - name) - 1;
	}
	// a number: "sys.0x5f", "0x3c"
	if(restLen > 2 && rest[0] == '0' && (rest[1] == 'x' || rest[1] == 'X'))
	{
		char* end;
		long v = strtol(rest + 2, &end, 16);
		if(end == rest + restLen && v >= 0 && v < 256 && (dot || v < 0x80))
		{
			*fam = f;
			*op = (int)v;
			return 1;
		}
	}
	{
		const AsmOpName_t* best = NULL;
		for(i = 0; i < kAsmOpNameCount; i++)
		{
			const AsmOpName_t* n = &kAsmOpNames[i];
			if(n->fam != f || strlen(n->name) != restLen || memcmp(n->name, rest, restLen) != 0)
				continue;
			if(gen != GEN_COUNT && (gen < n->from || gen > n->to))
				continue;
			// a number the build has in another form, or not at all (1.29 has some names under other numbers)
			if(gen != GEN_COUNT && f != 0xff && (!Defined(f, n->op, gen) || LaterForm(f, n->op, gen, n->to)))
				continue;
			// "any": the newest meaning of the name, as Asm_OpName gives the newest name of a number
			if(!best || n->to > best->to || (n->to == best->to && n->from > best->from))
				best = n;
		}
		if(best)
		{
			*fam = f;
			*op = best->op;
			return 1;
		}
	}
	// a name of another generation still resolves (with the assembler's warning for the opcode)
	if(gen != GEN_COUNT)
		return Asm_LookupName(name, len, GEN_COUNT, fam, op);
	return 0;
}

/* 1 when `name` (as Asm_LookupName took it) gave an opcode whose number
 * means another instruction in `gen`: a name of a later build for a number
 * this build has in another form (1.29, 1.52; Engine_OtherFormUpTo).  The
 * assembler and the compiler report such an instruction as not defined. */
int Asm_NameIsForeign(const char* name, size_t len, EngineGen_t gen, int fam, int op)
{
	const char* dot = memchr(name, '.', len);
	const char* rest = dot ? dot + 1 : name;
	size_t rn = dot ? len - (size_t)(dot - name) - 1 : len;
	const char* mine;
	OpFamily_t f = FamilyOfByte(fam);
	if(gen == GEN_COUNT || f == OPFAM_COUNT || (rn > 2 && rest[0] == '0' && (rest[1] == 'x' || rest[1] == 'X')))
		return 0;
	if(Engine_OtherFormUpTo(f, op) < (int)gen)
		return 0;
	mine = Asm_OpName(fam, op, gen);
	return !mine || strlen(mine) != rn || memcmp(mine, rest, rn) != 0;
}

// ---- operand formats ------------------------------------------------------------------------

/* The operand kinds of a base opcode as a string of format letters, one
 * per operand, in code order (KindOfCode maps a letter to its kind; the
 * assembler encodes with the same table).  An opcode without inline
 * operands gives "".  The conditional jump "15" of 1.667+ has a second
 * operand only when the condition has bit 3: the '?' stands for that
 * optional rel16.  The instructions from E2 on are those of 1.685. */
const char* Asm_OperandFormats(int op, EngineGen_t gen)
{
	switch(op)
	{
		case 0x03: return "p";
		case 0x0d: return "x";
		case 0x0e: return "nx";
		case 0x13: return "r";
		case 0x36: return "ks";
		case 0x37: return "krs";
		case 0x3e: return "q";
		case 0x3f: return "qs";
		case 0xe2:
		case 0xe3: return "l";
		case 0xe4:
		case 0xe5:
		case 0xe6:
		case 0xe7: return "Lx";
		case 0xe8: return "L";
		case 0xe9: return "Lu";
		case 0xea: return "Lus";
		case 0xec: return "s";
		case 0xed: return "ns";
		case 0xee: return "r";
		case 0xef: return "w";
		case 0xf0: return "wLs";
		case 0xf1: return "nLs";
		case 0xf2: return "nuLs";
		case 0xf4: return "nwLh";
		case 0xf5: return "nnhLh";
		case 0xf7: return "Luh";
		case 0xf8: return "wnh";
		case 0xf9: return "nhnh";
		case 0xfa: return "wLh";
		case 0xfb: return "nLh";
		case 0x00: return "b";
		case 0x01: return "h";
		case 0x02: return "w";
		case 0x04: return "n";
		case 0x05: return "c";
		case 0x06: return "j";
		case 0x08:
		case 0x09:
		case 0x0a: return "z";
		case 0x0b: return "i";
		case 0x0c: return "zq";
		case 0x15: return (gen == GEN_COUNT || gen >= GEN_1_667) ? "k?" : "k";
		case 0x0f:
		case 0x19:
		case 0x1d:
		case 0x1e: return "L";
		case 0x12: return "s";
		case 0x18: return "w";
		case 0x1a:
		case 0x1b: return "Ls";
		case 0x1c: return "Lb";
		case 0x1f: return "x";
		case 0x2c:
		case 0x2d:
		case 0x2e:
		case 0x2f: return "s";
		case 0x3b: return "kr";
		case 0x3c: return "b";
		default: return "";
	}
}

// the operand kind of a format letter; ASM_OPD_NONE for a letter that is not one
static enum AsmOperandKind KindOfCode(char c)
{
	switch(c)
	{
		case 'b': return ASM_OPD_IMM8;
		case 'h': return ASM_OPD_IMM16;
		case 'w': return ASM_OPD_IMM32;
		case 'n': return ASM_OPD_LOCAL;
		case 'c': return ASM_OPD_DATAREL;
		case 'j': return ASM_OPD_CODEREL;
		case 'z': return ASM_OPD_SIZE;
		case 'i': return ASM_OPD_BYTES;
		case 'q': return ASM_OPD_COUNT;
		case 'k': return ASM_OPD_COND;
		case 'L': return ASM_OPD_LOCAL16;
		case 's': return ASM_OPD_SLEB;
		case 'r': return ASM_OPD_REL16;
		case 'u': return ASM_OPD_UIMM16;
		case 'x': return ASM_OPD_SLEBSZ;
		case 'p': return ASM_OPD_PUSHES;
		case 'l': return ASM_OPD_LOCALS;
		default: return ASM_OPD_NONE;
	}
}

/* read a signed LEB128 varint (7 bits per byte, bit 7 continues, bit 6 of
 * the last byte is the sign) from `p`: 1 with the value and the number of
 * bytes consumed; 0 when no final byte comes within `avail` bytes (or
 * within the 10 bytes a 64-bit value can take) */
static int ReadSleb(const uint8_t* p, uint32_t avail, int64_t* out, uint32_t* len)
{
	int64_t v = 0;
	int shift = 0;
	uint32_t i;
	for(i = 0; i < avail && i < 10; i++)
	{
		uint8_t b = p[i];
		v |= (int64_t)(b & 0x7f) << shift;
		shift += 7;
		if(!(b & 0x80))
		{
			if((b & 0x40) && shift < 64)
				v |= -((int64_t)1 << shift);
			*out = v;
			*len = i + 1;
			return 1;
		}
	}
	return 0;
}

/* Decode the instruction at `off` into `*out`: the opcode (two bytes for a
 * family instruction), then the inline operands per Formats, with the
 * target of a relative operand resolved to an area offset.  1 on success;
 * 0 when the opcode is undefined in `gen`, a family instruction has no
 * second byte, or an operand runs past `size`. */
int Asm_Decode(const uint8_t* area, uint32_t size, uint32_t off, EngineGen_t gen, AsmInsn_t* out)
{
	const char* fmt;
	uint32_t p = off;
	int i;
	memset(out, 0, sizeof *out);
	if(off >= size)
		return 0;
	out->off = off;
	out->op = area[p++];
	// 7F is the nop of the builds up to 1.662 and a family dispatcher from 1.667 on;
	// under "any" it is read as the one-byte instruction
	// (a byte from 0x80 on that is no family is a base instruction of 1.685: E2 .. FB)
	if(out->op >= 0x80 ? Asm_FamilyName(out->op) != NULL : (out->op == 0x7f && gen != GEN_COUNT && gen >= GEN_1_667))
	{
		out->fam = out->op;
		if(p >= size)
			return 0;
		out->op = area[p++];
		if(!Defined(out->fam, out->op, gen))
		{
			if(gen == GEN_COUNT || !Defined(out->fam, out->op, GEN_COUNT))
				return 0;
			out->foreign = 1; // some other build's instruction, same shape
		}
		out->len = p - off;
		return 1;
	}
	if(!Defined(0, out->op, gen))
		return 0; // a base opcode the generation lacks (an unknown family byte is one)
	fmt = Asm_OperandFormats(out->op, gen);
	for(i = 0; fmt[i]; i++)
	{
		enum AsmOperandKind k;
		uint32_t need = 0, n;
		int64_t v = 0;
		char c = fmt[i];
		if(c == '?')
		{ // "15" of 1.667+: a relative target follows when the condition has bit 3
			if(!(out->v[0] & 8))
				break;
			c = 'r';
		}
		k = KindOfCode(c);
		// the fixed-size operands are bounds-checked before they are read
		switch(k)
		{
			case ASM_OPD_IMM8:
			case ASM_OPD_SIZE:
			case ASM_OPD_COUNT:
			case ASM_OPD_COND: need = 1; break;
			case ASM_OPD_IMM16:
			case ASM_OPD_LOCAL:
			case ASM_OPD_DATAREL:
			case ASM_OPD_CODEREL:
			case ASM_OPD_LOCAL16:
			case ASM_OPD_UIMM16:
			case ASM_OPD_REL16: need = 2; break;
			case ASM_OPD_IMM32: need = 4; break;
			case ASM_OPD_PUSHES:
			case ASM_OPD_LOCALS:
			case ASM_OPD_BYTES: need = 1; break; // the count byte; the bytes are checked below
			default: need = 0; break;            // the varints check their own length
		}
		if(p + need > size)
			return 0;
		switch(k)
		{
			case ASM_OPD_IMM8: v = (int8_t)area[p]; break;
			case ASM_OPD_SIZE:
			case ASM_OPD_COUNT:
			case ASM_OPD_COND: v = area[p]; break;
			case ASM_OPD_IMM16:
			case ASM_OPD_DATAREL:
			case ASM_OPD_CODEREL:
			case ASM_OPD_REL16: v = (int16_t)(area[p] | (area[p + 1] << 8)); break;
			case ASM_OPD_LOCAL:
			case ASM_OPD_UIMM16:
			case ASM_OPD_LOCAL16: v = area[p] | (area[p + 1] << 8); break; // unsigned
			case ASM_OPD_IMM32: v = (uint32_t)(area[p] | (area[p + 1] << 8) | (area[p + 2] << 16) | ((uint32_t)area[p + 3] << 24)); break;
			case ASM_OPD_BYTES:
				n = area[p];
				if(p + 1 + n > size)
					return 0;
				v = n; // the value is the count; the bytes themselves stay in the area
				out->bytes = area + p + 1;
				need = 1 + n;
				break;
			case ASM_OPD_SLEB:
			case ASM_OPD_SLEBSZ:
				if(!ReadSleb(area + p, size - p, &v, &n))
					return 0;
				need = n;
				break;
			case ASM_OPD_PUSHES:
				v = area[p];
				out->bytes = area + p + 1;
				if(v & 0x80)
					need = 1 + ((v & 0x7c) ? 0 : (1u << (v & 3)));
				else
				{
					int64_t e;
					int j;
					need = 1;
					for(j = 0; j <= (int)v; j++)
					{
						if(!ReadSleb(area + p + need, size - p - need, &e, &n))
							return 0;
						need += n;
					}
				}
				if(p + need > size)
					return 0;
				break;
			case ASM_OPD_LOCALS:
				v = area[p];
				out->bytes = area + p + 1;
				need = 1 + 2 * ((uint32_t)v + 1);
				if(p + need > size)
					return 0;
				break;
			default: return 0;
		}
		out->kinds[out->count] = (uint8_t)k;
		out->v[out->count] = v;
		out->count++;
		p += need;
		// the relative operands count from the opcode's own offset
		if(k == ASM_OPD_CODEREL || k == ASM_OPD_REL16)
		{
			out->target = (uint32_t)((int64_t)off + v);
			out->targetKind = 1;
		}
		else if(k == ASM_OPD_DATAREL)
		{
			out->target = (uint32_t)((int64_t)off + v);
			out->targetKind = 2;
		}
	}
	out->len = p - off;
	return 1;
}

int Asm_ListValue(const AsmInsn_t* in, int i, int64_t* out)
{
	const uint8_t* p = in->bytes;
	int64_t k = in->v[0];
	int j;
	if(in->count < 1 || i < 0 || !p)
		return 0;
	if(in->kinds[0] == ASM_OPD_LOCALS)
	{
		if(i > (int)k)
			return 0;
		*out = p[2 * i] | (p[2 * i + 1] << 8);
		return 1;
	}
	if(in->kinds[0] != ASM_OPD_PUSHES)
		return 0;
	if(k & 0x80)
	{ // one value of 1, 2, 4 or 8 bytes, sign-extended; of the 8 bytes the machine pushes the low four
		if(i > 0 || (k & 0x7c))
			return 0;
		switch(k & 3)
		{
			case 0: *out = (int8_t)p[0]; break;
			case 1: *out = (int16_t)(p[0] | (p[1] << 8)); break;
			case 2: *out = (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24)); break;
			default:
			{
				uint64_t u = 0;
				for(j = 7; j >= 0; j--)
					u = u << 8 | p[j];
				*out = (int64_t)u;
				break;
			}
		}
		return 1;
	}
	if(i > (int)k)
		return 0;
	for(j = 0;; j++)
	{
		uint32_t n;
		if(!ReadSleb(p, 10, out, &n)) // (Asm_Decode has checked that the list is whole)
			return 0;
		if(j == i)
			return 1;
		p += n;
	}
}

// the length in bytes of the instruction at `off`; 0 when it does not decode
uint32_t Asm_InsnLength(const uint8_t* area, uint32_t size, uint32_t off, EngineGen_t gen)
{
	AsmInsn_t in;
	return Asm_Decode(area, size, off, gen, &in) ? in.len : 0;
}

// ---- text --------------------------------------------------------------------------------------

/* the name of an opcode when the assembler would turn it back into the same
 * opcode under this generation, else NULL: under "any" the name of a
 * renumbered instruction resolves to its newest number, so an older
 * number must be written numerically to round-trip */
static const char* RoundTripName(int fam, int op, EngineGen_t gen)
{
	const char* name = Asm_OpName(fam, op, gen);
	char full[128];
	int f2, o2;
	if(!name)
		return NULL;
	if(fam)
		snprintf(full, sizeof full, "%s.%s", Asm_FamilyName(fam), name);
	else
		snprintf(full, sizeof full, "%s", name);
	if(Asm_LookupName(full, strlen(full), gen, &f2, &o2) && f2 == fam && o2 == op)
		return name;
	return NULL;
}

/* write the instruction as the assembler reads it: the mnemonic (numeric
 * when its name would not round-trip), then the operands separated by ", "
 * - signed immediates in decimal, offsets and 32-bit values in hex, a
 * local reference as "offset, size", a relative target as its resolved
 * offset, inline bytes as a list.  Truncates to `n` bytes like snprintf
 * and returns the full length. */
size_t Asm_Format(const AsmInsn_t* in, EngineGen_t gen, char* buf, size_t n)
{
	return Asm_FormatLabel(in, gen, NULL, buf, n);
}

// the same with `label` (when not NULL) in the place of a relative target's offset
size_t Asm_FormatLabel(const AsmInsn_t* in, EngineGen_t gen, const char* label, char* buf, size_t n)
{
	const char* name = RoundTripName(in->fam, in->op, gen);
	size_t off = 0;
	int i;
#define PUT(...)                                                          \
	do                                                                    \
	{                                                                     \
		int w_ = snprintf(buf + off, off < n ? n - off : 0, __VA_ARGS__); \
		if(w_ > 0)                                                        \
			off += (size_t)w_;                                            \
	} while(0)
	if(in->fam)
	{
		if(name)
			PUT("%s.%s", Asm_FamilyName(in->fam), name);
		else
			PUT("%s.0x%02x", Asm_FamilyName(in->fam), in->op);
		return off; // a family instruction has no operands
	}
	if(in->op == 0x03 && in->count && (in->v[0] & 0x80))
		PUT("push_raw"); // "03" with one value of a given width: the assembler's own word for it (as.c)
	else if(name)
		PUT("%s", name);
	else
		PUT("0x%02x", in->op); // a bare number is the base opcode itself
	for(i = 0; i < in->count; i++)
	{
		int64_t v = in->v[i];
		PUT(i ? ", " : " ");
		switch(in->kinds[i])
		{
			case ASM_OPD_IMM8:
			case ASM_OPD_IMM16:
			case ASM_OPD_SLEB: PUT("%lld", (long long)v); break;
			case ASM_OPD_IMM32: PUT("0x%lx", (unsigned long)(uint32_t)v); break;
			case ASM_OPD_LOCAL: PUT("0x%lx", (unsigned long)v); break;
			case ASM_OPD_UIMM16: PUT("0x%lx", (unsigned long)v); break;
			case ASM_OPD_LOCAL16: PUT("0x%lx, %d", (unsigned long)(v & 0x3fff), (int)(v >> 14)); break; // offset, size code
			case ASM_OPD_SLEBSZ: PUT("%lld, %d", (long long)(v >> 2), (int)(v & 3)); break;                // value, size code
			case ASM_OPD_DATAREL:
			case ASM_OPD_CODEREL:
			case ASM_OPD_REL16:
				if(label)
					PUT("%s", label);
				else
					PUT("0x%lx", (unsigned long)in->target);
				break;
			case ASM_OPD_PUSHES:
			case ASM_OPD_LOCALS:
			{ // the values, or the local references as "offset, size" each; the sized form of "03" is push_raw
				int64_t e;
				int k;
				if(in->kinds[i] == ASM_OPD_PUSHES && (v & 0x80))
					PUT("0x%02x", (int)v);
				for(k = 0; Asm_ListValue(in, k, &e); k++)
				{
					if(k || (v & 0x80))
						PUT(", ");
					if(in->kinds[i] == ASM_OPD_LOCALS)
						PUT("0x%lx, %d", (unsigned long)(e & 0x3fff), (int)(e >> 14));
					else
						PUT("%lld", (long long)e);
				}
				break;
			}
			case ASM_OPD_SIZE:
			case ASM_OPD_COUNT:
			case ASM_OPD_COND: PUT("%d", (int)v); break;
			case ASM_OPD_BYTES:
			{
				int k;
				for(k = 0; k < (int)v; k++)
					PUT("%s0x%02x", k ? ", " : "", in->bytes[k]);
				if(v == 0)
					off--; // no bytes: nothing after the mnemonic (the separator goes)
				break;
			}
			default: break;
		}
	}
#undef PUT
	return off;
}

int Asm_StackEffect(int fam, int op, EngineGen_t gen, int* pops, int* pushes)
{
	size_t i;
	const AsmOpStack_t* best = NULL;
	for(i = 0; i < kAsmOpStackCount; i++)
	{
		const AsmOpStack_t* e = &kAsmOpStack[i];
		if(e->fam != fam || e->op != op)
			continue;
		if(gen == GEN_COUNT)
		{ // any: the newest entry
			if(!best || e->to > best->to || (e->to == best->to && e->from > best->from))
				best = e;
		}
		else if(gen >= e->from && gen <= e->to && !LaterForm(fam, op, gen, e->to) && (!best || e->to - e->from < best->to - best->from))
			best = e; // the narrowest range, as Vm_FillTable chooses a handler
	}
	if(!best)
		return 0;
	*pops = best->pops;
	*pushes = best->pushes;
	return 1;
}
