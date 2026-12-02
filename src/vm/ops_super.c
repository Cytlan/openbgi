/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * ops_super.c - the combined base instructions of the later builds
 *
 * The compiler of 1.667 began to fold the commonest sequences of base
 * instructions into one instruction each - "the value of a local plus a
 * constant" in place of four - and the compiler of 1.685 went on with it:
 * its programs are made of little else.  Such an instruction carries what
 * the sequence had as operands of its own:
 *
 *   a local reference   16 bits: bits 0..13 the offset below the frame
 *                       pointer, bits 14..15 the size code of the local
 *   a local offset      16 bits, the offset alone
 *   a number            a signed LEB128 (7 bits a byte, low bits first)
 *   a number and a size the same, with a size code in its bits 0..1
 *   an address          32 bits: a tagged pointer, where the instruction
 *                       reads through it with a size code in bits 30..31
 *   a code target       16 bits, signed, from the instruction's own offset
 *
 * A size code of 2 is a 32-bit element, 1 a signed 16-bit one; any other
 * a signed byte.  The instructions are registered in the main table
 * (ops_base.c); docs/dev/versions.md has the survey they come from.
 */
#include "bgi/vm.h"
#include "bgi/sys.h"
#include "bgi/error.h"
#include "bgi/msg.h"
#include "bgi/follow.h"
#include "bgi/core.h"

// ---- operands ----------------------------------------------------------------------

static int32_t RdI16(Thread_t* t)
{
	return (int16_t)RdU16(t);
}

// a signed LEB128 in full
static int64_t RdSleb64(Thread_t* t)
{
	uint64_t v = 0;
	int shift = 0;
	uint8_t b;
	do
	{
		b = RdU8(t);
		if(shift < 64)
			v |= (uint64_t)(b & 0x7f) << shift;
		shift += 7;
	} while(b & 0x80);
	if((b & 0x40) && shift < 64)
		v |= ~(uint64_t)0 << shift;
	return (int64_t)v;
}

/* a number: the low 32 bits of the signed LEB128 (the original shifts in a
 * 32-bit register, so a sixth byte has no defined place; none is emitted) */
static int32_t RdSleb(Thread_t* t)
{
	return (int32_t)(uint32_t)(uint64_t)RdSleb64(t);
}

/* a number with a size code in bits 0..1: the number is the rest, all 32
 * bits of it (five bytes carry 33) */
static int32_t RdSlebSized(Thread_t* t, uint32_t* sz)
{
	uint64_t v = (uint64_t)RdSleb64(t);
	*sz = (uint32_t)v & 3;
	return (int32_t)(uint32_t)(v >> 2);
}

/* the local `n` bytes below the frame pointer.  One outside the data area
 * goes the way of the original, which tags the offset as a data pointer
 * and resolves that: what comes of it is the script's business. */
static uint8_t* Local(OpenBGI_t* o, Thread_t* t, uint32_t n)
{
	uint32_t a = Thread_GetFP(t) - n;
	uint8_t* p;
	if(a < t->dataSize)
		return t->data + a;
	p = (uint8_t*)ResolvePtr(o, a | VM_TAG_DATA(o), t);
	if(!p)
	{
		char msg[0x100];
		sprintf(msg, MSG_BAD_POINTER, (unsigned)a);
		ScriptError(o, msg, t);
	}
	return p;
}

// the memory a tagged pointer names; a null pointer is the script error of the base instructions
static uint8_t* Mem(OpenBGI_t* o, Thread_t* t, uint32_t ptr)
{
	uint8_t* p = (uint8_t*)ResolvePtr(o, ptr, t);
	if(!p)
	{
		char msg[0x100];
		sprintf(msg, MSG_BAD_POINTER, 0u);
		ScriptError(o, msg, t);
	}
	return p;
}

static uint8_t* PopMem(OpenBGI_t* o, Thread_t* t)
{
	return Mem(o, t, Thread_Pop(t));
}

// the element at p; a followed one sets *mark (follow.h)
static uint32_t Load(OpenBGI_t* o, const uint8_t* p, uint32_t sz, uint8_t* mark)
{
	uint32_t v, n;
	if(sz == 2)
	{
		memcpy(&v, p, 4);
		n = 4;
	}
	else if(sz == 1)
	{
		int16_t s;
		memcpy(&s, p, 2);
		v = (uint32_t)(int32_t)s;
		n = 2;
	}
	else
	{
		v = (uint32_t)(int32_t)(int8_t)p[0];
		n = 1;
	}
	if(o->vm.follow.live && !*mark)
		*mark = (uint8_t)Follow_Loaded(o, p, n, v);
	return v;
}

static void Store(OpenBGI_t* o, uint8_t* p, uint32_t sz, uint32_t v, uint8_t mark)
{
	uint32_t n;
	if(sz == 2)
	{
		memcpy(p, &v, 4);
		n = 4;
	}
	else if(sz == 1)
	{
		uint16_t s = (uint16_t)v;
		memcpy(p, &s, 2);
		n = 2;
	}
	else
	{
		p[0] = (uint8_t)v;
		n = 1;
	}
	if(mark || o->vm.follow.live)
		Follow_Stored(o, p, n, v, mark);
}

// the value of the local a reference names
static uint32_t LocalValue(OpenBGI_t* o, Thread_t* t, uint32_t ref, uint8_t* mark)
{
	return Load(o, Local(o, t, ref & 0x3fff), ref >> 14, mark);
}

// the local as 32 bits whatever its reference says of the size (the instructions of 1.685 that use it as a pointer or an index)
static uint32_t Local32(OpenBGI_t* o, Thread_t* t, uint32_t n, uint8_t* mark)
{
	return Load(o, Local(o, t, n), 2, mark);
}

static uint32_t PopMarked(Thread_t* t, uint8_t* mark)
{
	*mark |= Thread_TopMark(t);
	return Thread_Pop(t);
}

// ---- arithmetic --------------------------------------------------------------------

/* what a division by zero gives: -1 up to 1.669, 0x80000000 in 1.685
 * (where the base instructions "23" and "24" give it too) */
static uint32_t DivByZero(OpenBGI_t* o)
{
	return o->engine.profile->gen >= GEN_1_678 ? 0x80000000u : 0xffffffffu;
}

// a / b; INT_MIN / -1 faults in the original, here it is INT_MIN
static uint32_t Div(OpenBGI_t* o, int32_t a, int32_t b)
{
	if(b == 0)
		return DivByZero(o);
	if(b == -1)
		return 0u - (uint32_t)a;
	return (uint32_t)(a / b);
}

static uint32_t Shift(uint32_t v, int32_t by) // left by `by`, or right keeping the sign by -by; the count modulo 32, as the processor takes it
{
	if(by >= 0)
		return v << (by & 31);
	by = (-by) & 31;
	return (uint32_t)((int32_t)v >> by); // (an arithmetic shift with every compiler this is built with)
}

/* the comparison `cc` of a and b: 0 ==, 1 !=, 2 <, 3 <=, 4 >=, 5 >, signed;
 * 6 a & b and 7 a | b as they are; 8 both non-zero, 9 either; else 0 */
static uint32_t Compare(uint32_t cc, int32_t a, int32_t b)
{
	switch(cc)
	{
		case 0: return a == b;
		case 1: return a != b;
		case 2: return a < b;
		case 3: return a <= b;
		case 4: return a >= b;
		case 5: return a > b;
		case 6: return (uint32_t)(a & b);
		case 7: return (uint32_t)(a | b);
		case 8: return a != 0 && b != 0;
		case 9: return a != 0 || b != 0;
		default: return 0;
	}
}

/* the operation `op` of a and b: 0 +, 1 -, 2 *, 3 /, 4 %, 5 &, 6 |, 7 ^,
 * 8 <<, 9 >> without the sign, 10 >> with it; a zero divisor and any other
 * operation give 0x80000000 */
static uint32_t Operate(uint32_t op, uint32_t a, uint32_t b)
{
	switch(op)
	{
		case 0: return a + b;
		case 1: return a - b;
		case 2: return a * b;
		case 3:
			if(b == 0)
				break;
			return b == 0xffffffffu ? 0u - a : (uint32_t)((int32_t)a / (int32_t)b);
		case 4:
			if(b == 0)
				break;
			return b == 0xffffffffu ? 0u : (uint32_t)((int32_t)a % (int32_t)b);
		case 5: return a & b;
		case 6: return a | b;
		case 7: return a ^ b;
		case 8: return a << (b & 31);
		case 9: return a >> (b & 31);
		case 10: return (uint32_t)((int32_t)a >> (b & 31));
		default: break;
	}
	return 0x80000000u;
}

// the operation or, with bit 5, the comparison that the mode byte of "3E" / "3F" names in its bits 0..4
static uint32_t ModeResult(uint32_t mode, uint32_t a, uint32_t b)
{
	return (mode & 0x20) ? Compare(mode & 0x1f, (int32_t)a, (int32_t)b) : Operate(mode & 0x1f, a, b);
}

// ---- control flow ------------------------------------------------------------------

// continue at `a`; a target beyond the code area is a script error
static void JumpTo(OpenBGI_t* o, Thread_t* t, uint32_t a)
{
	if(a >= t->codeSize)
	{
		char msg[0x100];
		sprintf(msg, MSG_IP_OUT_OF_RANGE, (unsigned)a);
		ScriptError(o, msg, t);
	}
	Thread_SetIP(t, a);
}

// call `a`, to return behind this instruction; a target of 0 and a full frame stack are script errors
static void CallTo(OpenBGI_t* o, Thread_t* t, uint32_t a)
{
	uint32_t back = t->ip;
	if(a == 0)
		ScriptError(o, MSG_JUMP_TO_NULL, t);
	if(a >= t->codeSize)
	{
		char msg[0x100];
		sprintf(msg, MSG_IP_OUT_OF_RANGE, (unsigned)a);
		ScriptError(o, msg, t);
	}
	if(Thread_GetFP(t) + 4 >= t->dataSize)
		ScriptError(o, MSG_STACK_FULL, t);
	FramePush(t, back);
	Thread_SetIP(t, a);
}

/* move the frame pointer by the number after the opcode: room for a
 * function's locals, and back.  A frame pointer at or beyond the end of the
 * data area is the script error of "11" (the original checks nothing). */
int Opcode_AddFp(OpenBGI_t* o, Thread_t* t) // 12: →
{
	uint32_t v = Thread_GetFP(t) + (uint32_t)RdSleb(t);
	if(v >= t->dataSize)
	{
		char msg[0x100];
		sprintf(msg, MSG_SP_OUT_OF_RANGE, (unsigned)v);
		ScriptError(o, msg, t);
	}
	Thread_SetFP(t, v);
	return 0;
}

int Opcode_JmpRel(OpenBGI_t* o, Thread_t* t) // 13: →
{
	int32_t rel = RdI16(t);
	JumpTo(o, t, Thread_CurOpIP(t) + (uint32_t)rel);
	return 0;
}

/* the conditional jump of 1.667 on.  Bits 0..2 of the condition byte
 * compare v with 0 as "15" always did (0: != 0, 1: == 0, 2: > 0, 3: >= 0,
 * 4: <= 0, 5: < 0; 6 and 7 are never taken here).  With bit 3 the target
 * follows the condition as a code target and only v is popped. */
int Opcode_Jcc_667(OpenBGI_t* o, Thread_t* t) // 15: v, addr →
{
	uint8_t cc = RdU8(t);
	uint32_t a;
	int32_t v;
	int take;
	if(cc & 8)
	{
		int32_t rel = RdI16(t);
		a = Thread_CurOpIP(t) + (uint32_t)rel;
	}
	else
		a = Thread_Pop(t);
	v = (int32_t)Thread_Pop(t);
	switch(cc & 7)
	{
		case 0: take = v != 0; break;
		case 1: take = v == 0; break;
		case 2: take = v > 0; break;
		case 3: take = v >= 0; break;
		case 4: take = v <= 0; break;
		case 5: take = v < 0; break;
		default: take = 0; break;
	}
	if(take)
		JumpTo(o, t, a);
	return 0;
}

/* compare and jump: the condition byte names the comparison in its bits
 * 0..3 (Compare).  With bit 7 the jump is taken when it holds, without
 * when it does not - the form the compiler uses to step over the body of
 * an `if`. */
static void JumpIf(OpenBGI_t* o, Thread_t* t, uint32_t cc, int32_t rel, int32_t a, int32_t b)
{
	int hold = Compare(cc & 0xf, a, b) != 0;
	if((cc & 0x80) ? hold : !hold)
		JumpTo(o, t, Thread_CurOpIP(t) + (uint32_t)rel);
}

int Opcode_Jcmp(OpenBGI_t* o, Thread_t* t) // 3B: a, b →
{
	uint32_t cc = RdU8(t);
	int32_t rel = RdI16(t);
	int32_t b = (int32_t)Thread_Pop(t);
	int32_t a = (int32_t)Thread_Pop(t);
	JumpIf(o, t, cc, rel, a, b);
	return 0;
}

int Opcode_JcmpImm(OpenBGI_t* o, Thread_t* t) // 37: a →
{
	uint32_t cc = RdU8(t);
	int32_t rel = RdI16(t);
	int32_t b = RdSleb(t);
	int32_t a = (int32_t)Thread_Pop(t);
	JumpIf(o, t, cc, rel, a, b);
	return 0;
}

int Opcode_CallRel(OpenBGI_t* o, Thread_t* t) // EE: →
{
	int32_t rel = RdI16(t);
	CallTo(o, t, Thread_CurOpIP(t) + (uint32_t)rel);
	return 0;
}

// call the function whose address the variable at the address holds (a function pointer of the program)
int Opcode_CallAbs(OpenBGI_t* o, Thread_t* t) // EF: →
{
	uint32_t at = RdU32(t);
	uint8_t mark = 0;
	CallTo(o, t, Load(o, Mem(o, t, at & 0x3fffffffu), at >> 30, &mark));
	return 0;
}

// ---- values ------------------------------------------------------------------------

/* push the values after the opcode.  A count byte k below 0x80 is followed
 * by k + 1 numbers; with bit 7 one value of 1, 2, 4 or 8 bytes follows as
 * bits 0..1 say (of the 8 the low four are pushed) - and nothing at all
 * when any of the bits 2..6 is set. */
int Opcode_PushN(OpenBGI_t* o, Thread_t* t) // 03 (variable): → values
{
	uint32_t k = RdU8(t), i;
	if(!(k & 0x80))
	{
		for(i = 0; i <= k; i++)
			Thread_Push(t, (uint32_t)RdSleb(t));
		return 0;
	}
	if(k & 0x7c)
		return 0;
	switch(k & 3)
	{
		case 0: Thread_Push(t, (uint32_t)(int32_t)(int8_t)RdU8(t)); break;
		case 1: Thread_Push(t, (uint32_t)RdI16(t)); break;
		case 2: Thread_Push(t, RdU32(t)); break;
		default:
			Thread_Push(t, RdU32(t));
			RdU32(t);
			break;
	}
	return 0;
}

int Opcode_PushLocal(OpenBGI_t* o, Thread_t* t) // 19: → v
{
	uint8_t mark = 0;
	uint32_t v = LocalValue(o, t, RdU16(t), &mark);
	Thread_PushMarked(t, v, mark);
	return 0;
}

// the locals of the references after the count byte (their number less one), in that order
int Opcode_PushLocals(OpenBGI_t* o, Thread_t* t) // E3 (variable): → values
{
	uint32_t n = RdU8(t), i;
	for(i = 0; i <= n; i++)
	{
		uint8_t mark = 0;
		uint32_t v = LocalValue(o, t, RdU16(t), &mark);
		Thread_PushMarked(t, v, mark);
	}
	return 0;
}

int Opcode_PushLocalAdd(OpenBGI_t* o, Thread_t* t) // 1A: → local + n
{
	uint8_t mark = 0;
	uint32_t ref = RdU16(t);
	uint32_t n = (uint32_t)RdSleb(t);
	Thread_PushMarked(t, LocalValue(o, t, ref, &mark) + n, mark);
	return 0;
}

int Opcode_PushLocalIndex(OpenBGI_t* o, Thread_t* t) // 1B: v → local * n + v
{
	uint8_t mark = 0;
	uint32_t ref = RdU16(t);
	uint32_t n = (uint32_t)RdSleb(t);
	uint32_t v = PopMarked(t, &mark);
	Thread_PushMarked(t, LocalValue(o, t, ref, &mark) * n + v, mark);
	return 0;
}

// the local shifted left by the byte after the reference, or right (keeping the sign) when the byte is negative
int Opcode_PushLocalShl(OpenBGI_t* o, Thread_t* t) // 1C: → local << n
{
	uint8_t mark = 0;
	uint32_t ref = RdU16(t);
	int32_t by = (int8_t)RdU8(t);
	Thread_PushMarked(t, Shift(LocalValue(o, t, ref, &mark), by), mark);
	return 0;
}

int Opcode_MulLocal(OpenBGI_t* o, Thread_t* t) // 1D: v → local * v
{
	uint8_t mark = 0;
	uint32_t ref = RdU16(t);
	uint32_t v = PopMarked(t, &mark);
	Thread_PushMarked(t, LocalValue(o, t, ref, &mark) * v, mark);
	return 0;
}

// 1.667 and 1.669 divide without a look at the divisor (a zero faults there)
int Opcode_DivLocal(OpenBGI_t* o, Thread_t* t) // 1E: v → v / local
{
	uint8_t mark = 0;
	uint32_t ref = RdU16(t);
	int32_t v = (int32_t)PopMarked(t, &mark);
	Thread_PushMarked(t, Div(o, v, (int32_t)LocalValue(o, t, ref, &mark)), mark);
	return 0;
}

int Opcode_AddImm(OpenBGI_t* o, Thread_t* t) // 2C: v → v + n
{
	uint8_t mark = 0;
	uint32_t n = (uint32_t)RdSleb(t);
	uint32_t v = PopMarked(t, &mark);
	Thread_PushMarked(t, v + n, mark);
	return 0;
}

int Opcode_MulImm(OpenBGI_t* o, Thread_t* t) // 2D: v → v * n
{
	uint8_t mark = 0;
	uint32_t n = (uint32_t)RdSleb(t);
	uint32_t v = PopMarked(t, &mark);
	Thread_PushMarked(t, v * n, mark);
	return 0;
}

int Opcode_MuladdImm(OpenBGI_t* o, Thread_t* t) // 2E: b, a → a * n + b
{
	uint8_t mark = 0;
	uint32_t n = (uint32_t)RdSleb(t);
	uint32_t a = PopMarked(t, &mark);
	uint32_t b = PopMarked(t, &mark);
	Thread_PushMarked(t, a * n + b, mark);
	return 0;
}

int Opcode_DivImm(OpenBGI_t* o, Thread_t* t) // 2F: v → v / n
{
	uint8_t mark = 0;
	int32_t n = RdSleb(t);
	int32_t v = (int32_t)PopMarked(t, &mark);
	Thread_PushMarked(t, Div(o, v, n), mark);
	return 0;
}

// shift left by the byte after the opcode, or right (keeping the sign) when it is negative
int Opcode_ShiftImm(OpenBGI_t* o, Thread_t* t) // 3C: v → v << n
{
	uint8_t mark = 0;
	int32_t by = (int8_t)RdU8(t);
	uint32_t v = PopMarked(t, &mark);
	Thread_PushMarked(t, Shift(v, by), mark);
	return 0;
}

// the comparison the byte after the opcode names (Compare) of v and the number after it
int Opcode_CmpImm(OpenBGI_t* o, Thread_t* t) // 36: v → v cc n
{
	uint32_t cc = RdU8(t);
	int32_t n = RdSleb(t);
	Thread_Push(t, Compare(cc, (int32_t)Thread_Pop(t), n));
	return 0;
}

// local * mul + base, the address of an element of an array of the program
int Opcode_PushIndexAbs(OpenBGI_t* o, Thread_t* t) // F8: → base + local * n
{
	uint8_t mark = 0;
	uint32_t base = RdU32(t);
	uint32_t l = RdU16(t);
	uint32_t mul = (uint32_t)RdI16(t);
	Thread_PushMarked(t, Local32(o, t, l, &mark) * mul + base, mark);
	return 0;
}

// local * mul + another local + a number, the same for an array a local points at
int Opcode_PushIndex(OpenBGI_t* o, Thread_t* t) // F9: → local2 + n + local * m
{
	uint8_t mark = 0;
	uint32_t b = RdU16(t);
	uint32_t add = (uint32_t)RdI16(t);
	uint32_t l = RdU16(t);
	uint32_t mul = (uint32_t)RdI16(t);
	uint32_t v = Local32(o, t, l, &mark) * mul;
	Thread_PushMarked(t, v + Local32(o, t, b, &mark) + add, mark);
	return 0;
}

// ---- loads -------------------------------------------------------------------------

// the variable at the address after the opcode (bits 0..29; the size code in bits 30..31)
int Opcode_LoadAbs(OpenBGI_t* o, Thread_t* t) // 18: → v
{
	uint8_t mark = 0;
	uint32_t at = RdU32(t);
	uint32_t v = Load(o, Mem(o, t, at & 0x3fffffffu), at >> 30, &mark);
	Thread_PushMarked(t, v, mark);
	return 0;
}

// the element at ptr + n, of the size the number carries
int Opcode_LoadRel(OpenBGI_t* o, Thread_t* t) // 1F: ptr → v
{
	uint8_t mark = Thread_TopMark(t); // (a value read through a marked pointer is marked: follow.h)
	uint32_t sz;
	uint32_t n = (uint32_t)RdSlebSized(t, &sz);
	uint32_t v = Load(o, Mem(o, t, Thread_Pop(t) + n), sz, &mark);
	Thread_PushMarked(t, v, mark);
	return 0;
}

// the element at local + n: a member of what the local points at
int Opcode_LoadLocalRel(OpenBGI_t* o, Thread_t* t) // E4: → v
{
	uint8_t mark = 0;
	uint32_t ref = RdU16(t), sz;
	uint32_t n = (uint32_t)RdSlebSized(t, &sz);
	uint32_t v = Load(o, Mem(o, t, LocalValue(o, t, ref, &mark) + n), sz, &mark);
	Thread_PushMarked(t, v, mark);
	return 0;
}

// the element at base + local * n: an array indexed by the local
int Opcode_LoadLocalIndex(OpenBGI_t* o, Thread_t* t) // E5: base → v
{
	uint8_t mark = 0;
	uint32_t ref = RdU16(t), sz;
	uint32_t n = (uint32_t)RdSlebSized(t, &sz);
	uint32_t base = PopMarked(t, &mark);
	uint32_t v = Load(o, Mem(o, t, LocalValue(o, t, ref, &mark) * n + base), sz, &mark);
	Thread_PushMarked(t, v, mark);
	return 0;
}

// the element at (what the local points at) + offset, times a number, plus v
int Opcode_PushAtLocalIndex(OpenBGI_t* o, Thread_t* t) // F7: v → element * n + v
{
	uint8_t mark = 0;
	uint32_t ref = RdU16(t);
	uint32_t off = RdU16(t);
	uint32_t mul = (uint32_t)RdI16(t);
	uint32_t v = PopMarked(t, &mark);
	uint32_t e = Load(o, Mem(o, t, Local32(o, t, ref & 0x3fff, &mark) + off), ref >> 14, &mark);
	Thread_PushMarked(t, e * mul + v, mark);
	return 0;
}

// the element at base + local * n, base an address of the program; the reference's size code is the element's
int Opcode_LoadIndexAbs(OpenBGI_t* o, Thread_t* t) // FA: → v
{
	uint8_t mark = 0;
	uint32_t base = RdU32(t);
	uint32_t ref = RdU16(t);
	uint32_t mul = (uint32_t)RdI16(t);
	uint32_t v = Load(o, Mem(o, t, Local32(o, t, ref & 0x3fff, &mark) * mul + base), ref >> 14, &mark);
	Thread_PushMarked(t, v, mark);
	return 0;
}

// the same with the array itself among the locals, at the local offset before the reference
int Opcode_LoadIndexLocal(OpenBGI_t* o, Thread_t* t) // FB: → v
{
	uint8_t mark = 0;
	uint32_t base = ((Thread_GetFP(t) - RdU16(t)) | VM_TAG_DATA(o));
	uint32_t ref = RdU16(t);
	uint32_t mul = (uint32_t)RdI16(t);
	uint32_t v = Load(o, Mem(o, t, Local32(o, t, ref & 0x3fff, &mark) * mul + base), ref >> 14, &mark);
	Thread_PushMarked(t, v, mark);
	return 0;
}

// ---- stores ------------------------------------------------------------------------

int Opcode_StoreLocal(OpenBGI_t* o, Thread_t* t) // 0F: v →
{
	uint32_t ref = RdU16(t);
	uint8_t mark = 0;
	uint32_t v = PopMarked(t, &mark);
	Store(o, Local(o, t, ref & 0x3fff), ref >> 14, v, mark);
	return 0;
}

// pop into the locals of the references after the count byte (their number less one), the top of the stack into the first
int Opcode_StoreLocals(OpenBGI_t* o, Thread_t* t) // E2 (variable): values →
{
	uint32_t n = RdU8(t), i;
	for(i = 0; i <= n; i++)
	{
		uint32_t ref = RdU16(t);
		uint8_t* p = Local(o, t, ref & 0x3fff);
		uint8_t mark = 0;
		uint32_t v = PopMarked(t, &mark);
		Store(o, p, ref >> 14, v, mark);
	}
	return 0;
}

// the number after the opcode through ptr, as the element its size code names
int Opcode_StoreImm(OpenBGI_t* o, Thread_t* t) // 0D: ptr →
{
	uint32_t sz;
	uint32_t n = (uint32_t)RdSlebSized(t, &sz);
	Store(o, PopMem(o, t), sz, n, 0);
	return 0;
}

// the number into the local at the offset before it
int Opcode_SetLocal(OpenBGI_t* o, Thread_t* t) // 0E: →
{
	uint32_t l = RdU16(t), sz;
	uint32_t n = (uint32_t)RdSlebSized(t, &sz);
	Store(o, Local(o, t, l), sz, n, 0);
	return 0;
}

/* *ptr = a op b.  The mode byte after the opcode names the operation in
 * its bits 0..4 (Operate; with bit 5 a comparison, Compare) and the size
 * of the element in its bits 6..7. */
int Opcode_StoreOp(OpenBGI_t* o, Thread_t* t) // 3E: ptr, a, b →
{
	uint32_t mode = RdU8(t);
	uint8_t mark = 0;
	uint32_t b = PopMarked(t, &mark);
	uint32_t a = PopMarked(t, &mark);
	Store(o, PopMem(o, t), mode >> 6, ModeResult(mode, a, b), mark);
	return 0;
}

// the same with the number after the mode byte as b
int Opcode_StoreOpImm(OpenBGI_t* o, Thread_t* t) // 3F: ptr, a →
{
	uint32_t mode = RdU8(t);
	uint32_t b = (uint32_t)RdSleb(t);
	uint8_t mark = 0;
	uint32_t a = PopMarked(t, &mark);
	Store(o, PopMem(o, t), mode >> 6, ModeResult(mode, a, b), mark);
	return 0;
}

// *ptr = local + n
int Opcode_StoreLocalAdd(OpenBGI_t* o, Thread_t* t) // E6: ptr →
{
	uint8_t mark = 0;
	uint32_t ref = RdU16(t), sz;
	uint32_t n = (uint32_t)RdSlebSized(t, &sz);
	uint8_t* p = PopMem(o, t);
	Store(o, p, sz, LocalValue(o, t, ref, &mark) + n, mark);
	return 0;
}

// *ptr = local * n + v
int Opcode_StoreLocalIndex(OpenBGI_t* o, Thread_t* t) // E7: ptr, v →
{
	uint8_t mark = 0;
	uint32_t ref = RdU16(t), sz;
	uint32_t n = (uint32_t)RdSlebSized(t, &sz);
	uint32_t v = PopMarked(t, &mark);
	uint8_t* p = PopMem(o, t);
	Store(o, p, sz, LocalValue(o, t, ref, &mark) * n + v, mark);
	return 0;
}

// local = c ? b : a
int Opcode_SelectLocal(OpenBGI_t* o, Thread_t* t) // E8: c, b, a →
{
	uint32_t ref = RdU16(t);
	uint8_t ma = Thread_TopMark(t);
	uint32_t a = Thread_Pop(t);
	uint8_t mb = Thread_TopMark(t);
	uint32_t b = Thread_Pop(t);
	uint32_t c = Thread_Pop(t);
	Store(o, Local(o, t, ref & 0x3fff), ref >> 14, c ? b : a, c ? mb : ma);
	return 0;
}

// v to (what the local points at) + offset: a member; the reference's size code is the member's
int Opcode_StoreAtLocal(OpenBGI_t* o, Thread_t* t) // E9: v →
{
	uint32_t ref = RdU16(t);
	uint32_t off = RdU16(t);
	uint8_t mark = 0, none = 0;
	uint32_t v = PopMarked(t, &mark);
	Store(o, Mem(o, t, Local32(o, t, ref & 0x3fff, &none) + off), ref >> 14, v, mark);
	return 0;
}

// the same with the number after the offset
int Opcode_StoreImmAtLocal(OpenBGI_t* o, Thread_t* t) // EA: →
{
	uint32_t ref = RdU16(t);
	uint32_t off = RdU16(t);
	uint32_t n = (uint32_t)RdSleb(t);
	uint8_t none = 0;
	Store(o, Mem(o, t, Local32(o, t, ref & 0x3fff, &none) + off), ref >> 14, n, 0);
	return 0;
}

/* The instructions F0 .. F5 set a variable from a local without a pass
 * over the stack.  The reference names the source local, read as 32 bits;
 * its size code is the size of what is written. */

// the variable at the address = local + n
int Opcode_SetAbsAdd(OpenBGI_t* o, Thread_t* t) // F0: →
{
	uint8_t mark = 0;
	uint32_t at = RdU32(t);
	uint32_t ref = RdU16(t);
	uint32_t n = (uint32_t)RdSleb(t);
	uint8_t* p = Mem(o, t, at);
	Store(o, p, ref >> 14, Local32(o, t, ref & 0x3fff, &mark) + n, mark);
	return 0;
}

// the local at the offset = local + n
int Opcode_SetLocalAdd(OpenBGI_t* o, Thread_t* t) // F1: →
{
	uint8_t mark = 0;
	uint32_t l = RdU16(t);
	uint32_t ref = RdU16(t);
	uint32_t n = (uint32_t)RdSleb(t);
	uint8_t* p = Local(o, t, l);
	Store(o, p, ref >> 14, Local32(o, t, ref & 0x3fff, &mark) + n, mark);
	return 0;
}

// the member at (what the local at the first offset points at) + offset = local + n
int Opcode_SetAtLocalAdd(OpenBGI_t* o, Thread_t* t) // F2: →
{
	uint8_t mark = 0, none = 0;
	uint32_t l = RdU16(t);
	uint32_t off = RdU16(t);
	uint32_t ref = RdU16(t);
	uint32_t n = (uint32_t)RdSleb(t);
	uint8_t* p = Mem(o, t, Local32(o, t, l, &none) + off);
	Store(o, p, ref >> 14, Local32(o, t, ref & 0x3fff, &mark) + n, mark);
	return 0;
}

// the local at the offset = base + local * n, base an address of the program
int Opcode_SetLocalIndexAbs(OpenBGI_t* o, Thread_t* t) // F4: →
{
	uint8_t mark = 0;
	uint32_t l = RdU16(t);
	uint32_t base = RdU32(t);
	uint32_t ref = RdU16(t);
	uint32_t mul = (uint32_t)RdI16(t);
	uint8_t* p = Local(o, t, l);
	Store(o, p, ref >> 14, Local32(o, t, ref & 0x3fff, &mark) * mul + base, mark);
	return 0;
}

// the local at the first offset = the local at the second + n + local * m
int Opcode_SetLocalIndex(OpenBGI_t* o, Thread_t* t) // F5: →
{
	uint8_t mark = 0;
	uint32_t l = RdU16(t);
	uint32_t b = RdU16(t);
	uint32_t add = (uint32_t)RdI16(t);
	uint32_t ref = RdU16(t);
	uint32_t mul = (uint32_t)RdI16(t);
	uint8_t* p = Local(o, t, l);
	uint32_t v = Local32(o, t, ref & 0x3fff, &mark) * mul + add;
	Store(o, p, ref >> 14, v + Local32(o, t, b, &mark), mark);
	return 0;
}

// ---- blocks ------------------------------------------------------------------------

/* copy the number of bytes after the opcode from src to dst; the two may
 * overlap.  A negative count is a script error (the original takes it as
 * an unsigned one and faults). */
static void CopyBytes(OpenBGI_t* o, Thread_t* t, uint8_t* dst, const uint8_t* src, int32_t n)
{
	if(n < 0)
	{
		char msg[0x100];
		sprintf(msg, MSG_BAD_POINTER, (unsigned)n);
		ScriptError(o, msg, t);
	}
	if(o->vm.follow.live)
		Follow_Copied(o, dst, src, (uint32_t)n);
	memmove(dst, src, (size_t)n);
}

int Opcode_Copy(OpenBGI_t* o, Thread_t* t) // EC: dst, src →
{
	int32_t n = RdSleb(t);
	uint8_t* src = PopMem(o, t);
	uint8_t* dst = PopMem(o, t);
	CopyBytes(o, t, dst, src, n);
	return 0;
}

// the same from the locals at the offset after the opcode
int Opcode_CopyLocal(OpenBGI_t* o, Thread_t* t) // ED: dst →
{
	uint32_t l = RdU16(t);
	int32_t n = RdSleb(t);
	uint8_t* dst = PopMem(o, t);
	CopyBytes(o, t, dst, Local(o, t, l), n);
	return 0;
}
