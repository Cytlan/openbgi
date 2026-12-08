/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * ops_base.c - the base instructions of the script VM (the main table,
 * opcodes 00 .. 7F), the VM's sprintf, the watch-mode variants of the
 * writing instructions, the dispatchers of the two-byte families and the
 * filling of the handler tables.  Interface: bgi/vm.h.
 *
 * Every handler has the shape  int op(Thread_t* t)  and returns a scheduler
 * code (0 = continue; docs/dev/vm.md lists the others).  The trailing comment on
 * a handler's signature line gives the opcode and the stack effect
 * "inputs → outputs": the inputs in the order the script pushed them (the
 * last one is on top of the stack and is popped first); the outputs as they
 * are pushed, the last one ending on top.
 * Operands that follow the opcode in the code stream (immediates, size
 * bytes, condition codes) are described in the comment above the handler.
 *
 * The handler tables are static data in the original, one set per engine
 * version.  Here Vm_TablesInit fills them at start-up from registration
 * lists (OpEntry_t) for the selected engine profile, so the one binary
 * runs the scripts of several versions.
 */
#include "bgi/asm.h" // Asm_FamilyName
#include "bgi/vm.h"
#include "bgi/sys.h"
#include "bgi/error.h"
#include "bgi/waitobj.h"
#include "bgi/strutil.h"
#include "bgi/sjis.h"
#include "bgi/msg.h"
#include "bgi/gfx.h"
#include "bgi/gfx/bmpops.h"
#include "bgi/host.h"
#include "bgi/core.h"
#include <math.h>

// ---- push immediates --------------------------------------------------------

// the signed byte after the opcode, sign-extended
static int Opcode_PushI8(OpenBGI_t* o, Thread_t* t) // 00: → v
{
	Thread_Push(t, (uint32_t)(int32_t)(int8_t)RdU8(t));
	return 0;
}

// the signed 16-bit word after the opcode, sign-extended
static int Opcode_PushI16(OpenBGI_t* o, Thread_t* t) // 01: → v
{
	Thread_Push(t, (uint32_t)(int32_t)(int16_t)RdU16(t));
	return 0;
}

static int Opcode_PushI32(OpenBGI_t* o, Thread_t* t) // 02: → v
{
	Thread_Push(t, RdU32(t));
	return 0;
}

/* the address of a local: the frame pointer minus the 16-bit offset after
 * the opcode, tagged as the thread's data area (VM_TAG_DATA) */
static int Opcode_PushLocalAddr(OpenBGI_t* o, Thread_t* t) // 04: → ptr
{
	uint32_t n = RdU16(t);
	Thread_Push(t, (Thread_GetFP(t) - n) | VM_TAG_DATA(o));
	return 0;
}

/* the address of data embedded in the program: this instruction's position
 * plus the signed 16-bit displacement after the opcode, tagged as the
 * thread's code area (VM_TAG_CODE) */
static int Opcode_PushCodeAddr(OpenBGI_t* o, Thread_t* t) // 05: → ptr
{
	int32_t d = (int16_t)RdU16(t);
	Thread_Push(t, (uint32_t)((int32_t)Thread_CurOpIP(t) + d) | VM_TAG_CODE(o));
	return 0;
}

/* a jump or call target: this instruction's position plus the signed 16-bit
 * displacement after the opcode, untagged (as "14" .. "16" expect it) */
static int Opcode_PushCodeOff(OpenBGI_t* o, Thread_t* t) // 06: → addr
{
	int32_t d = (int16_t)RdU16(t);
	Thread_Push(t, (uint32_t)((int32_t)Thread_CurOpIP(t) + d));
	return 0;
}

// ---- loads and stores ------------------------------------------------------

/* A pointer an instruction reads or writes through.  It is never NULL: the
 * original faults there and its process ends.  Here that is a script
 * error as any other bad pointer is (ResolvePtr), so the run ends with a
 * message and the engine lives. */
static BGI_NORETURN void NullPointer(OpenBGI_t* o, Thread_t* t)
{
	char msg[0x100];
	sprintf(msg, MSG_BAD_POINTER, 0u);
	ScriptError(o, msg, t);
}

static void* PopMem(OpenBGI_t* o, Thread_t* t)
{
	void* p = PopPtr(o, t);
	if(!p)
		NullPointer(o, t);
	return p;
}

// .. unless nothing is read or written (n 0)
static void* PopMemN(OpenBGI_t* o, Thread_t* t, uint32_t n)
{
	void* p = PopPtr(o, t);
	if(!p && n)
		NullPointer(o, t);
	return p;
}

/* read one element through a script pointer.  The size byte after the
 * opcode selects it: 0 a signed byte, 1 a signed 16-bit word, 2 a 32-bit
 * dword.  Any other size byte reads an uninitialised stack slot in the
 * original; here 0 is pushed. */
static int Opcode_Load(OpenBGI_t* o, Thread_t* t) // 08: ptr → v
{
	uint8_t mark = Thread_TopMark(t); // (a value read through a marked pointer is marked: follow.h)
	uint8_t* p = (uint8_t*)PopMem(o, t);
	uint8_t sz = RdU8(t);
	uint32_t v;
	switch(sz)
	{
		case 0: v = (uint32_t)(int32_t)(int8_t)p[0]; break;
		case 1:
		{
			int16_t s;
			memcpy(&s, p, 2);
			v = (uint32_t)(int32_t)s;
			break;
		}
		case 2: memcpy(&v, p, 4); break;
		default: v = 0; break;
	}
	if(!mark && o->vm.follow.live && sz <= 2)
		mark = (uint8_t)Follow_Loaded(o, p, 1u << sz, v);
	Thread_PushMarked(t, v, mark);
	return 0;
}

/* write `val` through p as the element the size code `sz` selects (0 byte,
 * 1 16-bit word, 2 dword, as in Opcode_Load); any other code writes nothing */
static void StoreSized(uint8_t* p, uint32_t sz, uint32_t val)
{
	switch(sz)
	{
		case 0: p[0] = (uint8_t)val; break;
		case 1:
		{
			uint16_t s = (uint16_t)val;
			memcpy(p, &s, 2);
			break;
		}
		case 2: memcpy(p, &val, 4); break;
		default: break;
	}
}

// store with the size byte after the opcode, leaving the value on the stack
static int Opcode_StoreKeep(OpenBGI_t* o, Thread_t* t) // 09: ptr, v → v
{
	uint8_t mark = Thread_TopMark(t);
	uint32_t v = Thread_Pop(t);
	uint8_t* p = (uint8_t*)PopMem(o, t);
	uint32_t sz = RdU8(t);
	StoreSized(p, sz, v);
	if((mark || o->vm.follow.live) && sz <= 2)
		Follow_Stored(o, p, 1u << sz, v, mark);
	Thread_PushMarked(t, v, mark);
	return 0;
}

/* 1.685: the same store, but the value does not stay.  The programs of
 * that build use it for a plain assignment and take nothing back. */
static int Opcode_StoreDrop(OpenBGI_t* o, Thread_t* t) // 09 (1.685 on): ptr, v →
{
	uint8_t mark = Thread_TopMark(t);
	uint32_t v = Thread_Pop(t);
	uint8_t* p = (uint8_t*)PopMem(o, t);
	uint32_t sz = RdU8(t);
	StoreSized(p, sz, v);
	if((mark || o->vm.follow.live) && sz <= 2)
		Follow_Stored(o, p, 1u << sz, v, mark);
	return 0;
}

// store with the size byte after the opcode
static int Opcode_Store(OpenBGI_t* o, Thread_t* t) // 0A: v, ptr →
{
	uint8_t* p = (uint8_t*)PopMem(o, t);
	uint8_t mark = Thread_TopMark(t);
	uint32_t v = Thread_Pop(t);
	uint32_t sz = RdU8(t);
	StoreSized(p, sz, v);
	if((mark || o->vm.follow.live) && sz <= 2)
		Follow_Stored(o, p, 1u << sz, v, mark);
	return 0;
}

/* copy a literal from the code stream to *ptr: a count byte follows the
 * opcode, then that many bytes (a string constant, typically) */
static int Opcode_StoreInline(OpenBGI_t* o, Thread_t* t) // 0B: ptr →
{
	uint8_t* p = (uint8_t*)PopMem(o, t);
	uint32_t n = RdU8(t);
	RdBytes(t, p, n);
	return 0;
}

/* store cnt values of one size in consecutive elements from *ptr (an array
 * initialiser); the two bytes after the opcode are the size code and the
 * count.  The value pushed first lands at the lowest address. */
static int Opcode_StoreMulti(OpenBGI_t* o, Thread_t* t) // 0C: ptr, v[cnt] →
{
	static const uint32_t elemSize[3] = {1, 2, 4};
	uint32_t vals[0x100];
	uint32_t sz = RdU8(t), cnt = RdU8(t), i;
	uint8_t* p;
	for(i = 0; i < cnt; i++)
		vals[i] = Thread_Pop(t);
	p = (uint8_t*)PopMem(o, t);
	for(i = cnt; i > 0; i--)
	{
		StoreSized(p, sz, vals[i - 1]);
		if(o->vm.follow.live && sz <= 2)
			Follow_Stored(o, p, 1u << sz, vals[i - 1], 0);
		p += elemSize[sz & 3]; // a size code above 2 reads past the table, as in the original
	}
	return 0;
}

// ---- frame pointer and control flow ---------------------------------------

static int Opcode_PushFp(OpenBGI_t* o, Thread_t* t) // 10: → fp
{
	Thread_Push(t, Thread_GetFP(t));
	return 0;
}

// a frame pointer at or beyond the end of the data area is a script error
static int Opcode_SetFp(OpenBGI_t* o, Thread_t* t) // 11: v →
{
	uint32_t v = Thread_Pop(t);
	if(v >= t->dataSize)
	{
		char msg[0x100];
		sprintf(msg, MSG_SP_OUT_OF_RANGE, (unsigned)v);
		ScriptError(o, msg, t);
	}
	Thread_SetFP(t, v);
	return 0;
}

// a target of 0, or one beyond the end of the code area, is a script error
static int Opcode_Jmp(OpenBGI_t* o, Thread_t* t) // 14: addr →
{
	uint32_t a = Thread_Pop(t);
	if(a == 0 && o->engine.profile->gen >= GEN_1_58) // (1.29 and 1.52 jump there)
		ScriptError(o, MSG_JUMP_TO_NULL, t);
	if(a >= t->codeSize)
	{
		char msg[0x100];
		sprintf(msg, MSG_IP_OUT_OF_RANGE, (unsigned)a);
		ScriptError(o, msg, t);
	}
	Thread_SetIP(t, a);
	return 0;
}

/* conditional jump.  The condition byte after the opcode compares v with 0
 * as a signed value (0: != 0, 1: == 0, 2: > 0, 3: >= 0, 4: <= 0, 5: < 0);
 * the jump is taken when the condition holds, and a target beyond the code
 * area is then a script error.  A condition above 5 tests an uninitialised
 * local in the original; here it is never taken. */
static int Opcode_Jcc(OpenBGI_t* o, Thread_t* t) // 15: v, addr →
{
	uint32_t a = Thread_Pop(t);
	int32_t v = (int32_t)Thread_Pop(t);
	uint8_t cc = RdU8(t);
	int take;
	switch(cc)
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
	{
		if(a >= t->codeSize)
		{
			char msg[0x100];
			sprintf(msg, MSG_IP_OUT_OF_RANGE, (unsigned)a);
			ScriptError(o, msg, t);
		}
		Thread_SetIP(t, a);
	}
	return 0;
}

/* push the return address (the instruction after this one) on the frame
 * stack in the data area, then jump as "14" does; a frame stack that would
 * run past the data area is a script error */
static int Opcode_Call(OpenBGI_t* o, Thread_t* t) // 16: addr →
{
	if(Thread_GetFP(t) + 4 >= t->dataSize)
		ScriptError(o, MSG_STACK_FULL, t);
	FramePush(t, Thread_CurOpIP(t) + 1);
	return Opcode_Jmp(o, t);
}

/* return to the address on the frame stack; at the outermost frame (the
 * start of the thread's part of the data area) the thread ends */
static int Opcode_Ret(OpenBGI_t* o, Thread_t* t) // 17: →
{
	if(Thread_GetFP(t) <= t->dataBase)
		return 4; // outermost frame: the thread ends
	Thread_SetIP(t, FramePop(t));
	return 0;
}

// ---- arithmetic (b is on top) ----------------------------------------------

/* defines the handler of a binary operator: it pops b (the top of the
 * stack) and a, and pushes `expr`, an expression in the uint32_t values a
 * and b (the signed operators cast inside it).  The comparisons and the
 * logical operators push 0 or 1. */
#define BINOP(name, expr)                                            \
	static int name(OpenBGI_t* o, Thread_t* t) /* a, b → a op b */ \
	{                                                                \
		uint32_t b = Thread_Pop(t), a = Thread_Pop(t);               \
		Thread_Push(t, (uint32_t)(expr));                            \
		return 0;                                                    \
	}

/* the same for an operator whose result comes from the engine's own
 * program file when one of its operands does (follow.h): the mark of the
 * operands goes to the result */
#define BINOP_FOLLOW(name, expr)                                     \
	static int name(OpenBGI_t* o, Thread_t* t) /* a, b → a op b */ \
	{                                                                \
		uint8_t mb = Thread_TopMark(t);                              \
		uint32_t b = Thread_Pop(t);                                  \
		uint8_t ma = Thread_TopMark(t);                              \
		uint32_t a = Thread_Pop(t);                                  \
		Thread_PushMarked(t, (uint32_t)(expr), ma | mb);             \
		return 0;                                                    \
	}

/* and for "30" and "31": a value that comes from the program file is
 * equal (`same`) to one that does not, unless that one is 0 or -1 - what
 * a program compares a size or a result with to see whether there was a
 * file at all */
#define BINOP_EQUAL(name, expr, same)                                \
	static int name(OpenBGI_t* o, Thread_t* t) /* a, b → a op b */ \
	{                                                                \
		uint8_t mb = Thread_TopMark(t);                              \
		uint32_t b = Thread_Pop(t);                                  \
		uint8_t ma = Thread_TopMark(t);                              \
		uint32_t a = Thread_Pop(t);                                  \
		uint32_t plain = ma ? b : a;                                 \
		if(ma != mb && plain + 1u > 1u)                              \
			Thread_Push(t, same);                                    \
		else                                                         \
			Thread_Push(t, (uint32_t)(expr));                        \
		return 0;                                                    \
	}

BINOP_FOLLOW(Opcode_Add, a + b)                  // 20: a, b → a + b
BINOP_FOLLOW(Opcode_Sub, a - b)                  // 21: a, b → a - b
BINOP_FOLLOW(Opcode_Mul, (int32_t)a*(int32_t)b)  // 22: a, b → a * b (the low 32 bits)
BINOP_FOLLOW(Opcode_And, a& b)                   // 25: a, b → a & b
BINOP_FOLLOW(Opcode_Or, a | b)                   // 26: a, b → a | b
BINOP_FOLLOW(Opcode_Xor, a ^ b)                  // 27: a, b → a ^ b
BINOP_FOLLOW(Opcode_Shl, a << (b & 31))          // 29: a, b → a << b (the count masked to 5 bits, as the x86 does)
BINOP_FOLLOW(Opcode_Shr, a >> (b & 31))          // 2A: a, b → a >> b (logical)
BINOP_FOLLOW(Opcode_Sar, (int32_t)a >> (b & 31)) // 2B: a, b → a >> b (arithmetic)
BINOP_EQUAL(Opcode_Eq, a == b, 1)                // 30: a, b → a == b
BINOP_EQUAL(Opcode_Ne, a != b, 0)                // 31: a, b → a != b
BINOP(Opcode_Le, (int32_t)a <= (int32_t)b)       // 32: a, b → a <= b (signed)
BINOP(Opcode_Ge, (int32_t)a >= (int32_t)b)       // 33: a, b → a >= b (signed)
BINOP(Opcode_Lt, (int32_t)a < (int32_t)b)        // 34: a, b → a < b (signed)
BINOP(Opcode_Gt, (int32_t)a > (int32_t)b)        // 35: a, b → a > b (signed)
BINOP(Opcode_Land, (a != 0 && b != 0))           // 38: a, b → a && b
BINOP(Opcode_Lor, (a != 0 || b != 0))            // 39: a, b → a || b

/* INT_MIN / -1 (and its remainder) overflows: the original's idiv faults,
 * and the engine reports the fault as a script error.  1 when a, b is that
 * case and the error was raised. */
static int DivOverflow(OpenBGI_t* o, Thread_t* t, int32_t a, int32_t b)
{
	if(b != -1 || a != INT32_MIN)
		return 0;
	ScriptError(o, MSG_SOMETHING_WRONG, t);
	return 1;
}

// signed division; a zero divisor gives -1 instead of a fault
static int Opcode_Div(OpenBGI_t* o, Thread_t* t) // 23: a, b → a / b
{
	uint8_t mb = Thread_TopMark(t);
	int32_t b = (int32_t)Thread_Pop(t);
	uint8_t ma = Thread_TopMark(t);
	int32_t a = (int32_t)Thread_Pop(t);
	Thread_PushMarked(t, b == 0 ? 0xffffffffu : DivOverflow(o, t, a, b) ? 0u : (uint32_t)(a / b), ma | mb);
	return 0;
}

// signed remainder (the sign of the dividend); a zero divisor gives -1
static int Opcode_Mod(OpenBGI_t* o, Thread_t* t) // 24: a, b → a % b
{
	uint8_t mb = Thread_TopMark(t);
	int32_t b = (int32_t)Thread_Pop(t);
	uint8_t ma = Thread_TopMark(t);
	int32_t a = (int32_t)Thread_Pop(t);
	Thread_PushMarked(t, b == 0 ? 0xffffffffu : DivOverflow(o, t, a, b) ? 0u : (uint32_t)(a % b), ma | mb);
	return 0;
}

// 1.685: a zero divisor gives 0x80000000; INT_MIN / -1 is a script error there too
static int Opcode_Div_685(OpenBGI_t* o, Thread_t* t) // 23: a, b → a / b
{
	uint8_t mb = Thread_TopMark(t);
	int32_t b = (int32_t)Thread_Pop(t);
	uint8_t ma = Thread_TopMark(t);
	int32_t a = (int32_t)Thread_Pop(t);
	Thread_PushMarked(t, b == 0 ? 0x80000000u : DivOverflow(o, t, a, b) ? 0u : (uint32_t)(a / b), ma | mb);
	return 0;
}

static int Opcode_Mod_685(OpenBGI_t* o, Thread_t* t) // 24: a, b → a % b
{
	uint8_t mb = Thread_TopMark(t);
	int32_t b = (int32_t)Thread_Pop(t);
	uint8_t ma = Thread_TopMark(t);
	int32_t a = (int32_t)Thread_Pop(t);
	Thread_PushMarked(t, b == 0 ? 0x80000000u : b == -1 ? 0u : (uint32_t)(a % b), ma | mb);
	return 0;
}

static int Opcode_Not(OpenBGI_t* o, Thread_t* t) // 28: a → ~a
{
	uint8_t mark = Thread_TopMark(t);
	Thread_PushMarked(t, ~Thread_Pop(t), mark);
	return 0;
}

static int Opcode_Lnot(OpenBGI_t* o, Thread_t* t) // 3A: a → !a
{
	Thread_Push(t, Thread_Pop(t) == 0);
	return 0;
}

static int Opcode_Select(OpenBGI_t* o, Thread_t* t) // 40: c, tv, f → c ? tv : f
{
	uint32_t f = Thread_Pop(t), tv = Thread_Pop(t), c = Thread_Pop(t);
	Thread_Push(t, c ? tv : f);
	return 0;
}

/* a * b / c with a 64-bit intermediate product (signed); a zero divisor
 * gives 0 */
static int Opcode_Muldiv(OpenBGI_t* o, Thread_t* t) // 42: a, b, c → a * b / c
{
	int32_t c = (int32_t)Thread_Pop(t), b = (int32_t)Thread_Pop(t), a = (int32_t)Thread_Pop(t);
	int64_t p = (int64_t)a * (int64_t)b;
	if(c == 0)
	{ // the original's 64-bit division faults, and the engine reports it; 1.685 gives 0x80000000 instead
		if(o->engine.profile->gen >= GEN_1_678)
		{
			Thread_Push(t, 0x80000000u);
			return 0;
		}
		ScriptError(o, MSG_SOMETHING_WRONG, t);
		Thread_Push(t, 0);
		return 0;
	}
	Thread_Push(t, (uint32_t)(int32_t)(p / c));
	return 0;
}

// radians per unit of an angle in 16.16 degrees: 2 * pi / (65536 * 360)
#define ANGLE_SCALE 2.663161090079238e-07

// the builds 1.521 to 1.651 hold the angle and the sine in single precision (as "44" and the polar map do): 30 degrees give 0x8000, not 0x7fff
static int TrigSingle(const OpenBGI_t* o)
{
	return o->engine.profile->gen >= GEN_1_521 && o->engine.profile->gen <= GEN_1_651;
}

// the sine of an angle in 16.16 degrees; the result is 16.16, truncated
static int Opcode_Sin(OpenBGI_t* o, Thread_t* t) // 48: angle → sin
{
	int32_t a = (int32_t)Thread_Pop(t);
	if(TrigSingle(o))
		Thread_Push(t, (uint32_t)(int32_t)((double)(float)sin((double)(float)((double)a * ANGLE_SCALE)) * 65536.0));
	else
		Thread_Push(t, (uint32_t)(int32_t)(sin((double)a * ANGLE_SCALE) * 65536.0));
	return 0;
}

// the cosine of an angle in 16.16 degrees; the result is 16.16, truncated
static int Opcode_Cos(OpenBGI_t* o, Thread_t* t) // 49: angle → cos
{
	int32_t a = (int32_t)Thread_Pop(t);
	if(TrigSingle(o))
		Thread_Push(t, (uint32_t)(int32_t)((double)(float)cos((double)(float)((double)a * ANGLE_SCALE)) * 65536.0));
	else
		Thread_Push(t, (uint32_t)(int32_t)(cos((double)a * ANGLE_SCALE) * 65536.0));
	return 0;
}

/* 1.492: a * b / c into the 32-bit value at dst.  The product is kept in
 * 32 bits and the division is signed.  A zero divisor stores -1, as "23"
 * gives. */
static int Opcode_MuldivStore(OpenBGI_t* o, Thread_t* t) // 47 (1.492): dst, a, b, c →
{
	int32_t c = (int32_t)Thread_Pop(t), b = (int32_t)Thread_Pop(t), a = (int32_t)Thread_Pop(t);
	uint8_t* dst = (uint8_t*)PopMem(o, t);
	int32_t m = (int32_t)((uint32_t)a * (uint32_t)b);
	int32_t r = c == 0 ? -1 : (c == -1 ? (int32_t)(0u - (uint32_t)m) : m / c);
	memcpy(dst, &r, 4);
	return 0;
}

/* 1.69 build 472 on: atan2(y, x) as an angle in 16.16 degrees, 0 .. 360,
 * measured from the positive x axis towards the positive y axis.  On the
 * y axis (x == 0) the result is 0, 90 or 270 without a computation; the
 * rest is a = atan(y / x) scaled to 16.16 degrees and truncated (-90 .. 90),
 * folded into the right quadrant: x > 0 gives a, plus 360 when y < 0;
 * x < 0 gives 180 + a. */
static int Opcode_Atan2(OpenBGI_t* o, Thread_t* t) // 43 (1.69/472 on): x, y → angle
{
	int32_t y = (int32_t)Thread_Pop(t);
	int32_t x = (int32_t)Thread_Pop(t);
	const double k = 180.0 / 3.141592653589793 * 65536.0;
	int32_t r;
	if(x == 0)
		r = y == 0 ? 0 : y > 0 ? 0x5a0000
							   : 0x10e0000;
	else
	{
		double a = atan((double)y / (double)x); // the sign of y for x > 0, reversed for x < 0
		if(x > 0)
			r = y < 0 ? 0x1680000 - (int32_t)(a * -k) : (int32_t)(a * k);
		else
			r = 0xb40000 - (int32_t)(a * -k);
	}
	Thread_Push(t, (uint32_t)r);
	return 0;
}

/* the 64-bit arithmetic of "50" .. "54" (1.69 build 472 on): *dst = *a op *b
 * on three script pointers to 64-bit values stored as two little-endian
 * dwords each.  `op` is 0 add, 1 subtract, 2 multiply, 3 divide, 4
 * remainder; division and remainder are signed.  A zero divisor is a fault
 * in the original and a script error here; from 1.678 on the quotient is
 * 0x8000000000000000 instead and only the remainder faults.  The remainder
 * by -1 is 0 and the quotient by -1 the plain negation, so the smallest
 * number by -1 is itself - except in the 64-bit program (1.685), which
 * faults there. */
static void Int64Op(OpenBGI_t* o, Thread_t* t, int op)
{
	uint32_t* b = (uint32_t*)PopMem(o, t);
	uint32_t* a = (uint32_t*)PopMem(o, t);
	uint32_t* d = (uint32_t*)PopMem(o, t);
	int64_t va = (int64_t)(((uint64_t)a[1] << 32) | a[0]);
	int64_t vb = (int64_t)(((uint64_t)b[1] << 32) | b[0]);
	int64_t r;
	if(vb == 0 && op >= 3 && !(op == 3 && o->engine.profile->gen >= GEN_1_678))
		ScriptError(o, MSG_SOMETHING_WRONG, t); // the original faults on a zero divisor; 1.678 on gives the quotient 0x8000000000000000 and faults on the remainder only
	if(va == INT64_MIN && vb == -1 && op == 3 && o->engine.profile->gen >= GEN_1_685)
		ScriptError(o, MSG_SOMETHING_WRONG, t); // the 64-bit program divides with the processor, which faults when the quotient does not fit
	switch(op)
	{
		case 0: r = (int64_t)((uint64_t)va + (uint64_t)vb); break;
		case 1: r = (int64_t)((uint64_t)va - (uint64_t)vb); break;
		case 2: r = (int64_t)((uint64_t)va * (uint64_t)vb); break;
		case 3: r = vb == 0 ? INT64_MIN : (vb == -1 ? (int64_t)(0 - (uint64_t)va) : va / vb); break;
		default: r = vb == 0 || vb == -1 ? 0 : va % vb; break;
	}
	d[0] = (uint32_t)r;
	d[1] = (uint32_t)((uint64_t)r >> 32);
}
static int Opcode_Add64(OpenBGI_t* o, Thread_t* t) // 50 (1.69/472 on): dst, a, b →
{
	Int64Op(o, t, 0);
	return 0;
}
static int Opcode_Sub64(OpenBGI_t* o, Thread_t* t) // 51 (1.69/472 on): dst, a, b →
{
	Int64Op(o, t, 1);
	return 0;
}
static int Opcode_Mul64(OpenBGI_t* o, Thread_t* t) // 52 (1.69/472 on): dst, a, b →
{
	Int64Op(o, t, 2);
	return 0;
}
static int Opcode_Div64(OpenBGI_t* o, Thread_t* t) // 53 (1.69/472 on): dst, a, b →
{
	Int64Op(o, t, 3);
	return 0;
}
static int Opcode_Mod64(OpenBGI_t* o, Thread_t* t) // 54 (1.69/472 on): dst, a, b →
{
	Int64Op(o, t, 4);
	return 0;
}

// 1.69 build 472 on: put the string on the clipboard as CF_TEXT; 1 when done
static int Opcode_ClipboardSet(OpenBGI_t* o, Thread_t* t) // 7E (1.69/472 on): text → ok
{
	const char* text = (const char*)PopPtr(o, t);
	Thread_Push(t, (uint32_t)Host_ClipboardSetText(o, text));
	return 0;
}

// ---- memory and strings ----------------------------------------------------

/* The copy of "60".  Up to 1.573 it is a forward copy of four bytes at a
 * time, then of the bytes left over: a target that starts inside the source
 * repeats what was just written.  From 1.584 on overlapping ranges copy as
 * if through a buffer. */
static void ScriptCopy(OpenBGI_t* o, uint8_t* dst, const uint8_t* src, uint32_t n)
{
	uint32_t i;
	if(o->engine.profile->gen > GEN_1_573)
	{
		memmove(dst, src, n);
		return;
	}
	for(i = 0; i + 4 <= n; i += 4)
	{
		uint8_t four[4];
		memcpy(four, src + i, 4);
		memcpy(dst + i, four, 4);
	}
	for(; i < n; i++)
		dst[i] = src[i];
}

static int Opcode_Memcpy(OpenBGI_t* o, Thread_t* t) // 60: dst, src, n →
{
	uint32_t n = Thread_Pop(t);
	void* src = PopMemN(o, t, n);
	void* dst = PopMemN(o, t, n);
	ScriptCopy(o, (uint8_t*)dst, (const uint8_t*)src, n);
	if(o->vm.follow.live)
		Follow_Copied(o, (uint8_t*)dst, (const uint8_t*)src, n);
	return 0;
}

static int Opcode_Memclr(OpenBGI_t* o, Thread_t* t) // 61: dst, n →
{
	uint32_t n = Thread_Pop(t);
	void* dst = PopMemN(o, t, n);
	memset(dst, 0, n);
	return 0;
}

// only the low byte of the value is used
static int Opcode_Memset(OpenBGI_t* o, Thread_t* t) // 62: dst, n, val →
{
	uint32_t val = Thread_Pop(t), n = Thread_Pop(t);
	void* dst = PopMemN(o, t, n);
	memset(dst, (int)(val & 0xff), n);
	return 0;
}

static int Opcode_Memcmp(OpenBGI_t* o, Thread_t* t) // 63: a, b, n → eq
{
	uint32_t n = Thread_Pop(t);
	void* b = PopMemN(o, t, n);
	void* a = PopMemN(o, t, n);
	// bytes that come from the engine's own program file are equal to bytes that do not (follow.h)
	if(o->vm.follow.live && Follow_Has(o, (const uint8_t*)a, n) != Follow_Has(o, (const uint8_t*)b, n))
		Thread_Push(t, 1);
	else
		Thread_Push(t, memcmp(a, b, n) == 0);
	return 0;
}

/* 1.573 on: the length of the vector (x, y, z), truncated.  The builds
 * differ where the numbers are large:
 *   up to 1.651   the operands and the length are single-precision floats
 *                 (a length of 0x7fffffff comes out as 0x80000000);
 *   1.573         the length is converted through 64 bits, and its low 32
 *                 bits are pushed; the later builds push 0x80000000 for a
 *                 length that does not fit;
 *   1.652 on      double precision throughout.
 * Up to 1.651 each square is exact and then rounded to single precision,
 * and the second sum and the root are single precision.  The first sum
 * is double precision in 1.573 and single precision after it. */
static int Opcode_VecLen(OpenBGI_t* o, Thread_t* t) // 44: x, y, z → length
{
	int32_t z = (int32_t)Thread_Pop(t), y = (int32_t)Thread_Pop(t), x = (int32_t)Thread_Pop(t);
	int gen = (int)o->engine.profile->gen;
	double r;
	if(gen >= GEN_1_653)
		r = sqrt((double)x * (double)x + (double)y * (double)y + (double)z * (double)z);
	else
	{
		// volatile: each step is rounded to single precision, whatever the compiler keeps in its registers
		volatile float xx = (float)((double)x * (double)x), yy = (float)((double)y * (double)y), zz = (float)((double)z * (double)z);
		volatile float sum;
		if(gen < GEN_1_588)
			sum = (float)((double)xx + (double)yy + (double)zz); // x² + y² is not rounded before z² is added
		else
		{
			sum = xx + yy;
			sum = sum + zz;
		}
		volatile float root = (float)sqrt((double)sum);
		r = (double)root;
	}
	if(gen < GEN_1_588)
		Thread_Push(t, (uint32_t)(int64_t)r);
	else
		Thread_Push(t, r >= 2147483648.0 ? 0x80000000u : (uint32_t)(int32_t)r);
	return 0;
}

// 1.640 on: the product of two 16.16 numbers, through a 64-bit product
static int Opcode_Fixmul(OpenBGI_t* o, Thread_t* t) // 56: a, b → a * b >> 16
{
	int32_t b = (int32_t)Thread_Pop(t), a = (int32_t)Thread_Pop(t);
	Thread_Push(t, (uint32_t)(((int64_t)a * (int64_t)b) >> 16));
	return 0;
}

// 1.588 on: `count` copies of the element of `size` bytes at `src`, one after the other from `dst`
static int Opcode_ArrayFill(OpenBGI_t* o, Thread_t* t) // 64: dst, size, count, src →
{
	const uint8_t* src = (const uint8_t*)PopPtr(o, t);
	int32_t count = (int32_t)Thread_Pop(t), size = (int32_t)Thread_Pop(t);
	uint8_t* dst = (uint8_t*)PopPtr(o, t);
	if(count <= 0 || size <= 0)
		return 0;
	if(!src || !dst)
	{
		NullPointer(o, t);
		return 0;
	}
	for(int32_t i = 0; i < count; i++)
		memmove(dst + (size_t)i * (size_t)size, src, (size_t)size);
	if(o->vm.follow.live)
		for(int32_t i = 0; i < count; i++)
			Follow_Copied(o, dst + (size_t)i * (size_t)size, src, (uint32_t)size);
	return 0;
}

// 1.588 on: the index of the first of `count` elements of `size` bytes at `array` equal to the one at `key`, or -1
static int Opcode_ArrayFind(OpenBGI_t* o, Thread_t* t) // 65: array, size, count, key → index
{
	const uint8_t* key = (const uint8_t*)PopPtr(o, t);
	int32_t count = (int32_t)Thread_Pop(t), size = (int32_t)Thread_Pop(t);
	const uint8_t* array = (const uint8_t*)PopPtr(o, t);
	int32_t found = -1;
	if(count > 0 && size == 0)
		found = 0; // elements of no bytes are equal: the first one
	else if(count > 0 && size > 0)
	{
		if(!key || !array)
			NullPointer(o, t);
		for(int32_t i = 0; i < count && found < 0; i++)
			if(memcmp(array + (size_t)i * (size_t)size, key, (size_t)size) == 0)
				found = i;
	}
	Thread_Push(t, (uint32_t)found);
	return 0;
}

/* 1.529 on: the byte offset of the first occurrence of `pat` in `s`, or -1
 * when there is none.  A plain byte search (the CRT strstr), unlike the
 * Shift-JIS-aware search of "67". */
static int Opcode_Strstr(OpenBGI_t* o, Thread_t* t) // 66 (1.529 on): s, pat → off
{
	const char* pat = (const char*)PopMem(o, t);
	const char* s = (const char*)PopMem(o, t);
	const char* f = strstr(s, pat);
	if(o->engine.profile->gen >= GEN_1_640 && !o->enc.textUtf8)
	{ // 1.640 on: a match starts at a character, not at the second byte of one
		const char* p = s;
		while(f && p < f)
		{
			p += SjisIsLead((uint8_t)*p) && p[1] ? 2 : 1;
			if(p > f)
				f = strstr(p, pat);
		}
	}
	Thread_Push(t, f ? (uint32_t)(f - s) : 0xffffffffu);
	return 0;
}

/* copy src to dst with every occurrence of `old` replaced by `new` (the
 * search steps over Shift-JIS characters); pushes the number of replacements */
static int Opcode_Strreplace(OpenBGI_t* o, Thread_t* t) // 67: dst, src, old, new → count
{
	char* nw = (char*)PopMem(o, t);
	char* old = (char*)PopMem(o, t);
	char* src = (char*)PopMem(o, t);
	char* dst = (char*)PopMem(o, t);
	if(!*old && o->engine.profile->gen >= GEN_1_647_2)
		ScriptError(o, MSG_SOMETHING_WRONG, t); // 1.647.2 on finds an empty part at every place and never comes back: the original stops on the fault
	Thread_Push(t, (uint32_t)StrReplace(o, dst, src, old, nw));
	return 0;
}

static int Opcode_Strlen(OpenBGI_t* o, Thread_t* t) // 68: s → len
{
	Thread_Push(t, (uint32_t)strlen((char*)PopMem(o, t)));
	return 0;
}

static int Opcode_Streq(OpenBGI_t* o, Thread_t* t) // 69: a, b → eq
{
	char* b = (char*)PopMem(o, t);
	char* a = (char*)PopMem(o, t);
	Thread_Push(t, strcmp(a, b) == 0);
	return 0;
}

/* The string instructions below take their source and destination from the
 * scripts, which freely pass the same buffer as both: the scenario
 * libraries build every file name with `strcat(buf, buf, "x")`, and a
 * `strcpy(s, s)` follows a lower-casing.  The original hands such calls to
 * the CRT's strcpy / sprintf, which write the output as they read the
 * input and so simply append (or copy nothing).  Another CRT may not: the
 * glibc sprintf clears the destination before it reads the arguments, and
 * `strcat(buf, buf, "_N")` then leaves "_N" (the bust shot "bs_a11_d_N"
 * came out as "_N" in Heptagram's fast forward).  So the results are
 * assembled beside the destination and copied in whole, which is what the
 * original's behaviour amounts to for every overlap the scripts produce. */

// copy `n` bytes (NUL included) assembled from up to three pieces into dst, which may overlap any of them
static void StrAssemble(char* dst, const char* a, size_t la, const char* b, size_t lb, const char* c, size_t lc)
{
	char small[0x200];
	size_t n = la + lb + lc + 1;
	char* tmp = n <= sizeof small ? small : (char*)malloc(n);
	memcpy(tmp, a, la);
	memcpy(tmp + la, b, lb);
	memcpy(tmp + la + lb, c, lc);
	tmp[la + lb + lc] = 0;
	memcpy(dst, tmp, n);
	if(tmp != small)
		free(tmp);
}

static int Opcode_Strcpy(OpenBGI_t* o, Thread_t* t) // 6A: dst, src →
{
	char* src = (char*)PopMem(o, t);
	char* dst = (char*)PopMem(o, t);
	if(dst != src)
		memmove(dst, src, strlen(src) + 1);
	return 0;
}

/* dst receives a followed by b (`strcat(buf, buf, "x")` appends).
 *
 * Up to 1.647 the original is the CRT's sprintf(dst, "%s%s", a, b): the
 * bytes of a are written first, then b is measured and written, and the
 * terminator comes last.  A part that lies in dst is therefore read as the
 * writing has left it: `strcat(buf, "x", buf)` gives "xx", not "x" and the
 * old text.
 *
 * From 1.652 on it is two copies byte by byte, each up to its terminator,
 * with a measured again in between.  A copy that writes over the
 * terminator it is reading towards never ends; the original stops on the
 * fault, which is a script error here. */
static int Opcode_Strcat2(OpenBGI_t* o, Thread_t* t) // 6B: dst, a, b →
{
	char* b = (char*)PopMem(o, t);
	char* a = (char*)PopMem(o, t);
	char* dst = (char*)PopMem(o, t);
	size_t la = strlen(a), lb = strlen(b), i;
	if(o->engine.profile->gen >= GEN_1_651)
	{
		char* d;
		if(dst > a && dst <= a + la)
			ScriptError(o, MSG_SOMETHING_WRONG, t);
		for(i = 0; i <= la; i++)
			dst[i] = a[i];
		la = strlen(a);
		lb = strlen(b);
		d = dst + la;
		if(d > b && d <= b + lb)
			ScriptError(o, MSG_SOMETHING_WRONG, t);
		for(i = 0; i <= lb; i++)
			d[i] = b[i];
		return 0;
	}
	if(b + lb >= dst && b + lb < dst + la)
		lb = (size_t)(dst + la - b) + strlen(dst + la); // a is written over b's terminator: b runs on into what follows it
	for(i = 0; i < la; i++)
		dst[i] = a[i];
	for(i = 0; i < lb; i++)
		dst[la + i] = b[i];
	dst[la + lb] = 0;
	return 0;
}

/* decode the first character of a Shift-JIS string: its code, whether it is
 * a double-byte character, and whether it is one that may not start a line
 * (kinsoku; that flag ends on top) */
static int Opcode_Getchar(OpenBGI_t* o, Thread_t* t) // 6C: s → ch, dbcs, kinsoku
{
	char* s = (char*)PopMem(o, t);
	uint32_t ch;
	int dbcs = SjisGetChar(&ch, s);
	Thread_Push(t, ch);
	Thread_Push(t, (uint32_t)dbcs);
	Thread_Push(t, (uint32_t)IsKinsokuChar(o, ch));
	return 0;
}

/* "6C" of 1.653 on: the string's encoding is judged from its bytes
 * (TextSniff) and the first character decoded accordingly; `wide` is the
 * full-width flag rather than "two bytes".  From 1.654 on the byte length of
 * the character is pushed first: s → len, ch, wide, kinsoku.
 *
 * The kinsoku set is kept as Unicode here.  A character of a UTF-8 or a
 * plain ASCII string is looked up as it is.  One of a Shift-JIS string is
 * converted first, and that conversion never succeeds: it asks the system
 * for one character and is given two, the character and its terminator.
 * So no character of a Shift-JIS string is in the set, in every build from
 * 1.652 to 1.685. */
static int Opcode_Getchar_653(OpenBGI_t* o, Thread_t* t) // 6C (1.653 on): s → ch, wide, kinsoku
{
	char* s = (char*)PopMem(o, t);
	uint32_t ch, mode = TextSniff(s);
	int wide;
	int len = TextGetCharMode(&ch, &wide, s, mode);
	if(o->engine.profile->gen >= GEN_1_654)
		Thread_Push(t, (uint32_t)len);
	Thread_Push(t, ch);
	Thread_Push(t, (uint32_t)wide);
	Thread_Push(t, mode == TEXT_SJIS ? 0u : (uint32_t)IsKinsokuCodePoint(ch));
	return 0;
}

/* lower-case the single-byte letters of a Shift-JIS string in place.
 * 1.647.2 alone hands a Shift-JIS string to the C library's _mbslwr, which
 * lower-cases the full-width letters of code page 932 as well (0x8260 ..
 * 0x8279 become 0x8281 .. 0x829A). */
static int Opcode_Strlwr(OpenBGI_t* o, Thread_t* t) // 6D: s →
{
	char* s = (char*)PopMem(o, t);
	if(o->engine.profile->gen <= GEN_1_29)
	{ // 1.00 .. 1.29: the C library's strlwr, byte by byte - the second byte of a two-byte character is lowered like a letter
		uint8_t* p = (uint8_t*)s;
		for(; *p; p++)
			if(*p >= 'A' && *p <= 'Z')
				*p = (uint8_t)(*p + 0x20);
		return 0;
	}
	if(o->engine.profile->gen == GEN_1_647_2 && !o->enc.textUtf8)
	{
		uint8_t* p = (uint8_t*)s;
		while(*p)
		{
			if(Sjis_IsLead(*p) && p[1])
			{
				if(p[0] == 0x82 && p[1] >= 0x60 && p[1] <= 0x79)
					p[1] = (uint8_t)(p[1] + 0x21);
				p += 2;
			}
			else
			{
				if(*p >= 'A' && *p <= 'Z')
					*p = (uint8_t)(*p + 0x20);
				p++;
			}
		}
		return 0;
	}
	SjisStrLwr(o, s);
	return 0;
}

// dst receives src enclosed in the character ch on both sides
static int Opcode_Strquote(OpenBGI_t* o, Thread_t* t) // 6E: dst, src, ch →
{
	uint32_t ch = Thread_Pop(t);
	char* src = (char*)PopMem(o, t);
	char* dst = (char*)PopMem(o, t);
	char q[8];
	size_t lq = 1;
	if(o->enc.textUtf8)
		lq = (size_t)TextPutChar(o, q, ch); // the quote character as the bytes of the current encoding
	else
		q[0] = (char)ch;
	q[lq] = 0;
	StrAssemble(dst, q, lq, src, strlen(src), q, lq);
	return 0;
}

/*
 * the sprintf of "6F".  The format is scanned once; for every conversion
 * one argument is popped from the evaluation stack in order of appearance:
 * an integer for %d %x %X %c, a script pointer for %s.  "%%" is a literal
 * percent sign.  Any other conversion character is a script error.  The
 * text is formatted aside and copied into dst at the end, so that an
 * argument may be the destination itself (the note at StrAssemble above).
 *
 * The original has had three formatters:
 *
 *   up to 1.622      The arguments are collected, 16 at most, and the CRT's
 *                    sprintf is called once.  One more is a script error
 *                    from 1.584 on; before that the original prints what
 *                    lies beyond its 16 places, which is a script error
 *                    here as well.  One flag character (' ', '-', '.';
 *                    '0' from 1.66 on) followed by digits is accepted.
 *   1.636 .. 1.647   One call of the CRT's sprintf for every conversion,
 *                    the text taken from where it ends (strlen).  Any run
 *                    of digits, '.', ' ' and '-' is accepted before the
 *                    type, there is no limit to the conversions, and %f
 *                    prints an integer as a 16.16 fixed-point number.  A
 *                    %c of the value 0 adds nothing.
 *   1.652 on         The same, on UTF-16 text: the format and every
 *                    string are converted first and the result converted
 *                    back.  A width and a precision count characters, not
 *                    bytes.  Up to 1.662 %c takes a UTF-16 unit, which
 *                    comes out in the text encoding ('?' when that has no
 *                    such character); from 1.665 on %c gives the low byte
 *                    of its value again, a 0 included.
 *
 * What is not followed: a string in another encoding than the text mode's
 * is converted by the last formatter and is copied as it is here.
 */

// the flags of one conversion (the text from '%' to the type) for the formatter of 1.652 on
static void FmtFlags(const char* spec, int* left, int* zero, int* width, int* prec)
{
	const char* p = spec + 1;
	*left = *zero = *width = 0;
	*prec = -1;
	for(; *p == '-' || *p == ' ' || *p == '0'; p++)
	{
		if(*p == '-')
			*left = 1;
		else if(*p == '0')
			*zero = 1;
	}
	for(; *p >= '0' && *p <= '9'; p++)
		if(*width < 0x10000)
			*width = *width * 10 + (*p - '0');
	if(*p == '.')
	{
		*prec = 0;
		for(p++; *p >= '0' && *p <= '9'; p++)
			if(*prec < 0x10000)
				*prec = *prec * 10 + (*p - '0');
	}
}

// `n` bytes of s, with `pad` characters of padding before them (or after, with `left`), into [dst, end); the new end of the text
static char* FmtPadded(char* dst, char* end, const char* s, size_t n, int pad, int left, int zero)
{
	int i;
	if(!left)
		for(i = 0; i < pad && dst < end; i++)
			*dst++ = zero ? '0' : ' ';
	if(n > (size_t)(end - dst))
		n = (size_t)(end - dst);
	memcpy(dst, s, n);
	dst += n;
	if(left)
		for(i = 0; i < pad && dst < end; i++)
			*dst++ = ' ';
	*dst = 0;
	return dst;
}

/* %s.  From 1.652 on the width and the precision count the characters of
 * s (UTF-16 units), whose encoding is judged from its bytes; before, they
 * count bytes.  The flag 0 pads a string with zeros, as the original's C
 * library does. */
static char* FmtString(char* dst, char* end, const char* spec, const char* s, int wide)
{
	int left, zero, width, prec, units = 0;
	uint32_t mode = TextSniff(s);
	size_t n = 0;
	FmtFlags(spec, &left, &zero, &width, &prec);
	if(!wide)
	{
		n = strlen(s);
		if(prec >= 0 && n > (size_t)prec)
			n = (size_t)prec;
		return FmtPadded(dst, end, s, n, n < (size_t)width ? width - (int)n : 0, left, zero);
	}
	while(s[n])
	{
		uint32_t c;
		int len = TextGetCharMode(&c, NULL, s + n, mode), u, k;
		for(k = 1; k < len; k++)
			if(!s[n + k])
				len = k; // a character cut short by the end of the string
		u = c >= 0x10000 ? 2 : 1;
		if(prec >= 0 && units + u > prec)
			break;
		units += u;
		n += (size_t)len;
	}
	return FmtPadded(dst, end, s, n, width - units, left, zero);
}

// %c of 1.652 .. 1.662: the UTF-16 unit v in the text encoding; the value 0 is the end of what the conversion printed
static char* FmtCharWide(OpenBGI_t* o, char* dst, char* end, const char* spec, uint32_t v)
{
	int left, zero, width, prec;
	char ch[TEXT_CHAR_MAX];
	size_t n = 0;
	FmtFlags(spec, &left, &zero, &width, &prec);
	v &= 0xffff;
	if(v == 0)
		return left ? dst : FmtPadded(dst, end, ch, 0, width - 1, 0, zero);
	if(v < 0x80)
		ch[n++] = (char)v;
	else if(o->enc.textUtf8)
		n = (size_t)TextPutChar(o, ch, v - 0xd800u < 0x800u ? 0xfffdu : v); // (half of a surrogate pair is no character)
	else
	{
		n = (size_t)Sjis_FromCodePoint(v, ch);
		if(!n)
			ch[n++] = '?';
	}
	return FmtPadded(dst, end, ch, n, width - 1, left, zero);
}

static void VmSprintf(OpenBGI_t* o, Thread_t* t, char* dstOut, const char* fmt)
{
	const int gen = o->engine.profile->gen;
	const char* p = fmt;
	int count = 0;
	char spec[32];
	char out[0x2000]; // the longest text a script formats is a few hundred bytes; a longer one is cut here
	char* dst = out;
	char* const end = out + sizeof out - 1;

	*dst = 0;
	while(*p)
	{
		if(*p != '%')
		{
			if(dst < end)
				*dst++ = *p;
			p++;
			*dst = 0;
			continue;
		}
		{
			const char* start = p;
			const char* q = p + 1;
			char type;
			size_t n;
			int k = 0;
			int taken = 0; // 1.29, 1.52: the conversion is of the three-character form, whose argument is a value
			if(gen <= GEN_1_52)
			{ /* 1.29 and 1.52: the letter stands right behind the '%'.  A '.' there (1.52: or a space) takes
			   * the two characters behind it unseen, with a value from the stack: "%.2d", "% 5x".  The
			   * original hands them to the C library whatever they are.  Here they are a digit and the
			   * letter of a whole number - or "s", which prints "(null)" for the value 0 as the library
			   * does, and is a script error for any other (the library takes the value for an address). */
				if(*q == '.' || (*q == ' ' && gen == GEN_1_52))
				{
					if(!q[1] || !q[2])
						ScriptError(o, MSG_FMT_INCOMPLETE, t);
					if(q[1] < '0' || q[1] > '9' || !strchr("dxXciuos", q[2]))
					{
						char msg[0x100];
						sprintf(msg, MSG_FMT_BAD_TYPE, q[2]);
						ScriptError(o, msg, t);
					}
					q += 2;
					taken = 1;
				}
			}
			else if(gen >= GEN_1_636)
			{ // 1.636 on: any run of digits, '.', ' ' and '-' ("%5d" is taken)
				while((*q >= '0' && *q <= '9') || *q == '.' || *q == ' ' || *q == '-')
					q++;
			}
			else if(*q == ' ' || *q == '-' || *q == '.' || (*q == '0' && gen >= GEN_1_66))
			{ // one flag, then digits; "0" is a flag from 1.66 on
				q++;
				while(*q >= '0' && *q <= '9')
					q++;
			}
			type = *q;
			if(type == 0)
			{
				ScriptError(o, MSG_FMT_INCOMPLETE, t);
			}
			if(type == '%')
			{
				if(dst < end)
					*dst++ = '%';
				*dst = 0;
				p = q + 1;
				continue;
			}
			n = (size_t)(q - start) + 1;
			if(n >= sizeof spec)
				n = sizeof spec - 1;
			memcpy(spec, start, n);
			spec[n] = 0;
			if(type == 'c' && gen >= GEN_1_651 && gen <= GEN_1_662)
			{
				dst = FmtCharWide(o, dst, end, spec, Thread_Pop(t));
			}
			else if(taken && type == 's')
			{
				if(Thread_Pop(t))
					ScriptError(o, MSG_SOMETHING_WRONG, t);
				dst = FmtString(dst, end, spec, "(null)", 0);
			}
			else if(type == 'd' || type == 'x' || type == 'X' || type == 'c' || (taken && (type == 'i' || type == 'u' || type == 'o')))
			{
				int32_t v = (int32_t)Thread_Pop(t);
				k = snprintf(dst, (size_t)(end - dst) + 1, spec, v);
				if(type == 'c' && gen >= GEN_1_636 && gen <= GEN_1_662 && k > 0)
					k = (int)strlen(dst); // the text is taken up to its end: a character of the value 0 adds nothing
			}
			else if(type == 'f' && gen >= GEN_1_636)
			{
				int32_t v = (int32_t)Thread_Pop(t);
				k = snprintf(dst, (size_t)(end - dst) + 1, spec, (double)v * (1.0 / 65536.0));
			}
			else if(type == 's')
			{
				const char* s = (const char*)PopPtr(o, t);
				if(gen >= GEN_1_651 && !s)
					ScriptError(o, MSG_SOMETHING_WRONG, t); // the conversion of the string faults in the original
				if(!s)
					s = "(null)"; // what the original's CRT prints for no string
				dst = FmtString(dst, end, spec, s, gen >= GEN_1_651);
			}
			else
			{
				char msg[0x100];
				sprintf(msg, MSG_FMT_BAD_TYPE, type);
				ScriptError(o, msg, t);
			}
			dst += k < 0 ? 0 : k > end - dst ? end - dst
											 : k;
			if(count >= 8 && gen <= GEN_1_52)
				ScriptError(o, MSG_FMT_TOO_MANY_8, t);
			if(count >= 16 && gen < GEN_1_636)
				ScriptError(o, MSG_FMT_TOO_MANY, t);
			count++;
			p = q + 1;
		}
	}
	if(gen >= GEN_1_08 && gen <= GEN_1_29 && count == 0)
		return; // 1.08 and 1.29 format nothing when the format has no conversion: the target keeps what it had (1.00 copies the format)
	memcpy(dstOut, out, (size_t)(dst - out) + 1);
}

/* format into dst (VmSprintf); the arguments of the conversions follow fmt
 * and dst on the stack, the first conversion's nearest the top */
static int Opcode_Sprintf(OpenBGI_t* o, Thread_t* t) // 6F: args…, dst, fmt →
{
	char* fmt = (char*)PopPtr(o, t);
	char* dst = (char*)PopPtr(o, t);
	VmSprintf(o, t, dst, fmt);
	return 0;
}

// ---- thread-local heap ------------------------------------------------------

/* script error for a request above the profile's local-heap limit (32 MB in
 * 1.69); shared with the global allocation of "80 20" */
void CheckAllocSize(OpenBGI_t* o, uint32_t size, Thread_t* t)
{
	if(size > o->engine.profile->heapLimit || (size == 0 && o->engine.profile->gen >= GEN_1_599))
	{ // (no block of nothing from 1.599 on)
		char msg[0x100];
		sprintf(msg, MSG_ALLOC_TOO_BIG, (int)size, (int)o->engine.profile->heapLimit);
		ScriptError(o, msg, t);
	}
}

/* allocate `size` bytes on the thread's local heap and push the tagged
 * pointer (VM_TAG_HEAP); a size above the heap limit, or a block that would
 * end beyond it, is a script error */
static int Opcode_Lalloc(OpenBGI_t* o, Thread_t* t) // 70: size → p
{
	uint32_t size = Thread_Pop(t), off;
	const uint8_t* was = t->heap->base;
	uint32_t wasSize = t->heap->size;
	CheckAllocSize(o, size, t);
	off = Thread_HeapAlloc(t, size);
	if(o->vm.follow.live && t->heap->base != was)
		Follow_Released(o, was, wasSize); // the heap grew and moved
	if(off + size > o->engine.profile->heapLimit)
		ScriptError(o, MSG_LALLOC_FAILED, t);
	Thread_Push(t, off + VM_TAG_HEAP(o));
	return 0;
}

/* free a local-heap block.  A pointer outside the thread's heap, or one that
 * does not start an allocated block, is a script error; so `ok` is 1
 * whenever the instruction completes. */
static int Opcode_Lfree(OpenBGI_t* o, Thread_t* t) // 71: p → ok
{
	uint32_t p = Thread_Pop(t);
	int ok;
	if((p & VM_TAG_MASK(o)) != VM_TAG_HEAP(o))
	{
		char msg[0x100];
		sprintf(msg, MSG_NOT_LOCAL_PTR, (unsigned)p);
		ScriptError(o, msg, t);
	}
	ok = Thread_HeapFree(t, p & VM_OFFSET_MASK(o));
	if(!ok)
		ScriptError(o, MSG_LFREE_FAILED, t);
	Thread_Push(t, (uint32_t)ok);
	return 0;
}

// ---- watch mode (debugging aid) --------------------------------------------

/* A script registers memory regions with "75"; while watch mode ("74") is
 * on, every writing instruction checks its destination against them and
 * reports a hit in a message box.  The checked handlers replace the plain
 * ones in the main table (SetWatchMode). */

typedef struct WatchNode // one watched region
{
	uint32_t threadId;      // the thread that registered it
	uint32_t addr;          // tagged script address of its first byte
	uint32_t size;          // bytes
	char name[0x100];       // the label given to "75"
	struct WatchNode* next; // singly linked, newest first
} WatchNode_t;

/* register [addr, addr + size) under `name` for thread t; 1 when added, 0 for
 * an empty region (nothing is registered) */
static int WatchAdd(OpenBGI_t* o, uint32_t addr, uint32_t size, const char* name, Thread_t* t)
{
	if(size != 0)
	{
		WatchNode_t* w = (WatchNode_t*)BGI_Alloc(sizeof(WatchNode_t));
		w->threadId = Thread_GetId(t);
		w->addr = addr;
		w->size = size;
		strcpy(w->name, name);
		w->next = o->vm.watchList;
		o->vm.watchList = w;
	}
	return size != 0;
}

// drop every watched region (part of the machine's shutdown and reboot)
void Watch_Clear(OpenBGI_t* o)
{
	WatchNode_t *w = o->vm.watchList, *nx;
	while(w)
	{
		nx = w->next;
		BGI_Free(w);
		w = nx;
	}
	o->vm.watchList = NULL;
}

/* report (a message box, not an error) when the write [ptr, ptr + size)
 * overlaps a watched region.  Regions inside a thread's own areas (code,
 * data, local heap) match only the thread that registered them.  `msg`
 * names the operation in the report. */
static void WatchCheckRange2(OpenBGI_t* o, uint32_t ptr, uint32_t size, Thread_t* t, const char* msg)
{
	WatchNode_t* w;
	uint32_t last = ptr + size - 1;
	for(w = o->vm.watchList; w; w = w->next)
		if(w->addr <= last && ptr < w->addr + w->size)
			break;
	if(!w)
		return;
	{
		uint32_t tag = ptr >> VM_TAG_SHIFT(o);
		if((tag == o->engine.profile->tagCode || tag == o->engine.profile->tagData || tag == o->engine.profile->tagHeap) && w->threadId != Thread_GetId(t))
			return;
	}
	{
		char text[0x400], ctx[0x400];
		sprintf(text, MSG_WATCH_HIT, msg, w->name, (unsigned)w->addr, (int)w->size, (unsigned)ptr, (int)size);
		FormatErrorContext(ctx, text, t);
		MsgBox(o, ctx, "Assertion", OPENBGI_MB_ICONINFO | OPENBGI_MB_SYSTEMMODAL);
	}
}

// check the store of one element (size code sz, as in Opcode_Load) at ptr, then resolve the pointer
static void* WatchCheckStore(OpenBGI_t* o, uint32_t ptr, uint32_t sz, Thread_t* t, const char* msg)
{
	static const uint32_t elemSize[3] = {1, 2, 4};
	WatchCheckRange2(o, ptr, elemSize[sz & 3], t, msg);
	if(!ptr)
		NullPointer(o, t);
	return ResolvePtr(o, ptr, t);
}

// check a write of `size` bytes at ptr, then resolve the pointer
static void* WatchCheckRange(OpenBGI_t* o, uint32_t ptr, uint32_t size, Thread_t* t, const char* msg)
{
	WatchCheckRange2(o, ptr, size, t, msg);
	if(!ptr && size)
		NullPointer(o, t);
	return ResolvePtr(o, ptr, t);
}

// the checked variants of the eight writing instructions; same operands as the plain handlers

static int Opcode_StoreKeepWatch(OpenBGI_t* o, Thread_t* t) // 09: ptr, v → v
{
	uint32_t v = Thread_Pop(t), ptr = Thread_Pop(t), sz = RdU8(t);
	StoreSized((uint8_t*)WatchCheckStore(o, ptr, sz, t, MSG_WATCH_WRITE), sz, v);
	Thread_Push(t, v);
	return 0;
}

static int Opcode_StoreDropWatch(OpenBGI_t* o, Thread_t* t) // 09 (1.685 on): ptr, v →
{
	uint32_t v = Thread_Pop(t), ptr = Thread_Pop(t), sz = RdU8(t);
	StoreSized((uint8_t*)WatchCheckStore(o, ptr, sz, t, MSG_WATCH_WRITE), sz, v);
	return 0;
}

static int Opcode_StoreWatch(OpenBGI_t* o, Thread_t* t) // 0A: v, ptr →
{
	uint32_t ptr = Thread_Pop(t), v = Thread_Pop(t), sz = RdU8(t);
	StoreSized((uint8_t*)WatchCheckStore(o, ptr, sz, t, MSG_WATCH_WRITE), sz, v);
	return 0;
}

static int Opcode_StoreMultiWatch(OpenBGI_t* o, Thread_t* t) // 0C: ptr, v[cnt] →
{
	static const uint32_t elemSize[3] = {1, 2, 4};
	uint32_t vals[0x100];
	uint32_t sz = RdU8(t), cnt = RdU8(t), i, ptr;
	for(i = 0; i < cnt; i++)
		vals[i] = Thread_Pop(t);
	ptr = Thread_Pop(t);
	for(i = cnt; i > 0; i--)
	{
		StoreSized((uint8_t*)WatchCheckStore(o, ptr, sz, t, MSG_WATCH_WRITE), sz, vals[i - 1]);
		ptr += elemSize[sz & 3];
	}
	return 0;
}

static int Opcode_MemcpyWatch(OpenBGI_t* o, Thread_t* t) // 60: dst, src, n →
{
	uint32_t n = Thread_Pop(t);
	void* src = PopPtr(o, t);
	uint32_t dp = Thread_Pop(t);
	ScriptCopy(o, (uint8_t*)WatchCheckRange(o, dp, n, t, MSG_WATCH_WRITE), (const uint8_t*)src, n);
	return 0;
}

static int Opcode_MemclrWatch(OpenBGI_t* o, Thread_t* t) // 61: dst, n →
{
	uint32_t n = Thread_Pop(t), dp = Thread_Pop(t);
	memset(WatchCheckRange(o, dp, n, t, MSG_WATCH_WRITE), 0, n);
	return 0;
}

static int Opcode_MemsetWatch(OpenBGI_t* o, Thread_t* t) // 62: dst, n, val →
{
	uint32_t val = Thread_Pop(t), n = Thread_Pop(t), dp = Thread_Pop(t);
	memset(WatchCheckRange(o, dp, n, t, MSG_WATCH_WRITE), (int)(val & 0xff), n);
	return 0;
}

static int Opcode_StrcpyWatch(OpenBGI_t* o, Thread_t* t) // 6A: dst, src →
{
	char* src = (char*)PopPtr(o, t);
	uint32_t dp = Thread_Pop(t);
	char* dst = (char*)WatchCheckRange(o, dp, (uint32_t)strlen(src) + 1, t, MSG_WATCH_WRITE);
	strcpy(dst, src);
	return 0;
}

// the check follows the write here: the length is only known once the text is formatted
static int Opcode_SprintfWatch(OpenBGI_t* o, Thread_t* t) // 6F: args…, dst, fmt →
{
	char* fmt = (char*)PopPtr(o, t);
	uint32_t dp = Thread_Pop(t);
	char* dst = (char*)ResolvePtr(o, dp, t);
	VmSprintf(o, t, dst, fmt);
	WatchCheckRange2(o, dp, (uint32_t)strlen(dst) + 1, t, MSG_WATCH_WRITE);
	return 0;
}

// swap the eight checked handlers in and out of the main table
static void SetWatchMode(OpenBGI_t* o, int on)
{
	if(on)
	{
		o->vm.optablemain[0x09] = o->engine.profile->gen >= GEN_1_678 ? Opcode_StoreDropWatch : Opcode_StoreKeepWatch;
		o->vm.optablemain[0x0a] = Opcode_StoreWatch;
		o->vm.optablemain[0x0c] = Opcode_StoreMultiWatch;
		o->vm.optablemain[0x60] = Opcode_MemcpyWatch;
		o->vm.optablemain[0x61] = Opcode_MemclrWatch;
		o->vm.optablemain[0x62] = Opcode_MemsetWatch;
		o->vm.optablemain[0x6a] = Opcode_StrcpyWatch;
		o->vm.optablemain[0x6f] = Opcode_SprintfWatch;
	}
	else
	{
		o->vm.optablemain[0x09] = o->engine.profile->gen >= GEN_1_678 ? Opcode_StoreDrop : Opcode_StoreKeep;
		o->vm.optablemain[0x0a] = Opcode_Store;
		o->vm.optablemain[0x0c] = Opcode_StoreMulti;
		o->vm.optablemain[0x60] = Opcode_Memcpy;
		o->vm.optablemain[0x61] = Opcode_Memclr;
		o->vm.optablemain[0x62] = Opcode_Memset;
		o->vm.optablemain[0x6a] = Opcode_Strcpy;
		o->vm.optablemain[0x6f] = Opcode_Sprintf;
	}
}

// turn the write checks on (non-zero) or off for every thread
static int Opcode_WatchMode(OpenBGI_t* o, Thread_t* t) // 74: on →
{
	SetWatchMode(o, Thread_Pop(t) != 0);
	return 0;
}

// register a region to watch (WatchAdd); 0 when its size is 0
static int Opcode_WatchAdd(OpenBGI_t* o, Thread_t* t) // 75: addr, size, name → ok
{
	char* name = (char*)PopPtr(o, t);
	uint32_t size = Thread_Pop(t), addr = Thread_Pop(t);
	Thread_Push(t, (uint32_t)WatchAdd(o, addr, size, name, t));
	return 0;
}

// ---- debugging message boxes -----------------------------------------------

/* a system-modal yes / no question box with the script's text; `flag`
 * selects the default button (yes when non-zero, no otherwise).  Pushes 1
 * when "yes" was chosen. */
static int Opcode_ConfirmBox(OpenBGI_t* o, Thread_t* t) // 78: text, flag → yes
{
	uint32_t flag = Thread_Pop(t);
	char* text = (char*)PopPtr(o, t);
	uint32_t style = (flag ? 0 : OPENBGI_MB_DEFBUTTON2) | OPENBGI_MB_YESNO | OPENBGI_MB_ICONQUESTION | OPENBGI_MB_SYSTEMMODAL;
	return WaitAsk_Box(o, t, text, MSG_CONFIRM, style, OPENBGI_IDYES, 1);
}

// a message box with the text and the thread's context (thread number, program, position)
static int Opcode_DebugMsg(OpenBGI_t* o, Thread_t* t) // 79: text →
{
	char* text = (char*)PopPtr(o, t);
	char body[0x1000], ctx[0x1000];
	sprintf(body, "Message : %s", text);
	FormatErrorContext(ctx, body, t);
	MsgBoxScript(o, ctx, "Display", OPENBGI_MB_ICONINFO | OPENBGI_MB_SYSTEMMODAL);
	return 0;
}

// a message box with the value in decimal and hexadecimal and the thread's context
static int Opcode_DebugNum(OpenBGI_t* o, Thread_t* t) // 7A: v →
{
	uint32_t v = Thread_Pop(t);
	char body[0x1000], ctx[0x1000];
	sprintf(body, "Number : %d ( $%.8x )", (int)v, (unsigned)v);
	FormatErrorContext(ctx, body, t);
	MsgBoxScript(o, ctx, "Assertion", OPENBGI_MB_ICONINFO | OPENBGI_MB_SYSTEMMODAL);
	return 0;
}

/* 1.00: the text alone, under "Assertion" (the later builds add the
 * thread's context and say "Display") */
static int Opcode_DebugMsg100(OpenBGI_t* o, Thread_t* t) // 79 (1.00): text →
{
	char* text = (char*)PopPtr(o, t);
	MsgBoxScript(o, text, "Assertion", OPENBGI_MB_SYSTEMMODAL);
	return 0;
}

// 1.00: the value in decimal and hexadecimal, without the thread's context
static int Opcode_DebugNum100(OpenBGI_t* o, Thread_t* t) // 7A (1.00): v →
{
	uint32_t v = Thread_Pop(t);
	char body[0x100];
	sprintf(body, "%d ( $%.8x )", (int)v, (unsigned)v);
	MsgBoxScript(o, body, "Assertion", OPENBGI_MB_SYSTEMMODAL);
	return 0;
}

/* 1.00 and 1.08: the debugging overlay on or off.  The originals then draw
 * the number of threads over the screen, and the position of each while
 * F11 is held.  OpenBGI draws no overlay: the value is dropped. */
static int Opcode_DebugOverlay100(OpenBGI_t* o, Thread_t* t) // 7C (1.00, 1.08): on →
{
	BGI_UNUSED(o);
	Thread_Pop(t);
	return 0;
}

/* a message box with a hex and ASCII dump of `size` bytes at `mem` under
 * `title`, 16 bytes per line with control bytes shown as spaces; a size
 * outside 1 .. 0x400 is a script error */
static int Opcode_DebugDump(OpenBGI_t* o, Thread_t* t) // 7B: title, mem, size →
{
	int32_t size = (int32_t)Thread_Pop(t);
	uint8_t* mem = (uint8_t*)PopPtr(o, t);
	char* title = (char*)PopPtr(o, t);
	char dump[0x4000], line[0x100], ascii[0x100], text[0x4000];
	int off;

	if(size < 1 || size > 0x400)
	{
		char msg[0x100];
		sprintf(msg, MSG_BAD_DUMP_SIZE, (int)size);
		ScriptError(o, msg, t);
	}
	dump[0] = 0;
	for(off = 0; off < size; off += 16)
	{
		int n = size - off < 16 ? size - off : 16, i;
		line[0] = 0;
		for(i = 0; i < n; i++)
		{
			char tmp[0x100];
			sprintf(tmp, "%s%.2X ", line, mem[off + i]);
			strcpy(line, tmp);
		}
		memcpy(ascii, mem + off, (size_t)n);
		ascii[n] = 0;
		for(i = 0; i < n; i++)
			if((uint8_t)ascii[i] < 0x20)
				ascii[i] = ' ';
		sprintf(text, "%s\n0x%.4X : %s %s", dump, off, line, ascii);
		strcpy(dump, text);
	}
	sprintf(text, "%s\n\n%s", title, dump);
	MsgBoxScript(o, text, o->engine.profile->gen <= GEN_1_00 ? "Assertion" : "memory dump", OPENBGI_MB_SYSTEMMODAL);
	return 0;
}

/* one of the eighteen counters the 64-bit build keeps for its debugging
 * window (the game's dbgmngr._bp shows them): -1 for a number above 17.
 * OpenBGI keeps no such counters; they read 0. */
static int Opcode_DebugCounter(OpenBGI_t* o, Thread_t* t) // 77: n → v
{
	uint32_t n = Thread_Pop(t);
	Thread_Push(t, n <= 17 ? 0u : 0xffffffffu);
	return 0;
}

/* render a hex dump of `len` bytes at `data` into the managed bitmap `bmp`
 * at (x, y) with the given font size and colour (Vm_DebugText) */
static int Opcode_DebugText(OpenBGI_t* o, Thread_t* t) // 7D: bmp, x, y, data, len, fontSize, colour →
{
	uint32_t colour = Thread_Pop(t), fontSize = Thread_Pop(t), len = Thread_Pop(t);
	const void* data = PopPtr(o, t);
	int32_t y = (int32_t)Thread_Pop(t), x = (int32_t)Thread_Pop(t);
	uint32_t bmp = Thread_Pop(t);
	Vm_DebugText(o, bmp, x, y, data, len, (int)fontSize, colour, t);
	return 0;
}

/* "7F" is a build-dependent debugging hook before 1.667, a no-op in most
 * builds; from 1.667 on the byte dispatches the "7F xx" family (Opcode_Sys7F) */
static int Opcode_Nop(OpenBGI_t* o, Thread_t* t) // 7F (before 1.667): →
{
	BGI_UNUSED(t);
	return 0;
}

// ---- sub-table dispatchers --------------------------------------------------

/*
 * Fill one family's 256-entry handler table for the selected engine
 * version.  `fam` names the family in the profile's opcode sets: an opcode
 * the version does not define stays NULL, which raises the original's
 * "undefined instruction" error when a script reaches it; one it defines but
 * no registration covers gets Opcode_NotImplemented.  `list` holds the `n`
 * registrations: each carries the generations it is valid for, and when
 * several cover the opcode for this version the one with the narrowest
 * range wins, so a version-specific variant can sit next to the general
 * handler.  A per-opcode override from the profile (Engine_OpcodeOverride)
 * replaces the opcode set's answer.  Where the oldest builds have an opcode
 * in another form (Engine_OtherFormUpTo), only a registration that ends
 * with that form counts for them.
 */
void Vm_FillTable(OpenBGI_t* o, VmHandler_t* table, OpFamily_t fam, const OpEntry_t* list, size_t n)
{
	int op;
	size_t i;
	EngineGen_t gen = o->engine.profile->gen;
	for(op = 0; op < 256; op++)
	{
		int defined = OpSet_Has(fam, op, gen);
		int ov = Engine_OpcodeOverride(o, fam, op);
		int other = Engine_OtherFormUpTo(fam, op); // the last generation with another form of the opcode (-1: none)
		const OpEntry_t* best = NULL;
		if(ov >= 0)
			defined = ov;
		table[op] = NULL;
		if(!defined)
			continue;
		for(i = 0; i < n; i++)
		{
			const OpEntry_t* e = &list[i];
			if(e->op != op || gen < e->from || gen > e->to)
				continue;
			if((int)gen <= other && (int)e->to > other)
				continue; // a handler of the later form
			if(!best || e->to - e->from < best->to - best->from)
				best = e; // the most specific range wins
		}
		table[op] = best ? best->fn : Opcode_NotImplemented;
	}
}

/* the stand-in for an opcode the profile defines but no handler covers: a
 * script error naming the opcode bytes (two for a family instruction) and
 * the engine version */
int Opcode_NotImplemented(OpenBGI_t* o, Thread_t* t)
{
	uint32_t ip = Thread_CurOpIP(t);
	uint8_t op = t->code[ip];
	char msg[0x100];
	if(op >= 0x7f && op != 0xff && Asm_FamilyName(op))
		sprintf(msg, "Opcode $%02X%02X of engine version %s is not implemented yet", op, t->code[ip + 1], o->engine.profile->name);
	else
		sprintf(msg, "Opcode $%02X of engine version %s is not implemented yet", op, o->engine.profile->name);
	ScriptError(o, msg, t);
	return 0;
}

/* --list-missing: print, family by family, the opcodes the profile defines
 * that still run Opcode_NotImplemented, then their total */
void Vm_ListMissing(OpenBGI_t* o, FILE* out)
{
	const struct
	{
		const char* name;
		VmHandler_t* table;
	} fams[] = {{"main", o->vm.optablemain}, {"7F", o->vm.optable7F}, {"80", o->vm.optable80}, {"81", o->vm.optable81},
		{"90", o->vm.optable90}, {"91", o->vm.optable91}, {"92", o->vm.optable92}, {"A0", o->vm.optableA0},
		{"B0", o->vm.optableB0}, {"C0", o->vm.optableC0}, {"D0", o->vm.optableD0}, {"E0", o->vm.optableE0},
		{"C8", o->vm.optableObgi}};
	size_t f;
	int total = 0;
	for(f = 0; f < BGI_COUNTOF(fams); f++)
	{
		int op, n = 0;
		for(op = 0; op < 256; op++)
		{
			if(fams[f].table[op] != Opcode_NotImplemented)
				continue;
			if(n++ == 0)
				fprintf(out, "%s:", fams[f].name);
			fprintf(out, " %02X", op);
		}
		if(n)
			fprintf(out, "\n");
		total += n;
	}
	fprintf(out, "%s: %d opcodes without a handler\n", o->engine.profile->name, total);
}

// fill every handler table for the selected engine profile; once, before the first instruction
void Vm_TablesInit(OpenBGI_t* o)
{
	Vm_OptableMainInit(o);
	Vm_Optable80Init(o);
	Vm_Optable90Init(o);
	Vm_Optable91Init(o);
	Vm_Optable92Init(o);
	Vm_OptableA0Init(o);
	Vm_OptableB0Init(o);
	Vm_OptableC0Init(o);
	// the families of the later builds (docs/dev/versions.md): no handlers yet
	Vm_FillTable(o, o->vm.optable7F, OPFAM_7F, NULL, 0);
	Vm_Optable81Init(o);
	Vm_FillTable(o, o->vm.optableD0, OPFAM_D0, NULL, 0);
	Vm_FillTable(o, o->vm.optableE0, OPFAM_E0, NULL, 0);
	Vm_OptableObgiInit(o); // OpenBGI's own extensions
}

// the tables of the families that later builds added (docs/dev/versions.md)

/* read the second opcode byte and dispatch through the family table; a
 * sub-opcode without a handler raises the family's "undefined instruction"
 * script error (`errFmt` takes the byte) */
static int Dispatch(OpenBGI_t* o, Thread_t* t, VmHandler_t* table, const char* errFmt)
{
	uint8_t sub = RdU8(t);
	if(!table[sub])
	{
		char msg[0x100];
		sprintf(msg, errFmt, sub);
		ScriptError(o, msg, t);
	}
	return table[sub](o, t);
}

// the dispatchers of the two-byte families; each reads the sub-opcode and runs its handler

static int Opcode_Sys(OpenBGI_t* o, Thread_t* t) // 80: the "80 xx" system family (ops_sys.c)
{
	return Dispatch(o, t, o->vm.optable80, MSG_UNDEF_SYS);
}

static int Opcode_Grp0(OpenBGI_t* o, Thread_t* t) // 90: the "90 xx" graphics family (ops_gfx0.c)
{
	return Dispatch(o, t, o->vm.optable90, MSG_UNDEF_GFX90);
}

static int Opcode_Grp1(OpenBGI_t* o, Thread_t* t) // 91: the "91 xx" graphics family (ops_gfx1.c)
{
	return Dispatch(o, t, o->vm.optable91, MSG_UNDEF_GFX91);
}

static int Opcode_Grp2(OpenBGI_t* o, Thread_t* t) // 92: the "92 xx" graphics family (ops_gfx2.c)
{
	return Dispatch(o, t, o->vm.optable92, MSG_UNDEF_GFX92);
}

static int Opcode_Snd(OpenBGI_t* o, Thread_t* t) // A0: the "A0 xx" sound family (ops_snd.c)
{
	return Dispatch(o, t, o->vm.optableA0, MSG_UNDEF_SND);
}

static int Opcode_Ext0(OpenBGI_t* o, Thread_t* t) // B0: the "B0 xx" extension family (ops_ext0.c)
{
	return Dispatch(o, t, o->vm.optableB0, MSG_UNDEF_EXTB0);
}

static int Opcode_Ext1(OpenBGI_t* o, Thread_t* t) // C0: the "C0 xx" extension family (ops_ext1.c)
{
	return Dispatch(o, t, o->vm.optableC0, MSG_UNDEF_EXTC0);
}

// the dispatchers of the later builds' families
static int Opcode_Sys7F(OpenBGI_t* o, Thread_t* t) // 7F (1.667 on): the "7F xx" family
{
	return Dispatch(o, t, o->vm.optable7F, MSG_UNDEF_SYS7F);
}

static int Opcode_Sys81(OpenBGI_t* o, Thread_t* t) // 81 (1.69/472 on): the "81 xx" system family (ops_sys81.c)
{
	return Dispatch(o, t, o->vm.optable81, MSG_UNDEF_SYS81);
}

static int Opcode_Eval(OpenBGI_t* o, Thread_t* t) // D0 (1.535 on): the "D0 xx" evaluation family
{
	return Dispatch(o, t, o->vm.optableD0, MSG_UNDEF_EVAL);
}

static int Opcode_Ext2(OpenBGI_t* o, Thread_t* t) // E0 (1.588 on): the "E0 xx" extension family
{
	return Dispatch(o, t, o->vm.optableE0, MSG_UNDEF_EXTE0);
}

static int Opcode_Obgi(OpenBGI_t* o, Thread_t* t) // the "C8 xx" OpenBGI extension family (ops_obgi.c)
{
	return Dispatch(o, t, o->vm.optableObgi, MSG_UNDEF_OBGI);
}

int Opcode_User(OpenBGI_t* o, Thread_t* t); // FF: the user-defined instructions "FF xx" (userop.c)

// ---- the main table -----------------------------------------------------

/* register the base instructions and the family dispatchers.  A variant for
 * later generations follows the general entry of its opcode ("6C"); the
 * dispatchers of the families that later builds added come last. */
void Vm_OptableMainInit(OpenBGI_t* o)
{
	static const OpEntry_t ops[] = {
		{0x00, Opcode_PushI8, GEN_FIRST, GEN_LAST},
		{0x01, Opcode_PushI16, GEN_FIRST, GEN_LAST},
		{0x02, Opcode_PushI32, GEN_FIRST, GEN_LAST},
		{0x04, Opcode_PushLocalAddr, GEN_FIRST, GEN_LAST},
		{0x05, Opcode_PushCodeAddr, GEN_FIRST, GEN_LAST},
		{0x06, Opcode_PushCodeOff, GEN_FIRST, GEN_LAST},
		{0x08, Opcode_Load, GEN_FIRST, GEN_LAST},
		{0x09, Opcode_StoreKeep, GEN_FIRST, GEN_LAST},
		{0x09, Opcode_StoreDrop, GEN_1_678, GEN_LAST},
		{0x0a, Opcode_Store, GEN_FIRST, GEN_LAST},
		{0x0b, Opcode_StoreInline, GEN_FIRST, GEN_LAST},
		{0x0c, Opcode_StoreMulti, GEN_FIRST, GEN_LAST},
		{0x10, Opcode_PushFp, GEN_FIRST, GEN_LAST},
		{0x11, Opcode_SetFp, GEN_FIRST, GEN_LAST},
		{0x14, Opcode_Jmp, GEN_FIRST, GEN_LAST},
		{0x15, Opcode_Jcc, GEN_FIRST, GEN_LAST},
		{0x16, Opcode_Call, GEN_FIRST, GEN_LAST},
		{0x17, Opcode_Ret, GEN_FIRST, GEN_LAST},
		{0x20, Opcode_Add, GEN_FIRST, GEN_LAST},
		{0x21, Opcode_Sub, GEN_FIRST, GEN_LAST},
		{0x22, Opcode_Mul, GEN_FIRST, GEN_LAST},
		{0x23, Opcode_Div, GEN_FIRST, GEN_LAST},
		{0x24, Opcode_Mod, GEN_FIRST, GEN_LAST},
		{0x25, Opcode_And, GEN_FIRST, GEN_LAST},
		{0x26, Opcode_Or, GEN_FIRST, GEN_LAST},
		{0x27, Opcode_Xor, GEN_FIRST, GEN_LAST},
		{0x28, Opcode_Not, GEN_FIRST, GEN_LAST},
		{0x29, Opcode_Shl, GEN_FIRST, GEN_LAST},
		{0x2a, Opcode_Shr, GEN_FIRST, GEN_LAST},
		{0x2b, Opcode_Sar, GEN_FIRST, GEN_LAST},
		{0x30, Opcode_Eq, GEN_FIRST, GEN_LAST},
		{0x31, Opcode_Ne, GEN_FIRST, GEN_LAST},
		{0x32, Opcode_Le, GEN_FIRST, GEN_LAST},
		{0x33, Opcode_Ge, GEN_FIRST, GEN_LAST},
		{0x34, Opcode_Lt, GEN_FIRST, GEN_LAST},
		{0x35, Opcode_Gt, GEN_FIRST, GEN_LAST},
		{0x38, Opcode_Land, GEN_FIRST, GEN_LAST},
		{0x39, Opcode_Lor, GEN_FIRST, GEN_LAST},
		{0x3a, Opcode_Lnot, GEN_FIRST, GEN_LAST},
		{0x40, Opcode_Select, GEN_FIRST, GEN_LAST},
		{0x42, Opcode_Muldiv, GEN_FIRST, GEN_LAST},
		{0x43, Opcode_Atan2, GEN_1_69_461, GEN_LAST},
		{0x44, Opcode_VecLen, GEN_FIRST, GEN_LAST},
		{0x47, Opcode_MuldivStore, GEN_1_69_476, GEN_1_529}, // in some builds of 1.69/480 .. 1.530 (1.662 on has another instruction under the number)
		{0x48, Opcode_Sin, GEN_FIRST, GEN_LAST},
		{0x49, Opcode_Cos, GEN_FIRST, GEN_LAST},
		{0x50, Opcode_Add64, GEN_1_69_461, GEN_LAST},
		{0x51, Opcode_Sub64, GEN_1_69_461, GEN_LAST},
		{0x52, Opcode_Mul64, GEN_1_69_461, GEN_LAST},
		{0x53, Opcode_Div64, GEN_1_69_461, GEN_LAST},
		{0x54, Opcode_Mod64, GEN_1_69_461, GEN_LAST},
		{0x56, Opcode_Fixmul, GEN_FIRST, GEN_LAST},
		{0x60, Opcode_Memcpy, GEN_FIRST, GEN_LAST},
		{0x61, Opcode_Memclr, GEN_FIRST, GEN_LAST},
		{0x62, Opcode_Memset, GEN_FIRST, GEN_LAST},
		{0x63, Opcode_Memcmp, GEN_FIRST, GEN_LAST},
		{0x64, Opcode_ArrayFill, GEN_FIRST, GEN_LAST},
		{0x65, Opcode_ArrayFind, GEN_FIRST, GEN_LAST},
		{0x66, Opcode_Strstr, GEN_1_494, GEN_LAST},
		{0x67, Opcode_Strreplace, GEN_FIRST, GEN_LAST},
		{0x68, Opcode_Strlen, GEN_FIRST, GEN_LAST},
		{0x69, Opcode_Streq, GEN_FIRST, GEN_LAST},
		{0x6a, Opcode_Strcpy, GEN_FIRST, GEN_LAST},
		{0x6b, Opcode_Strcat2, GEN_FIRST, GEN_LAST},
		{0x6c, Opcode_Getchar, GEN_FIRST, GEN_LAST},
		{0x6c, Opcode_Getchar_653, GEN_1_651, GEN_LAST},
		{0x6d, Opcode_Strlwr, GEN_FIRST, GEN_LAST},
		{0x6e, Opcode_Strquote, GEN_FIRST, GEN_LAST},
		{0x6f, Opcode_Sprintf, GEN_FIRST, GEN_LAST},
		{0x70, Opcode_Lalloc, GEN_FIRST, GEN_LAST},
		{0x71, Opcode_Lfree, GEN_FIRST, GEN_LAST},
		{0x74, Opcode_WatchMode, GEN_FIRST, GEN_LAST},
		{0x75, Opcode_WatchAdd, GEN_FIRST, GEN_LAST},
		{0x78, Opcode_ConfirmBox, GEN_FIRST, GEN_LAST},
		{0x79, Opcode_DebugMsg, GEN_FIRST, GEN_LAST},
		{0x7a, Opcode_DebugNum, GEN_FIRST, GEN_LAST},
		{0x7b, Opcode_DebugDump, GEN_FIRST, GEN_LAST},
		{0x77, Opcode_DebugCounter, GEN_1_69_476, GEN_LAST},
		{0x7d, Opcode_DebugText, GEN_FIRST, GEN_LAST},
		{0x7e, Opcode_ClipboardSet, GEN_1_69_461, GEN_LAST},
		{0x7f, Opcode_Nop, GEN_FIRST, GEN_1_662}, // a build-dependent debugging hook before 1.667
		{0x80, Opcode_Sys, GEN_FIRST, GEN_LAST},
		{0x90, Opcode_Grp0, GEN_FIRST, GEN_LAST},
		{0x91, Opcode_Grp1, GEN_FIRST, GEN_LAST},
		{0x92, Opcode_Grp2, GEN_FIRST, GEN_LAST},
		{0xa0, Opcode_Snd, GEN_FIRST, GEN_LAST},
		{0xb0, Opcode_Ext0, GEN_FIRST, GEN_LAST},
		{0xc0, Opcode_Ext1, GEN_FIRST, GEN_LAST},
		{0xff, Opcode_User, GEN_FIRST, GEN_LAST},
		{0x7f, Opcode_Sys7F, GEN_1_667, GEN_LAST},
		{0x81, Opcode_Sys81, GEN_1_69_451, GEN_LAST},
		{0xd0, Opcode_Eval, GEN_1_529, GEN_LAST},
		{0xe0, Opcode_Ext2, GEN_1_588, GEN_LAST},
		// the combined instructions of 1.667 and of 1.685 (ops_super.c)
		{0x03, Opcode_PushN, GEN_1_678, GEN_LAST},
		{0x0d, Opcode_StoreImm, GEN_1_678, GEN_LAST},
		{0x0e, Opcode_SetLocal, GEN_1_678, GEN_LAST},
		{0x0f, Opcode_StoreLocal, GEN_1_667, GEN_LAST},
		{0x12, Opcode_AddFp, GEN_1_667, GEN_LAST},
		{0x13, Opcode_JmpRel, GEN_1_678, GEN_LAST},
		{0x15, Opcode_Jcc_667, GEN_1_667, GEN_LAST},
		{0x18, Opcode_LoadAbs, GEN_1_667, GEN_LAST},
		{0x19, Opcode_PushLocal, GEN_1_667, GEN_LAST},
		{0x1a, Opcode_PushLocalAdd, GEN_1_667, GEN_LAST},
		{0x1b, Opcode_PushLocalIndex, GEN_1_667, GEN_LAST},
		{0x1c, Opcode_PushLocalShl, GEN_1_667, GEN_LAST},
		{0x1d, Opcode_MulLocal, GEN_1_667, GEN_LAST},
		{0x1e, Opcode_DivLocal, GEN_1_667, GEN_LAST},
		{0x1f, Opcode_LoadRel, GEN_1_667, GEN_LAST},
		{0x2c, Opcode_AddImm, GEN_1_667, GEN_LAST},
		{0x2d, Opcode_MulImm, GEN_1_667, GEN_LAST},
		{0x2e, Opcode_MuladdImm, GEN_1_667, GEN_LAST},
		{0x2f, Opcode_DivImm, GEN_1_667, GEN_LAST},
		{0x36, Opcode_CmpImm, GEN_1_678, GEN_LAST},
		{0x37, Opcode_JcmpImm, GEN_1_678, GEN_LAST},
		{0x3b, Opcode_Jcmp, GEN_1_667, GEN_LAST},
		{0x3c, Opcode_ShiftImm, GEN_1_667, GEN_LAST},
		{0x3e, Opcode_StoreOp, GEN_1_678, GEN_LAST},
		{0x3f, Opcode_StoreOpImm, GEN_1_678, GEN_LAST},
		{0xe2, Opcode_StoreLocals, GEN_1_678, GEN_LAST},
		{0xe3, Opcode_PushLocals, GEN_1_678, GEN_LAST},
		{0xe4, Opcode_LoadLocalRel, GEN_1_678, GEN_LAST},
		{0xe5, Opcode_LoadLocalIndex, GEN_1_678, GEN_LAST},
		{0xe6, Opcode_StoreLocalAdd, GEN_1_678, GEN_LAST},
		{0xe7, Opcode_StoreLocalIndex, GEN_1_678, GEN_LAST},
		{0xe8, Opcode_SelectLocal, GEN_1_678, GEN_LAST},
		{0xe9, Opcode_StoreAtLocal, GEN_1_678, GEN_LAST},
		{0xea, Opcode_StoreImmAtLocal, GEN_1_678, GEN_LAST},
		{0xec, Opcode_Copy, GEN_1_678, GEN_LAST},
		{0xed, Opcode_CopyLocal, GEN_1_678, GEN_LAST},
		{0xee, Opcode_CallRel, GEN_1_678, GEN_LAST},
		{0xef, Opcode_CallAbs, GEN_1_678, GEN_LAST},
		{0xf0, Opcode_SetAbsAdd, GEN_1_678, GEN_LAST},
		{0xf1, Opcode_SetLocalAdd, GEN_1_678, GEN_LAST},
		{0xf2, Opcode_SetAtLocalAdd, GEN_1_678, GEN_LAST},
		{0xf4, Opcode_SetLocalIndexAbs, GEN_1_678, GEN_LAST},
		{0xf5, Opcode_SetLocalIndex, GEN_1_678, GEN_LAST},
		{0xf7, Opcode_PushAtLocalIndex, GEN_1_678, GEN_LAST},
		{0xf8, Opcode_PushIndexAbs, GEN_1_678, GEN_LAST},
		{0xf9, Opcode_PushIndex, GEN_1_678, GEN_LAST},
		{0xfa, Opcode_LoadIndexAbs, GEN_1_678, GEN_LAST},
		{0xfb, Opcode_LoadIndexLocal, GEN_1_678, GEN_LAST},
		{0x23, Opcode_Div_685, GEN_1_678, GEN_LAST},
		{0x24, Opcode_Mod_685, GEN_1_678, GEN_LAST},
		{OBGI_BYTE, Opcode_Obgi, GEN_FIRST, GEN_LAST},
		// 1.00 and 1.08: the instructions under other numbers, and their own forms (docs/dev/versions.md)
		{0x40, Opcode_Sin, GEN_1_00, GEN_1_00},
		{0x41, Opcode_Cos, GEN_1_00, GEN_1_00},
		{0x79, Opcode_DebugMsg100, GEN_1_00, GEN_1_00},
		{0x7a, Opcode_DebugNum100, GEN_1_00, GEN_1_00},
		{0x7c, Opcode_DebugOverlay100, GEN_1_00, GEN_1_08},
	};
	Vm_FillTable(o, o->vm.optablemain, OPFAM_MAIN, ops, BGI_COUNTOF(ops));
	{ // OpenBGI's own family: at the byte the generation gives it (OBGI_BYTE in every one so far)
		uint8_t at = Engine_ObgiByte(o->engine.profile->gen);
		if(at != OBGI_BYTE && o->vm.optablemain[OBGI_BYTE] == Opcode_Obgi)
			o->vm.optablemain[OBGI_BYTE] = NULL;
		o->vm.optablemain[at] = Opcode_Obgi;
	}
}
