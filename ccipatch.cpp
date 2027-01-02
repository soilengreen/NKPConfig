// ccipatch.cpp - patch of the CCI loader (Repackinator "Hermes attach")
// NKPConfig 2.25 - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026-2027
//
// Copyright (C) 2026-2027 soilengreen and Claude (Anthropic)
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

// SHA1 of a section into its header: (raw size, 4 bytes) + raw data
static int section_digest(unsigned char *b, unsigned long len, unsigned long i)
{
	unsigned long base = u32(b + 0x104), so = u32(b + 0x120) - base;
	unsigned char *h = b + so + i * 0x38, sz[4];
	unsigned long ra = u32(h + 0x0C), rs = u32(h + 0x10);
	Sha1 s;
	if (ra + rs > len)
		return 0;
	sz[0] = (unsigned char)rs; sz[1] = (unsigned char)(rs >> 8);
	sz[2] = (unsigned char)(rs >> 16); sz[3] = (unsigned char)(rs >> 24);
	sha1_init(&s);
	sha1_update(&s, sz, 4);
	sha1_update(&s, b + ra, rs);
	sha1_final(&s, h + 0x24);
	return 1;
}

// index of the section called name, or -1
static long find_section(const unsigned char *b, unsigned long len, const char *name)
{
	unsigned long base, nsec, so, i, nl = (unsigned long)strlen(name);
	if (len < 0x180)
		return -1;
	base = u32(b + 0x104);
	nsec = u32(b + 0x11C);
	so = u32(b + 0x120) - base;
	if (so >= len || nsec > 64 || so + nsec * 0x38 > len)
		return -1;
	for (i = 0; i < nsec; i++) {
		unsigned long na = u32(b + so + i * 0x38 + 0x14) - base;
		if (na + nl + 1 <= len && !memcmp(b + na, name, nl + 1))
			return (long)i;
	}
	return -1;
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
		if (u32(h + 0x0C) + u32(h + 0x10) > len)
			return CP_UNKNOWN;
		memset(b + at, 0x90, 6);
		section_digest(b, len, i);
	}
	return CP_PATCHED;
}

int ccipatch_is_old(const unsigned char *b, unsigned long len)
{
	unsigned long at;
	if (!is_hermes(b, len))
		return 0;
	return find(b, len, 0, 0x0F, 0x84, &at) == 1 || find(b, len, 0, 0x90, 0x90, &at) == 1;
}

int ccipatch_is_model(const unsigned char *b, unsigned long len)
{
	unsigned long at;
	int k;
	if (!is_hermes(b, len) || ccipatch_is_old(b, len))
		return 0;
	if (find_section(b, len, "$$XTIMAGE") < 0)
		return 0;
	for (k = 1; k < 3; k++)
		if (find(b, len, k, 0x0F, 0x84, &at) == 1)
			return 1;
	return 0;
}

#define CERT_OLD_SIZE	0x1D0	// fields of the first certificate version

int ccipatch_upgrade(const unsigned char *old, unsigned long oldlen,
		     const unsigned char *model, unsigned long mlen,
		     unsigned char *out, unsigned long *outlen)
{
	unsigned long obase, mbase, oc, mc, ocs, mcs, n;
	long oi, mi;
	const unsigned char *oh;
	unsigned char *mh;

	if (!ccipatch_is_old(old, oldlen) || !ccipatch_is_model(model, mlen))
		return CP_UNKNOWN;
	memcpy(out, model, mlen);

	// certificate: everything after its size field, as far as both have it
	obase = u32(old + 0x104);
	mbase = u32(out + 0x104);
	oc = u32(old + 0x118) - obase;
	mc = u32(out + 0x118) - mbase;
	if (oc + 4 > oldlen || mc + 4 > mlen)
		return CP_UNKNOWN;
	ocs = u32(old + oc);
	mcs = u32(out + mc);
	n = ocs < mcs ? ocs : mcs;
	if (n < CERT_OLD_SIZE || oc + n > oldlen || mc + n > mlen)
		return CP_UNKNOWN;
	memcpy(out + mc + 4, old + oc + 4, n - 4);

	// icon: the $$XTIMAGE sections must have the same size
	oi = find_section(old, oldlen, "$$XTIMAGE");
	mi = find_section(out, mlen, "$$XTIMAGE");
	if (oi < 0 || mi < 0)
		return CP_UNKNOWN;
	oh = old + (u32(old + 0x120) - obase) + oi * 0x38;
	mh = out + (u32(out + 0x120) - mbase) + mi * 0x38;
	if (u32(oh + 0x10) != u32(mh + 0x10) ||
	    u32(oh + 0x0C) + u32(oh + 0x10) > oldlen ||
	    u32(mh + 0x0C) + u32(mh + 0x10) > mlen)
		return CP_UNKNOWN;
	memcpy(out + u32(mh + 0x0C), old + u32(oh + 0x0C), u32(oh + 0x10));
	section_digest(out, mlen, (unsigned long)mi);

	// and the NKPatcher patch
	if (ccipatch_bytes(out, mlen, NULL) != CP_PATCHED)
		return CP_UNKNOWN;
	*outlen = mlen;
	return CP_PATCHED;
}

// ---------------------------------------------------------------------------
// 2.23: VIDEO FIX
// ---------------------------------------------------------------------------

static void p32(unsigned char *b, unsigned long v)
{
	b[0] = (unsigned char)v; b[1] = (unsigned char)(v >> 8);
	b[2] = (unsigned char)(v >> 16); b[3] = (unsigned char)(v >> 24);
}

// offset of the certificate in the file, or 0
static unsigned long cert_at(const unsigned char *b, unsigned long len)
{
	unsigned long base, c;
	if (len < 0x180 || memcmp(b, "XBEH", 4))
		return 0;
	base = u32(b + 0x104);
	c = u32(b + 0x118) - base;
	if (c < 0x178 || c + 0x5C > len)
		return 0;
	return c;
}

unsigned long xbe_title_id(const unsigned char *b, unsigned long len)
{
	unsigned long c = cert_at(b, len);
	return c ? u32(b + c + 8) : 0;
}

void xbe_title_name(const unsigned char *b, unsigned long len, char *out, int max)
{
	unsigned long c = cert_at(b, len);
	int i, n = 0;
	if (max <= 0)
		return;
	if (c)
		for (i = 0; i < 40 && n < max - 1; i++) {
			unsigned int w = b[c + 0x0C + 2 * i] | (b[c + 0x0D + 2 * i] << 8);
			if (!w)
				break;
			out[n++] = (w >= 0x20 && w < 0x7F) ? (char)w : '?';
		}
	out[n] = 0;
}

int videofix_is(const unsigned char *b, unsigned long len)
{
	static const char t[] = VF_TARGET;
	unsigned long i, l = sizeof(t) - 1;
	if (!cert_at(b, len))
		return 0;
	for (i = 0; i + l <= len; i++)
		if (b[i] == (unsigned char)t[0] && !memcmp(b + i, t, l))
			return 1;
	return 0;
}

static const unsigned long g_vf_list[] = {
	0x5454009B,		// The Warriors (NTSC and PAL)
	0
};

int videofix_auto(unsigned long title_id)
{
	int i;
	for (i = 0; g_vf_list[i]; i++)
		if (g_vf_list[i] == title_id)
			return 1;
	return 0;
}

int videofix_make(const unsigned char *game, unsigned long glen,
		  const unsigned char *vf, unsigned long vlen,
		  unsigned char *out, unsigned long outmax, unsigned long *outlen)
{
	unsigned long gbase, vbase, gc, vc, gcs, vcs, n, len = vlen;
	long gi, vi;

	if (!videofix_is(vf, vlen) || vlen > outmax)
		return CP_UNKNOWN;
	gc = cert_at(game, glen);
	vc = cert_at(vf, vlen);
	if (!gc || !vc)
		return CP_UNKNOWN;
	memcpy(out, vf, vlen);
	gbase = u32(game + 0x104);
	vbase = u32(out + 0x104);

	// certificate: everything after its size field, as far as both have it
	gcs = u32(game + gc);
	vcs = u32(out + vc);
	n = gcs < vcs ? gcs : vcs;
	if (n < CERT_OLD_SIZE || gc + n > glen || vc + n > vlen)
		return CP_UNKNOWN;
	memcpy(out + vc + 4, game + gc + 4, n - 4);

	// icon: only if both have a $$XTIMAGE section (if not, VideoFix's)
	gi = find_section(game, glen, "$$XTIMAGE");
	vi = find_section(out, vlen, "$$XTIMAGE");
	if (gi >= 0 && vi >= 0) {
		const unsigned char *gh = game + (u32(game + 0x120) - gbase) + gi * 0x38;
		unsigned char *vh = out + (u32(out + 0x120) - vbase) + vi * 0x38;
		unsigned long gra = u32(gh + 0x0C), grs = u32(gh + 0x10);
		unsigned long vra = u32(vh + 0x0C), vrs = u32(vh + 0x10);
		if (gra + grs > glen || vra + vrs > vlen || grs == 0)
			return CP_UNKNOWN;
		if (grs <= vrs) {			// it fits where it is
			memcpy(out + vra, game + gra, grs);
			memset(out + vra + grs, 0, vrs - grs);
		} else {				// to the end of the file
			unsigned long nsec = u32(out + 0x11C), so = u32(out + 0x120) - vbase;
			unsigned long ra = (vlen + 0xFFF) & ~0xFFFUL, va = 0, i;
			if (ra + grs > outmax)
				return CP_UNKNOWN;
			for (i = 0; i < nsec; i++) {	// after the last section
				const unsigned char *h = out + so + i * 0x38;
				unsigned long e = u32(h + 4) + u32(h + 8);
				if (e > va)
					va = e;
			}
			va = (va + 0xFFF) & ~0xFFFUL;
			memset(out + vlen, 0, ra - vlen);
			memcpy(out + ra, game + gra, grs);
			p32(vh + 0x04, va);
			p32(vh + 0x0C, ra);
			len = ra + grs;
			if (va + grs - vbase > u32(out + 0x10C))
				p32(out + 0x10C, va + grs - vbase);	// SizeOfImage
		}
		p32(vh + 0x08, grs);			// virtual size
		p32(vh + 0x10, grs);			// raw size
		section_digest(out, len, (unsigned long)vi);
	}
	*outlen = len;
	return CP_PATCHED;
}
