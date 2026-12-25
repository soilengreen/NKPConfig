// ccipatch.h - patch of the CCI loader (Repackinator "Hermes attach")
// NKPConfig 2.18 - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026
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

#endif
