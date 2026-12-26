// ccipatch.h - patch of the CCI loader (Repackinator "Hermes attach")
// NKPConfig 2.19 - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026
//
// Copyright (C) 2026 soilengreen and Claude (Anthropic)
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

#endif
