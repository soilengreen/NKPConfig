// ccipatch.cpp - patch of the CCI loader (Repackinator "Hermes attach")
// NKPConfig 2.16 - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026
//
// Copyright (C) 2026 soilengreen and Claude (Anthropic)
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License version 2 as published
// by the Free Software Foundation. It is distributed WITHOUT ANY WARRANTY;
// see the file COPYING for details.
//
// The same patch as parchear_loader_cci.bat on the PC:
// the loader drops the .cci files if the kernel is not Cerbios (a "je"
// after checking the extension). With NKPatcher 1.2 the .cci can be
// mounted, so that jump becomes 6 NOP (0F 84 xx xx xx xx -> 90 x 6) and
// the SHA1 of the section is updated. With Cerbios the loader still works.

#include <string.h>
#include "ccipatch.h"

// patterns before the jump (-1 = any byte); after them: 0F 84 or 90 90
static const short g_p_old[] = {	// old loader
	0x88,0x18,0x8A,0x84,0x24,-1,-1,0x00,0x00,0x41,0x3A,0xC3,0x89,0x4C,0x24,-1 };
static const short g_p_cso[] = {	// new loader (.cso)
	0xC6,0x00,0x01,0x80,0xBC,0x24,-1,-1,0x00,0x00,0x01,0xC7,0x44,0x24,-1,0x01,0x00,0x00,0x00 };
static const short g_p_new2[] = {	// new loader 2
	0x80,0xBC,0x24,-1,-1,0x00,0x00,0x01,0x8B,0x8C,0x24,-1,-1,0x00,0x00,0xC6,0x01,0x01,
	0xC7,0x44,0x24,-1,0x01,0x00,0x00,0x00 };

static const struct {
	const short	*p;
	int		n;
	const char	*name;
} g_pat[3] = {
	{ g_p_old,  sizeof(g_p_old)  / sizeof(short), "old loader" },
	{ g_p_cso,  sizeof(g_p_cso)  / sizeof(short), "new loader (.cso)" },
	{ g_p_new2, sizeof(g_p_new2) / sizeof(short), "new loader 2" },
};

// how many times the pattern is followed by s0 s1; 'at' = offset of s0
static int find(const unsigned char *b, unsigned long len, int k,
		unsigned char s0, unsigned char s1, unsigned long *at)
{
	const short *p = g_pat[k].p;
	unsigned long n = (unsigned long)g_pat[k].n, i, j;
	int count = 0;

	if (len < n + 6)
		return 0;
	for (i = 0; i <= len - n - 6; i++) {
		if (b[i] != p[0])
			continue;
		for (j = 1; j < n; j++)
			if (p[j] >= 0 && b[i + j] != p[j])
				break;
		if (j == n && b[i + n] == s0 && b[i + n + 1] == s1) {
			*at = i + n;
			count++;
		}
	}
	return count;
}

static unsigned long u32(const unsigned char *b)
{
	return b[0] | (b[1] << 8) | (b[2] << 16) | ((unsigned long)b[3] << 24);
}

static int is_hermes(const unsigned char *b, unsigned long len)
{
	static const char t[] = "\\Hermes\\";
	unsigned long i;
	if (len < 0x1000 || b[0] != 'X' || b[1] != 'B' || b[2] != 'E' || b[3] != 'H')
		return 0;
	for (i = 0; i + 8 <= len; i++)
		if (b[i] == '\\' && !memcmp(b + i, t, 8))
			return 1;
	return 0;
}

// ---------------------------------------------------------------------------
//  SHA1 (FIPS 180-1)
// ---------------------------------------------------------------------------

typedef struct {
	unsigned long	h[5];
	unsigned long	n;		// bytes so far (XBE: < 4 GB)
	unsigned char	buf[64];
} Sha1;

#define ROL(x, c)	(((x) << (c)) | ((x) >> (32 - (c))))

static void sha1_block(Sha1 *s, const unsigned char *p)
{
	unsigned long w[80], a, b, c, d, e, t;
	int i;
	for (i = 0; i < 16; i++)
		w[i] = ((unsigned long)p[4 * i] << 24) | (p[4 * i + 1] << 16) |
		       (p[4 * i + 2] << 8) | p[4 * i + 3];
	for (; i < 80; i++) {
		t = w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16];
		w[i] = ROL(t, 1) & 0xFFFFFFFF;
	}
	a = s->h[0]; b = s->h[1]; c = s->h[2]; d = s->h[3]; e = s->h[4];
	for (i = 0; i < 80; i++) {
		unsigned long f, k;
		if (i < 20)      { f = (b & c) | (~b & d);          k = 0x5A827999; }
		else if (i < 40) { f = b ^ c ^ d;                   k = 0x6ED9EBA1; }
		else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
		else             { f = b ^ c ^ d;                   k = 0xCA62C1D6; }
		t = (ROL(a, 5) + (f & 0xFFFFFFFF) + e + k + w[i]) & 0xFFFFFFFF;
		e = d; d = c; c = ROL(b, 30) & 0xFFFFFFFF; b = a; a = t;
	}
	s->h[0] = (s->h[0] + a) & 0xFFFFFFFF;
	s->h[1] = (s->h[1] + b) & 0xFFFFFFFF;
	s->h[2] = (s->h[2] + c) & 0xFFFFFFFF;
	s->h[3] = (s->h[3] + d) & 0xFFFFFFFF;
	s->h[4] = (s->h[4] + e) & 0xFFFFFFFF;
}

static void sha1_init(Sha1 *s)
{
	s->h[0] = 0x67452301; s->h[1] = 0xEFCDAB89; s->h[2] = 0x98BADCFE;
	s->h[3] = 0x10325476; s->h[4] = 0xC3D2E1F0;
	s->n = 0;
}

static void sha1_update(Sha1 *s, const unsigned char *p, unsigned long len)
{
	while (len--) {
		s->buf[s->n & 63] = *p++;
		s->n++;
		if (!(s->n & 63))
			sha1_block(s, s->buf);
	}
}

static void sha1_final(Sha1 *s, unsigned char *out)
{
	unsigned long bits = s->n << 3, hi = s->n >> 29;
	unsigned char z = 0x80, l[8];
	int i;
	sha1_update(s, &z, 1);
	z = 0;
	while ((s->n & 63) != 56)
		sha1_update(s, &z, 1);
	l[0] = (unsigned char)(hi >> 24); l[1] = (unsigned char)(hi >> 16);
	l[2] = (unsigned char)(hi >> 8);  l[3] = (unsigned char)hi;
	l[4] = (unsigned char)(bits >> 24); l[5] = (unsigned char)(bits >> 16);
	l[6] = (unsigned char)(bits >> 8);  l[7] = (unsigned char)bits;
	sha1_update(s, l, 8);
	for (i = 0; i < 20; i++)
		out[i] = (unsigned char)(s->h[i / 4] >> (24 - 8 * (i % 4)));
}

// ---------------------------------------------------------------------------

int ccipatch_bytes(unsigned char *b, unsigned long len, const char **version)
{
	unsigned long at = 0, base, nsec, so, i;
	int k;

	if (version)
		*version = "";
	if (!is_hermes(b, len))
		return CP_NOHERMES;
	for (k = 0; k < 3; k++)
		if (find(b, len, k, 0x90, 0x90, &at) == 1) {
			if (version)
				*version = g_pat[k].name;
			return CP_ALREADY;
		}
	for (k = 0; k < 3; k++)
		if (find(b, len, k, 0x0F, 0x84, &at) == 1)
			break;
	if (k == 3)
		return CP_UNKNOWN;
	if (version)
		*version = g_pat[k].name;

	// the SHA1 of the section that holds the jump (checked before changing)
	base = u32(b + 0x104);
	nsec = u32(b + 0x11C);
	so = u32(b + 0x120) - base;
	if (so >= len || nsec > 64 || so + nsec * 0x38 > len)
		return CP_UNKNOWN;
	for (i = 0; i < nsec; i++) {
		const unsigned char *h = b + so + i * 0x38;
		unsigned long ra = u32(h + 0x0C), rs = u32(h + 0x10);
		if (at >= ra && at < ra + rs)
			break;
	}
	if (i == nsec)
		return CP_UNKNOWN;
	{
		unsigned char *h = b + so + i * 0x38;
		unsigned long ra = u32(h + 0x0C), rs = u32(h + 0x10);
		unsigned char sz[4];
		Sha1 s;
		if (ra + rs > len)
			return CP_UNKNOWN;
		memset(b + at, 0x90, 6);
		sz[0] = (unsigned char)rs; sz[1] = (unsigned char)(rs >> 8);
		sz[2] = (unsigned char)(rs >> 16); sz[3] = (unsigned char)(rs >> 24);
		sha1_init(&s);
		sha1_update(&s, sz, 4);
		sha1_update(&s, b + ra, rs);
		sha1_final(&s, h + 0x24);
	}
	return CP_PATCHED;
}
