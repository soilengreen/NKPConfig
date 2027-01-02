// nkpini.h - read / check / write nkpatcher.ini (NKPatcher 1.2)
// NKPConfig 2.25 - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026-2027
//
// Copyright (C) 2026-2027 soilengreen and Claude (Anthropic)
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License version 2 as published
// by the Free Software Foundation. It is distributed WITHOUT ANY WARRANTY;
// see the file COPYING for details.
//
// Plain C, no Xbox headers: the same rules as nkpcfg.asm in NKPatcher.

#ifndef NKPINI_H
#define NKPINI_H

#ifdef __cplusplus
extern "C" {
#endif

#define NKPINI_UDMA_AUTO	6	// 2.24: UDMA = AUTO (NKPatcher 1.2 U36)
#define NKPINI_PATH_MAX	128	// DASH / DASH_DUALBOOT (as in NKPatcher)
#define NKPINI_LED_MAX	24
#define NKPINI_IGR_MAX	17	// up to 16 hex digits, or "OFF"

typedef struct NkpIni {
	char	led[NKPINI_LED_MAX];		// name (GREEN...) or hex (000F)
	int	fan;				// 0 or 20..100
	int	video;				// 0 / 1 / 2 / 3 (2.22: auto)
	int	flicker;			// 0..5
	int	shadowc;			// 0 / 1
	int	hdd;				// 1 / 2
	int	bioscheck;			// 1 check the BIOS / 0 not
	int	repeatmode;			// 2.20: 1 AvSetDisplayMode twice / 0 once
	int	udma;				// 2.21: 2 kernel's, 3 / 4 / 5 UDMA,
					// 2.24: 6 = AUTO (NKPINI_UDMA_AUTO)
	char	dash[NKPINI_PATH_MAX];
	int	dualboot;			// 0 / 1
	char	led_dual[NKPINI_LED_MAX];
	char	dash_dual[NKPINI_PATH_MAX];
	char	igr_dash[NKPINI_IGR_MAX];	// hex digits or "OFF"
	char	igr_game[NKPINI_IGR_MAX];
	char	igr_full[NKPINI_IGR_MAX];
} NkpIni;

// LED names known by NKPatcher (nkpcfg.asm)
#define NKPINI_LED_NAMES 13
extern const char *const g_led_names[NKPINI_LED_NAMES];

void	nkpini_defaults(NkpIni *ini);

// 1 = file read (keys not there or not valid keep the defaults), 0 = no file
int	nkpini_load(NkpIni *ini, const char *path);

// writes the whole file (English comments, like the example of NKPatcher);
// 1 = ok
int	nkpini_save(const NkpIni *ini, const char *path);

// checks, same rules as NKPatcher; 1 = valid
int	nkpini_led_valid(const char *s);	// name or 1-4 hex digits (0X / H)
int	nkpini_igr_valid(const char *s);	// hex digits or OFF
int	nkpini_path_valid(const char *s);	// X:\... or \Device\..., < 128

// "67CD" -> "LT+RT+START+BACK" (out at least 96 chars); "OFF" -> "not used"
void	nkpini_igr_names(const char *s, char *out, int outlen);

// button mask (bit = digit 0..F, same as the IGR of NKPatcher) <-> text
void	nkpini_mask_to_igr(unsigned mask, char *out);	// out >= 17

#ifdef __cplusplus
}
#endif

#endif
