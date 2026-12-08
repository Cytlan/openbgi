/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * checks.c - operand validators of the graphics and sound instruction
 *            families (declared in src/include/bgi/vm.h, used by the ops_gfx*.c,
 *            ops_snd.c and ops_ext*.c handlers)
 *
 * Each one raises a script error (which never returns) when the operand is
 * out of range and is otherwise a no-op.  They are called with the operand
 * and the thread, so the message gets the thread's context (thread number,
 * program, instruction) prepended; the ranges are those of the original
 * and are repeated on each function.
 */
#include "bgi/vm.h"
#include "bgi/error.h"
#include "bgi/msg.h"
#include "bgi/gfx/bmpops.h"
#include "bgi/core.h"

// format the message `fmt` with the offending value `v` and raise it on thread `t`
#define CHECK_ERROR(o, t, fmt, v)  \
	do                             \
	{                              \
		char msg_[0x100];          \
		sprintf(msg_, (fmt), (v)); \
		ScriptError(o, msg_, (t)); \
	} while(0)

void CheckSeSlot(OpenBGI_t* o, uint32_t slot, Thread_t* t) // 0.. 63: a sound-effect slot
{
	if(slot >= 0x40)
		CHECK_ERROR(o, t, MSG_BAD_SE_SLOT, (int)slot);
}

void CheckPan(OpenBGI_t* o, int32_t pan, Thread_t* t) // 0.. 128: 64 is the centre
{
	if(pan < 0 || pan > 0x80)
		CHECK_ERROR(o, t, MSG_BAD_PAN, pan);
}

void CheckVolume(OpenBGI_t* o, int32_t volume, Thread_t* t) // 0.. 128
{
	if(volume < 0 || volume > 0x80)
		CHECK_ERROR(o, t, MSG_BAD_VOLUME, volume);
}

void CheckBgmChannel(OpenBGI_t* o, uint32_t channel, Thread_t* t) // 0.. 15
{
	if(channel >= 0x10)
		CHECK_ERROR(o, t, MSG_BAD_BGM_CHANNEL, (int)channel);
}

void CheckDivCount(OpenBGI_t* o, int32_t n, Thread_t* t) // 1.. 256: the step count of a text scroll or fade ("90 95", "90 96")
{
	if(n < 1 || n > 0x100)
		CHECK_ERROR(o, t, MSG_BAD_DIV_COUNT, n);
}

void CheckFontNo(OpenBGI_t* o, int32_t no, Thread_t* t) // a font number FontNameByNo knows (0, 1 or a registered face)
{
	if(!FontNameByNo(o, no))
		CHECK_ERROR(o, t, MSG_BAD_FONT_NO, no);
}

void CheckBitmapNo(OpenBGI_t* o, int32_t no, Thread_t* t) // 0.. 1023 up to 1.29 (1.40 too); 0.. 4095; 0.. 16383 from 1.69 build 472 on (BMP_NO_LIMIT)
{
	if(no < 0 || no >= BMP_NO_LIMIT(o))
		CHECK_ERROR(o, t, MSG_BAD_BITMAP_NO, no);
}

void CheckPriority(OpenBGI_t* o, uint32_t prio, Thread_t* t) // a display priority: 0.. 4095; 0 .. 65535 from 1.529 on
{
	if(prio >= (o->engine.profile->gen >= GEN_1_521 ? 0x10000u : 0x1000u))
		CHECK_ERROR(o, t, MSG_BAD_PRIORITY, (int)prio);
}

void ErrBitmapNotRegistered(OpenBGI_t* o, int32_t no, Thread_t* t) // always raises: bitmap `no` has no image
{
	CHECK_ERROR(o, t, MSG_BITMAP_NOT_REGISTERED, no);
}

/* the effect modes the blitters know: 0..9, 0x20..0x27, 0x40,
 * 0x41, 0x80, 0xC0, 0xC1, 0xF0 and 0xFF; anything else is an error.
 * The first builds have fewer of the modes 0..9: 1.29 has 0..3, 1.52
 * 0..4, 1.58 to 1.64 0..5, and 1.66 to 1.69/438 0..7.  The two oldest
 * also number them otherwise: 3 is the dim in 1.29; 3 is the multiply
 * and 4 the dim in 1.52 (neither has the subtraction).  The value is
 * the mode as the blitters number it. */
uint32_t CheckEffectMode(OpenBGI_t* o, uint32_t mode, Thread_t* t)
{
	int gen = (int)o->engine.profile->gen, ok;
	uint32_t last = gen >= GEN_1_69_444 ? 9 : gen >= GEN_1_66 ? 7 : gen >= GEN_1_58 ? 5 : gen >= GEN_1_52 ? 4 : 3;
	if(mode <= last || (mode >= 0x20 && mode <= 0x27) || mode == 0x40 || mode == 0x41)
		ok = 1;
	else
		ok = mode == 0x80 || mode == 0xc0 || mode == 0xc1 || mode == 0xf0 || mode == 0xff;
	if(!ok)
		CHECK_ERROR(o, t, MSG_BAD_EFFECT_MODE, (int)mode);
	if(gen <= GEN_1_29 && mode == 3) // 1.00 .. 1.29
		return 5;
	if(gen == GEN_1_52 && (mode == 3 || mode == 4))
		return mode + 1;
	return mode;
}

void CheckAlpha(OpenBGI_t* o, uint32_t level, Thread_t* t) // 0.. 256: an effect level, the `level` of Bmp_Blit
{
	if(level > 0x100)
		CHECK_ERROR(o, t, MSG_BAD_EFFECT_LEVEL, (int)level);
}

void CheckMixRatio(OpenBGI_t* o, uint32_t ratio, Thread_t* t) // 0.. 256
{
	if(ratio > 0x100)
		CHECK_ERROR(o, t, MSG_BAD_MIX_RATIO, (int)ratio);
}

void CheckTransparency(OpenBGI_t* o, uint32_t level, Thread_t* t) // 0.. 256
{
	if(level > 0x100)
		CHECK_ERROR(o, t, MSG_BAD_TRANSPARENCY, (int)level);
}
