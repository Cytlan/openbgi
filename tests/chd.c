/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * tests/chd.c - unit test of the CHD reader (src/fs/chd.c) behind the
 *               volumes (src/include/bgi/vol.h), of a game played from a
 *               CHD file and of a game on several discs
 *               (src/include/bgi/fs.h); built as test_chd by `make test`
 *
 * The test writes a small disc image itself (a game at its root) into a
 * scratch directory in the temporary directory, which also holds the
 * user data ($BGI_DATA).  The CHD files of that same image are in
 * chdfix.inc, made by MAME's chdman - one for each way the format keeps
 * a hunk (tools/mkchdfix.py makes the file again: `test_chd --iso FILE`
 * writes the image for it).  The groups, in the order they run:
 *
 *   formats  - every CHD lists the image's files and gives their bytes,
 *              whole (Vol_Load) and in odd pieces at odd places
 *              (Vol_OpenStream); its entries are streamed, not stored
 *   refused  - a CHD cut short is none; one with changed bytes does not
 *              give the files of the changed hunks (the check values);
 *              a version before 5 and a Zstandard one are no volumes
 *   mount    - Fs_IsArchive and Fs_IsChd, Fs_GameFolder without ".chd",
 *              Fs_MountArchive: the files read through Fs_*, with a seek
 *   discs    - a game on two discs: the second, beside the first, is
 *              found by the file the game asks for (Fs_DiscFind) and
 *              laid under the game (Fs_AttachDisc); its files at its
 *              root are the game's then, the first disc's own stay, a
 *              file in a folder of it comes when asked for
 *              (Fs_DiscProvide); a disc is not taken twice
 *
 * The scratch directory is removed at the end.
 */
#include "bgi/core.h"
#include "bgi/fs.h"
#include "bgi/host.h"
#include "host/os.h"
#include "bgi/vol.h"

#include "testhost.h"

#include <stdio.h>

#include "check.h"
#include "chdfix.inc"

#define SECTOR 2048u

// ---- the image ---------------------------------------------------------------------------------------

// a file of the image to write: at the root, or (dir) in the folder "DISC2"
typedef struct Item
{
	const char* name; // as the primary tree has it ("NAME.EXT;1")
	const uint8_t* data;
	uint32_t size;
	int dir;
} Item_t;

static void Both32(uint8_t* p, uint32_t v)
{
	p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8), p[2] = (uint8_t)(v >> 16), p[3] = (uint8_t)(v >> 24);
	p[4] = (uint8_t)(v >> 24), p[5] = (uint8_t)(v >> 16), p[6] = (uint8_t)(v >> 8), p[7] = (uint8_t)v;
}

static size_t Record(uint8_t* p, uint32_t lba, uint32_t size, unsigned flags, const char* name, size_t nameLen)
{
	size_t len = 33 + nameLen + ((nameLen & 1) ? 0 : 1);
	memset(p, 0, len);
	p[0] = (uint8_t)len;
	Both32(p + 2, lba);
	Both32(p + 10, size);
	p[18] = 120, p[19] = 5, p[20] = 17, p[21] = 12, p[22] = 34, p[23] = 56;
	p[25] = (uint8_t)flags;
	p[28] = 1, p[31] = 1;
	p[32] = (uint8_t)nameLen;
	memcpy(p + 33, name, nameLen);
	return len;
}

/* An ISO 9660 image of `n` files (primary tree only): the root at sector
 * 18, the folder "DISC2" at 19 when a file is in it, the files from 20
 * on; `sectors` in all, the rest zeros.  malloc'ed. */
static uint8_t* MakeIso(const Item_t* items, int n, uint32_t sectors)
{
	uint8_t* img = (uint8_t*)calloc(sectors, SECTOR);
	uint8_t *pvd = img + 16 * SECTOR, *root = img + 18 * SECTOR, *sub = img + 19 * SECTOR;
	uint32_t lba = 20;
	size_t ro, so;
	int i, haveDir = 0;
	for(i = 0; i < n; i++)
		haveDir |= items[i].dir;
	pvd[0] = 1;
	memcpy(pvd + 1, "CD001", 5);
	pvd[6] = 1;
	Both32(pvd + 80, sectors);
	pvd[128] = 0, pvd[129] = 8, pvd[130] = 8, pvd[131] = 0;
	Record(pvd + 156, 18, SECTOR, 2, "\0", 1);
	img[17 * SECTOR] = 255;
	memcpy(img + 17 * SECTOR + 1, "CD001", 5);
	ro = Record(root, 18, SECTOR, 2, "\0", 1);
	ro += Record(root + ro, 18, SECTOR, 2, "\1", 1);
	so = Record(sub, 19, SECTOR, 2, "\0", 1);
	so += Record(sub + so, 18, SECTOR, 2, "\1", 1);
	if(haveDir)
		ro += Record(root + ro, 19, SECTOR, 2, "DISC2", 5);
	for(i = 0; i < n; i++)
	{
		if(items[i].dir)
			so += Record(sub + so, lba, items[i].size, 0, items[i].name, strlen(items[i].name));
		else
			ro += Record(root + ro, lba, items[i].size, 0, items[i].name, strlen(items[i].name));
		memcpy(img + (size_t)lba * SECTOR, items[i].data, items[i].size);
		lba += (items[i].size + SECTOR - 1) / SECTOR;
	}
	return img;
}

#define GAME_SECTORS 32u
#define TEXT_SIZE    8000u
#define WAVE_SIZE    8000u
#define RAMP_SIZE    6000u

static uint8_t gText[TEXT_SIZE], gWave[WAVE_SIZE], gRamp[RAMP_SIZE];
static const uint8_t kBoot[] = "PackFile    \0\0\0\0";
static uint8_t* gIso; // the game's image

// the game's files: words, a slow wave of 16-bit samples, steps
static void MakeGame(void)
{
	static const char* const kWords[] = {"the ", "game ", "asks ", "for ", "a ", "disc ", "image ", "of ", "its ", "own ", "kind.\r\n"};
	Item_t items[5];
	uint32_t i, seed = 12345, at = 0;
	while(at < TEXT_SIZE)
	{
		const char* w;
		seed = seed * 1103515245u + 12345u;
		w = kWords[(seed >> 16) % 11];
		for(; *w && at < TEXT_SIZE; w++)
			gText[at++] = (uint8_t)*w;
	}
	for(i = 0; i + 1 < WAVE_SIZE; i += 2)
	{ // a triangle of a few hundred samples, two channels a little apart
		uint32_t ph = (i / 4 * 37 + (i & 2) * 50) % 1200;
		int32_t v = (int32_t)(ph < 600 ? ph : 1200 - ph) * 40 - 12000;
		gWave[i] = (uint8_t)v;
		gWave[i + 1] = (uint8_t)((uint32_t)v >> 8);
	}
	for(i = 0; i < RAMP_SIZE; i++)
		gRamp[i] = (uint8_t)(i / 100);
	items[0].name = "SYSTEM.ARC;1", items[0].data = kBoot, items[0].size = 16, items[0].dir = 0;
	items[1].name = "TEXT.ARC;1", items[1].data = gText, items[1].size = TEXT_SIZE, items[1].dir = 0;
	items[2].name = "WAVE.ARC;1", items[2].data = gWave, items[2].size = WAVE_SIZE, items[2].dir = 0;
	items[3].name = "RAMP.ARC;1", items[3].data = gRamp, items[3].size = RAMP_SIZE, items[3].dir = 0;
	items[4].name = "EMPTY.DAT;1", items[4].data = kBoot, items[4].size = 0, items[4].dir = 0;
	gIso = MakeIso(items, 5, GAME_SECTORS);
}

static char gDir[0x400];

static void WriteFile(const char* path, const uint8_t* data, size_t n)
{
	FILE* f = fopen(path, "wb");
	CHECK(f != NULL);
	if(f)
	{
		CHECK(fwrite(data, 1, n, f) == n);
		fclose(f);
	}
}

static void PathIn(char* out, size_t n, const char* name)
{
	snprintf(out, n, "%s/%s", gDir, name);
}

// ---- formats -----------------------------------------------------------------------------------------

// the entry's bytes through a stream, in pieces of `step` bytes from the end to the start, against `want`
static int StreamEquals(Vol_t* v, const VolEntry_t* e, const uint8_t* want, uint32_t step)
{
	VolStream_t* s = Vol_OpenStream(v, e);
	uint8_t buf[5000];
	uint64_t pos = e->size;
	int ok = s != NULL;
	while(ok && pos)
	{
		uint32_t n = pos < step ? (uint32_t)pos : step;
		pos -= n;
		ok = VolStream_Read(s, pos, buf, n) == n && memcmp(buf, want + pos, n) == 0;
	}
	ok = ok && VolStream_Read(s, e->size, buf, 1) == 0;                           // nothing past the end
	ok = ok && (e->size < 10 || VolStream_Read(s, e->size - 10, buf, 100) == 10); // .. and the rest before it
	VolStream_Close(s);
	return ok;
}

static void CheckChd(OpenBGI_t* o, const char* path)
{
	static const struct
	{
		const char* key;
		const uint8_t* data;
		uint32_t size;
	} kWant[] = {{"empty.dat", kBoot, 0}, {"ramp.arc", gRamp, RAMP_SIZE}, {"system.arc", kBoot, 16}, {"text.arc", gText, TEXT_SIZE},
		{"wave.arc", gWave, WAVE_SIZE}};
	Vol_t* v = Vol_Open(o, path);
	uint32_t i;
	CHECK(v != NULL);
	if(!v)
		return;
	CHECK(Vol_Count(v) == 5);
	for(i = 0; i < 5 && i < Vol_Count(v); i++)
	{
		const VolEntry_t* e = Vol_At(v, i);
		size_t n = 0;
		uint8_t* d;
		uint64_t off;
		CHECK(strcmp(e->key, kWant[i].key) == 0);
		CHECK(e->size == kWant[i].size && e->readable && e->streamed && !e->stored);
		CHECK(Vol_OpenStored(v, e, &off) == NULL);
		d = Vol_Load(v, e, &n);
		CHECK(d && n == kWant[i].size && memcmp(d, kWant[i].data, n) == 0);
		free(d);
		CHECK(StreamEquals(v, e, kWant[i].data, 4999));
		CHECK(StreamEquals(v, e, kWant[i].data, 1777));
	}
	Vol_Close(v);
}

static void TestFormats(OpenBGI_t* o)
{
	size_t i;
	for(i = 0; i < BGI_COUNTOF(kChdFix); i++)
	{
		char path[0x440], name[64];
		snprintf(name, sizeof name, "%s.chd", kChdFix[i].name);
		PathIn(path, sizeof path, name);
		WriteFile(path, kChdFix[i].data, kChdFix[i].size);
		printf("  %s\n", kChdFix[i].name);
		if(kChdFix[i].refused)
		{
			CHECK(Fs_IsChd(o, path));
			CHECK(Vol_Open(o, path) == NULL);
		}
		else
			CheckChd(o, path);
	}
}

// ---- refused -----------------------------------------------------------------------------------------

static void TestRefused(OpenBGI_t* o)
{
	const ChdFix_t* fix = &kChdFix[0]; // (the CD of deflated hunks)
	uint8_t* d = (uint8_t*)malloc(fix->size);
	char path[0x440];
	Vol_t* v;
	// cut short: the table of the hunks is at the end
	PathIn(path, sizeof path, "cut.chd");
	WriteFile(path, fix->data, fix->size - 40);
	CHECK(Vol_Open(o, path) == NULL);
	// a version before 5
	memcpy(d, fix->data, fix->size);
	d[15] = 4;
	PathIn(path, sizeof path, "old.chd");
	WriteFile(path, d, fix->size);
	CHECK(Fs_IsChd(o, path));
	CHECK(Vol_Open(o, path) == NULL);
	// bytes changed all through the file: no list at all, or files whose hunks fail their check values
	memcpy(d, fix->data, fix->size);
	{
		size_t at;
		int bad = 0;
		uint32_t i;
		for(at = 200; at + 200 < fix->size; at += 97)
			d[at] ^= 0x55;
		PathIn(path, sizeof path, "bad.chd");
		WriteFile(path, d, fix->size);
		v = Vol_Open(o, path);
		for(i = 0; v && i < Vol_Count(v); i++)
		{
			size_t n = 0;
			uint8_t* got = Vol_Load(v, Vol_At(v, i), &n);
			bad += Vol_At(v, i)->size > 16 && !got;
			free(got);
		}
		CHECK(!v || bad >= 3); // (no list at all, or the three large files unreadable)
		Vol_Close(v);
	}
	free(d);
}

// ---- mount -------------------------------------------------------------------------------------------

static void TestMount(OpenBGI_t* o)
{
	char path[0x440], folder[0x440], want[0x440];
	FsFile_t* f;
	uint8_t buf[600];
	PathIn(path, sizeof path, "Game Disc.CHD");
	WriteFile(path, kChdFix[0].data, kChdFix[0].size);
	CHECK(Fs_IsArchive(o, path) && Fs_IsChd(o, path));
	PathIn(folder, sizeof folder, "game.iso");
	WriteFile(folder, gIso, GAME_SECTORS * SECTOR);
	CHECK(Fs_IsArchive(o, folder) && !Fs_IsChd(o, folder));
	CHECK(Fs_GameFolder(o, path, folder, sizeof folder));
	snprintf(want, sizeof want, "%s/data/games/Game Disc/", gDir);
	CHECK(strcmp(folder, want) == 0);
	CHECK(Host_SetGameDir(o, folder));
	CHECK(Fs_MountArchive(o, path));
	CHECK(Fs_FileAttrs(o, "text.arc") == OPENBGI_ATTR_ARCHIVE);
	f = Fs_FileOpenRead(o, "TEXT.ARC");
	CHECK(f != NULL);
	if(f)
	{
		CHECK(Fs_FileSize(f) == TEXT_SIZE);
		CHECK(Fs_FileRead(f, buf, 600) == 600 && memcmp(buf, gText, 600) == 0);
		CHECK(Fs_FileSeek(f, 5000) && Fs_FileRead(f, buf, 600) == 600 && memcmp(buf, gText + 5000, 600) == 0);
		CHECK(Fs_FileSeek(f, TEXT_SIZE - 100) && Fs_FileRead(f, buf, 600) == 100 && memcmp(buf, gText + TEXT_SIZE - 100, 100) == 0);
		CHECK(Fs_FileRead(f, buf, 600) == 0);
		Fs_FileClose(f);
	}
	{ // two files open at once, read in turn
		FsFile_t *a = Fs_FileOpenRead(o, "wave.arc"), *b = Fs_FileOpenRead(o, "ramp.arc");
		uint32_t at;
		CHECK(a && b);
		for(at = 0; a && b && at + 600 <= RAMP_SIZE; at += 600)
		{
			CHECK(Fs_FileRead(a, buf, 600) == 600 && memcmp(buf, gWave + at, 600) == 0);
			CHECK(Fs_FileRead(b, buf, 600) == 600 && memcmp(buf, gRamp + at, 600) == 0);
		}
		Fs_FileClose(a);
		Fs_FileClose(b);
	}
	Fs_Unmount(o);
}

// ---- discs -------------------------------------------------------------------------------------------

static void TestDiscs(OpenBGI_t* o)
{
	static const uint8_t kVoice[] = "the voices of disc two", kMarker[] = "2", kOther[] = "not the game's own";
	Item_t items[4];
	uint8_t* iso;
	char dir[0x440], one[0x440], two[0x440], three[0x440], found[0x440], folder[0x440], key[0x100];
	FsFile_t* f;
	uint8_t buf[64];
	snprintf(dir, sizeof dir, "%s/discs", gDir);
	TestHost_Mkdir(dir);
	snprintf(one, sizeof one, "%s/Game 1.chd", dir);
	snprintf(two, sizeof two, "%s/Game 2.iso", dir);
	snprintf(three, sizeof three, "%s/Other.iso", dir);
	WriteFile(one, kChdFix[0].data, kChdFix[0].size);
	// the second disc: its marker and a file of the first disc's name at the root, the voices in a folder
	items[0].name = "GAMEDISC2;1", items[0].data = kMarker, items[0].size = 1, items[0].dir = 0;
	items[1].name = "TEXT.ARC;1", items[1].data = kOther, items[1].size = 18, items[1].dir = 0;
	items[2].name = "VOICE.ARC;1", items[2].data = kVoice, items[2].size = 22, items[2].dir = 1;
	iso = MakeIso(items, 3, 24);
	WriteFile(two, iso, 24 * SECTOR);
	free(iso);
	// an image that is none of the game's
	items[0].name = "README.TXT;1";
	iso = MakeIso(items, 1, 24);
	WriteFile(three, iso, 24 * SECTOR);
	free(iso);

	CHECK(Fs_AttachDisc(o, two) == -1); // nothing is mounted
	CHECK(Fs_GameFolder(o, one, folder, sizeof folder) && Host_SetGameDir(o, folder));
	CHECK(Fs_MountArchive(o, one));
	CHECK(Fs_DiscCount(o) == 0);
	// what the game asks for, as a key
	Host_ExeDir(o, found, sizeof found);
	snprintf(folder, sizeof folder, "%sGameDisc2", found);
	CHECK(Fs_DiscKey(o, folder, key, sizeof key) && strcmp(key, "gamedisc2") == 0);
	CHECK(!Fs_DiscKey(o, "Q:\\elsewhere\\x", key, sizeof key));
	CHECK(Fs_FileAttrs(o, "GameDisc2") == OPENBGI_INVALID_ATTRS);
	CHECK(!Fs_DiscProvide(o, "gamedisc2") && !Fs_DiscHas(o, "gamedisc2"));
	// the disc that holds it is beside the game's; the other image is not it
	CHECK(Fs_DiscHolds(o, two, "gamedisc2") && Fs_DiscHolds(o, two, "voice.arc") && !Fs_DiscHolds(o, three, "gamedisc2"));
	CHECK(!Fs_DiscHolds(o, one, "gamedisc2") && !Fs_DiscHolds(o, dir, "gamedisc2"));
	found[0] = 0;
	CHECK(Fs_DiscFind(o, "gamedisc2", found, sizeof found) && strcmp(found, two) == 0);
	CHECK(!Fs_DiscFind(o, "nosuch.arc", found, sizeof found));
	// laid under the game
	CHECK(Fs_AttachDisc(o, one) == -1); // the game itself
	CHECK(Fs_AttachDisc(o, two) == 3);
	CHECK(Fs_AttachDisc(o, two) == -1); // not twice
	CHECK(Fs_DiscCount(o) == 1 && strcmp(Fs_DiscPath(o, 0), two) == 0);
	CHECK(Fs_FileAttrs(o, "GameDisc2") == OPENBGI_ATTR_ARCHIVE && Fs_DiscHas(o, "gamedisc2") && Fs_DiscProvide(o, "gamedisc2"));
	CHECK(!Fs_DiscFind(o, "gamedisc2", found, sizeof found)); // (the disc is the game's now)
	f = Fs_FileOpenRead(o, "text.arc");                       // the first disc's own stays
	CHECK(f && Fs_FileSize(f) == TEXT_SIZE && Fs_FileRead(f, buf, 64) == 64 && memcmp(buf, gText, 64) == 0);
	Fs_FileClose(f);
	CHECK(!Fs_DiscHas(o, "text.arc"));
	// a file in a folder of the disc: there under that folder's name, and the game directory's once asked for
	CHECK(Fs_FileAttrs(o, "DISC2\\voice.arc") == OPENBGI_ATTR_ARCHIVE && Fs_FileAttrs(o, "voice.arc") == OPENBGI_INVALID_ATTRS);
	CHECK(!Fs_DiscProvide(o, "nosuch.arc"));
	CHECK(Fs_DiscProvide(o, "voice.arc"));
	f = Fs_FileOpenRead(o, "voice.arc");
	CHECK(f && Fs_FileSize(f) == 22 && Fs_FileRead(f, buf, 64) == 22 && memcmp(buf, kVoice, 22) == 0);
	Fs_FileClose(f);
	CHECK(Fs_DiscHas(o, "voice.arc"));
	Fs_Unmount(o);
	CHECK(Fs_DiscCount(o) == 0);
}

int main(int argc, char** argv)
{
	char data[0x420], cwd[0x400];
	OpenBGI_t* o;
	MakeGame();
	if(argc == 3 && strcmp(argv[1], "--iso") == 0)
	{ // the image the CHD files of chdfix.inc are made from (tools/mkchdfix.py)
		FILE* f = fopen(argv[2], "wb");
		int ok = f && fwrite(gIso, SECTOR, GAME_SECTORS, f) == GAME_SECTORS;
		if(f)
			fclose(f);
		return !ok;
	}
	o = OpenBGI_New(OS_Host()); // the engine whose code the test runs
	if(!o)
		return 1;
	OS_Init();
	TestHost_ScratchName(gDir, sizeof gDir, "openbgi_chd");
	TestHost_Mkdir(gDir);
	snprintf(data, sizeof data, "%s/data", gDir);
	TestHost_SetEnv("BGI_DATA", data);
	OS_NativeAbsolute(".", cwd, sizeof cwd);

	printf("formats\n");
	TestFormats(o);
	printf("refused\n");
	TestRefused(o);
	printf("mount\n");
	TestMount(o);
	printf("discs\n");
	TestDiscs(o);

	Fs_Unmount(o);
	TestHost_Chdir(cwd);
	TestHost_RemoveTree(gDir);
	free(gIso);
	if(gFails)
	{
		printf("chd: %d checks failed\n", gFails);
		return 1;
	}
	printf("chd: all tests passed\n");
	return 0;
}
