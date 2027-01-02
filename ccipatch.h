// ccipatch.h - patch of the CCI loader (Repackinator "Hermes attach")
// NKPConfig 2.25 - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026-2027
//
// Copyright (C) 2026-2027 soilengreen and Claude (Anthropic)
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License version 2 as published
// by the Free Software Foundation. It is distributed WITHOUT ANY WARRANTY;
// see the file COPYING for details.

#ifndef CCIPATCH_H
#define CCIPATCH_H

#define CP_PATCHED	0	// patched now (the buffer was changed)
#define CP_ALREADY	1	// it already has the patch
#define CP_NOHERMES	2	// not the Hermes loader
#define CP_UNKNOWN	3	// Hermes, but no known pattern (or found twice)

// b = whole default.xbe in memory, len = its size.
// On CP_PATCHED the 6 bytes of the jump are 90 and the SHA1 of the section
// is updated. 'version' (if not NULL) gets the name of the loader found.
int ccipatch_bytes(unsigned char *b, unsigned long len, const char **version);

// 2.19: is it the OLD loader (patched or not)? 1 = yes
int ccipatch_is_old(const unsigned char *b, unsigned long len);

// 2.19: is it a modern loader that can be used as model (attach.bin)?
// Hermes, not the old one, not patched, with a $$XTIMAGE section. 1 = yes
int ccipatch_is_model(const unsigned char *b, unsigned long len);

// 2.19: makes the modern loader for a game from its old loader:
// out = model (attach.bin) with the certificate of the old one (title ID,
// title, regions, ratings, version, keys) and its icon ($$XTIMAGE), and
// with the NKPatcher patch. out must have room for mlen bytes.
// Returns CP_PATCHED (done, *outlen = size) or CP_UNKNOWN.
int ccipatch_upgrade(const unsigned char *old, unsigned long oldlen,
		     const unsigned char *model, unsigned long mlen,
		     unsigned char *out, unsigned long *outlen);

// ---------------------------------------------------------------------------
// 2.23: VIDEO FIX (VideoFix, videofix.bin next to NKPConfig)
// VideoFix is put as default.xbe in front of a game that hangs when it is
// launched from a dashboard that was in 720p (The Warriors): it starts the
// video in 480p, leaves its picture saved (as EvoX) and launches
// unfixed_game.xbe, the game's default.xbe renamed.

#define VF_TARGET	"unfixed_game.xbe"

// Title ID of an XBE (0 if it is not an XBE)
unsigned long xbe_title_id(const unsigned char *b, unsigned long len);

// name of the XBE (certificate, UTF-16 to ASCII, '?' for the rest)
void xbe_title_name(const unsigned char *b, unsigned long len, char *out, int max);

// is it VideoFix? (it has the name of its target inside) 1 = yes
int videofix_is(const unsigned char *b, unsigned long len);

// games that get VIDEO FIX by themselves when their CCI loader is
// patched (The Warriors). 1 = in the list
int videofix_auto(unsigned long title_id);

// out = VideoFix (vf) with the certificate (title ID, title, regions,
// ratings, version, keys) and the icon ($$XTIMAGE) of 'game'. The icon
// may be of any size: if it does not fit, the section is moved to the end
// of the file. out must have room for outmax bytes.
// Returns CP_PATCHED (done, *outlen = size) or CP_UNKNOWN.
int videofix_make(const unsigned char *game, unsigned long glen,
		  const unsigned char *vf, unsigned long vlen,
		  unsigned char *out, unsigned long outmax, unsigned long *outlen);

#endif
