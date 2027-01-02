// nkpini.cpp - read / check / write nkpatcher.ini (NKPatcher 1.2)
// NKPConfig 2.25 - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026-2027
//
// Copyright (C) 2026-2027 soilengreen and Claude (Anthropic)
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License version 2 as published
// by the Free Software Foundation. It is distributed WITHOUT ANY WARRANTY;
// see the file COPYING for details.
//
// Same rules as nkpcfg.asm in NKPatcher 1.2 U17 and later:
//   one option per line, KEY = value, any case, ; or # starts a comment,
//   a key that is missing or not valid keeps its default.

#include <stdio.h>
#include <string.h>
#include "nkpini.h"

const char *const g_led_names[NKPINI_LED_NAMES] = {
	"GREEN", "GREEN_BLINK", "GREEN_BLIP",
	"RED", "RED_BLINK", "RED_BLIP",
	"ORANGE", "ORANGE_BLINK", "ORANGE_BLIP",
	"CYCLE", "CYCLE_BLINK", "RED_GREEN_FAST", "OFF"
};

static const char *const g_button_names[16] = {
	"A", "B", "X", "Y", "BLACK", "WHITE", "LT", "RT",
	"UP", "DOWN", "LEFT", "RIGHT", "START", "BACK", "LTHUMB", "RTHUMB"
};

// ---------------------------------------------------------------------------
//  small helpers (no locale, no stricmp: the same on the Xbox and on a PC)
// ---------------------------------------------------------------------------

static char up(char c)
{
	return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

static int same(const char *a, const char *b)	// case-insensitive equal
{
	while (*a && *b) {
		if (up(*a) != up(*b))
			return 0;
		a++; b++;
	}
	return *a == 0 && *b == 0;
}

static void copy(char *dst, const char *src, int size)
{
	int i = 0;
	while (src[i] && i < size - 1) {
		dst[i] = src[i];
		i++;
	}
	dst[i] = 0;
}

static void upper(char *s)
{
	for (; *s; s++)
		*s = up(*s);
}

static int hexval(char c)
{
	c = up(c);
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return -1;
}

// decimal 1-4 digits only (cfg_dec); -1 = not valid
static int dec(const char *s)
{
	int v = 0, n = 0;
	if (!*s)
		return -1;
	for (; *s; s++) {
		if (*s < '0' || *s > '9' || ++n > 4)
			return -1;
		v = v * 10 + (*s - '0');
	}
	return v;
}

// ---------------------------------------------------------------------------
//  checks
// ---------------------------------------------------------------------------

int nkpini_led_valid(const char *s)
{
	char t[NKPINI_LED_MAX];
	int i, n, len;

	if (same(s, "LED_OFF"))
		return 1;
	for (i = 0; i < NKPINI_LED_NAMES; i++)
		if (same(s, g_led_names[i]))
			return 1;
	// hex: 1-4 digits, optional 0X prefix or H suffix
	copy(t, s, sizeof(t));
	upper(t);
	len = (int)strlen(t);
	i = 0;
	if (len > 2 && t[0] == '0' && t[1] == 'X')
		i = 2;
	else if (len > 1 && t[len - 1] == 'H')
		t[--len] = 0;
	for (n = 0; t[i]; i++, n++)
		if (hexval(t[i]) < 0 || n >= 4)
			return 0;
	return n > 0;
}

int nkpini_igr_valid(const char *s)
{
	int n = 0;
	if (same(s, "OFF"))
		return 1;
	for (; *s; s++, n++)
		if (hexval(*s) < 0 || n >= 16)
			return 0;
	return n > 0;
}

int nkpini_path_valid(const char *s)
{
	char d;
	int len = (int)strlen(s);
	if (len < 4 || len >= NKPINI_PATH_MAX)
		return 0;
	if (s[0] == '\\')
		return 1;			// \Device\... as is
	d = up(s[0]);
	if (s[1] != ':' || s[2] != '\\')
		return 0;
	return d == 'C' || d == 'E' || d == 'F' || d == 'G' ||
	       d == 'X' || d == 'Y' || d == 'Z';
}

// ---------------------------------------------------------------------------
//  defaults (the example nkpatcher.ini of NKPatcher 1.2)
// ---------------------------------------------------------------------------

void nkpini_defaults(NkpIni *ini)
{
	memset(ini, 0, sizeof(*ini));
	copy(ini->led, "GREEN", sizeof(ini->led));
	ini->fan = 0;			// default (factory 20 %)
	ini->video = 3;			// 480p auto (as NKPatcher 1.2 U35)
	ini->flicker = 0;
	ini->shadowc = 1;
	ini->hdd = 1;
	ini->bioscheck = 1;
	ini->repeatmode = 1;		// 2.20 (NKPatcher 1.2 U25)
	ini->udma = 2;			// 2.21 (NKPatcher 1.2 U26)
	copy(ini->dash, "E:\\dashboards\\unleashx\\default.xbe", sizeof(ini->dash));
	ini->dualboot = 1;
	copy(ini->led_dual, "ORANGE", sizeof(ini->led_dual));
	copy(ini->dash_dual, "E:\\dashboards\\evox\\default.xbe", sizeof(ini->dash_dual));
	copy(ini->igr_dash, "67CD", sizeof(ini->igr_dash));
	copy(ini->igr_game, "467C", sizeof(ini->igr_game));
	copy(ini->igr_full, "467D", sizeof(ini->igr_full));
}

// ---------------------------------------------------------------------------
//  load
// ---------------------------------------------------------------------------

static void set_key(NkpIni *ini, const char *key, char *val)
{
	int v;
	char u[NKPINI_PATH_MAX];

	copy(u, val, sizeof(u));
	upper(u);

	if (same(key, "LED")) {
		if (nkpini_led_valid(u)) copy(ini->led, u, sizeof(ini->led));
	} else if (same(key, "LED_DUALBOOT")) {
		if (nkpini_led_valid(u)) copy(ini->led_dual, u, sizeof(ini->led_dual));
	} else if (same(key, "FAN")) {
		v = dec(u);
		if (v == 0 || (v >= 20 && v <= 100)) ini->fan = v;
	} else if (same(key, "VIDEO")) {
		v = dec(u);
		if (v >= 0 && v <= 3) ini->video = v;	// 2.22: 3 = auto
	} else if (same(key, "FLICKER")) {
		v = dec(u);
		if (v >= 0 && v <= 5) ini->flicker = v;
	} else if (same(key, "SHADOWC")) {
		v = dec(u);
		if (v == 0 || v == 1) ini->shadowc = v;
	} else if (same(key, "DUALBOOT")) {
		v = dec(u);
		if (v == 0 || v == 1) ini->dualboot = v;
	} else if (same(key, "HDD")) {
		v = dec(u);
		if (v == 1 || v == 2) ini->hdd = v;
	} else if (same(key, "BIOSCHECK")) {
		v = dec(u);
		if (v == 0 || v == 1) ini->bioscheck = v;
	} else if (same(key, "UDMA")) {
		if (same(u, "AUTO")) {			// 2.24
			ini->udma = NKPINI_UDMA_AUTO;
		} else {
			v = dec(u);
			if (v >= 2 && v <= 5) ini->udma = v;
		}
	} else if (same(key, "REPEATMODE")) {
		v = dec(u);
		if (v == 0 || v == 1) ini->repeatmode = v;
	} else if (same(key, "DASH")) {
		if (nkpini_path_valid(val)) copy(ini->dash, val, sizeof(ini->dash));
	} else if (same(key, "DASH_DUALBOOT")) {
		if (nkpini_path_valid(val)) copy(ini->dash_dual, val, sizeof(ini->dash_dual));
	} else if (same(key, "IGR_DASH")) {
		if (nkpini_igr_valid(u)) copy(ini->igr_dash, u, sizeof(ini->igr_dash));
	} else if (same(key, "IGR_GAME")) {
		if (nkpini_igr_valid(u)) copy(ini->igr_game, u, sizeof(ini->igr_game));
	} else if (same(key, "IGR_FULL")) {
		if (nkpini_igr_valid(u)) copy(ini->igr_full, u, sizeof(ini->igr_full));
	}
}

static char *trim(char *s)
{
	char *e;
	while (*s == ' ' || *s == '\t')
		s++;
	e = s + strlen(s);
	while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n'))
		*--e = 0;
	return s;
}

int nkpini_load(NkpIni *ini, const char *path)
{
	char line[256];
	FILE *f = fopen(path, "rb");
	int first = 1;

	if (!f)
		return 0;
	while (fgets(line, sizeof(line), f)) {
		char *p = line, *eq, *c;
		if (first) {			// UTF-8 BOM
			first = 0;
			if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB &&
			    (unsigned char)p[2] == 0xBF)
				p += 3;
		}
		for (c = p; *c; c++)
			if (*c == ';' || *c == '#') {
				*c = 0;
				break;
			}
		eq = strchr(p, '=');
		if (!eq)
			continue;
		*eq = 0;
		set_key(ini, trim(p), trim(eq + 1));
	}
	fclose(f);
	return 1;
}

// ---------------------------------------------------------------------------
//  save (the same text as the example nkpatcher.ini, with the values)
// ---------------------------------------------------------------------------

int nkpini_save(const NkpIni *ini, const char *path)
{
	FILE *f = fopen(path, "wb");
	if (!f)
		return 0;

#define L(s) fputs(s "\r\n", f)
	// 2.17: the settings first, the help at the end. NKPatcher up to U21
	// reads only the first 2048 bytes of the file (U22 and later: 8192).
	L("; nkpatcher.ini - NKPatcher 1.2 (E:\\NKP12\\nkpatcher.ini), written by NKPConfig");
	L("; KEY = value. The help for every key is at the end of the file.");
	L("");
	fprintf(f, "LED = %s\r\n", ini->led);
	fprintf(f, "FAN = %d\r\n", ini->fan);
	fprintf(f, "VIDEO = %d\r\n", ini->video);
	fprintf(f, "FLICKER = %d\r\n", ini->flicker);
	fprintf(f, "REPEATMODE = %d\r\n", ini->repeatmode);
	fprintf(f, "SHADOWC = %d\r\n", ini->shadowc);
	fprintf(f, "HDD = %d\r\n", ini->hdd);
	if (ini->udma == NKPINI_UDMA_AUTO)		// 2.24
		fprintf(f, "UDMA = AUTO\r\n");
	else
		fprintf(f, "UDMA = %d\r\n", ini->udma);
	fprintf(f, "BIOSCHECK = %d\r\n", ini->bioscheck);
	fprintf(f, "DASH = %s\r\n", ini->dash);
	fprintf(f, "DUALBOOT = %d\r\n", ini->dualboot);
	fprintf(f, "LED_DUALBOOT = %s\r\n", ini->led_dual);
	fprintf(f, "DASH_DUALBOOT = %s\r\n", ini->dash_dual);
	fprintf(f, "IGR_DASH = %s\r\n", ini->igr_dash);
	fprintf(f, "IGR_GAME = %s\r\n", ini->igr_game);
	fprintf(f, "IGR_FULL = %s\r\n", ini->igr_full);
	L("");
	L("; ============================================================================");
	L(";  HELP");
	L(";  One option per line, upper or lower case. Anything after ; or # is a");
	L(";  comment. A missing key or a value that is not valid keeps the setting of");
	L(";  config.inc. Without this file NKPatcher boots with config.inc only.");
	L("; ============================================================================");
	L(";");
	L("; LED, LED_DUALBOOT: LED colour (normal boot / dual boot):");
	L(";   GREEN, GREEN_BLINK, GREEN_BLIP, RED, RED_BLINK, RED_BLIP, ORANGE,");
	L(";   ORANGE_BLINK, ORANGE_BLIP, CYCLE, CYCLE_BLINK, RED_GREEN_FAST, OFF");
	L(";   or a hexadecimal value (000F, 0x00F0, 00A5h)");
	L("; FAN: 0 = default (20 %, factory setting), or 20 to 100 (%)");
	L("; VIDEO: 0 = default, 1 = force 480p (component), 2 = VGA (RGB + sync on");
	L(";   green + 480p), 3 = auto: force 480p only if 480p is on in the");
	L(";   dashboard (NKPatcher 1.2 U34+; read at boot, for the games that ask");
	L(";   480i even with 480p on: Antz, SpongeBob, Hitman 2, Catwoman...).");
	L("; FLICKER: 0 = default, 1 to 5 = force the flicker filter with that value");
	L("; REPEATMODE: 1 = every video mode change (AvSetDisplayMode) is done twice:");
	L(";   it fixes the scrambled picture of some games in 480p on a v1.6 Xbox");
	L(";   (Serious Sam, Fable, Panzer Dragoon Orta...). 0 = once. NKPatcher U25+.");
	L("; SHADOWC: 1 = on, 0 = off");
	L("; HDD: 1 = F takes the rest of the disk, 2 = F up to 137 GB and G the rest");
	L(";   (only for disks without their own partition table)");
	L("; UDMA: hard disk speed. 2 = default (UDMA 2, 33 MB/s), 3 / 4 / 5 = UDMA 3 /");
	L(";   4 / 5 (44 / 66 / 100 MB/s), if the disk has it. 3 or more needs an 80-wire");
	L(";   cable: with the original 40-wire cable it can damage the data on the disk.");
	L(";   Booting with the tray open always uses UDMA 2. NKPatcher U26 or later.");
	L(";   AUTO = the fastest UDMA of the disk if it says it sees an 80-wire cable.");
	L(";   Only with an 80-wire cable: with the original cable the disk can say");
	L(";   80-wire too. NKPatcher U36 or later.");
	L("; BIOSCHECK: 1 = check that the BIOS is an original Microsoft one (with a");
	L(";   hacked BIOS nothing is patched, only the dash starts); 0 = do not check,");
	L(";   always patch. WARNING: with a hacked BIOS the console will not boot.");
	L("; DASH, DASH_DUALBOOT: first dash (normal boot / tray open at power on).");
	L(";   Drives C: E: F: G: X: Y: Z: or \\Device\\... If it is not there,");
	L(";   NKPatcher tries the other dashes of config.inc.");
	L("; DUALBOOT: 1 = start DASH_DUALBOOT when the tray is open at power on, 0 = off");
	L("; IGR_DASH (back to the dash), IGR_GAME (restart the game), IGR_FULL (full");
	L(";   reboot): one digit per button, OFF = not used. A=0 B=1 X=2 Y=3 BLACK=4");
	L(";   WHITE=5 LEFT_TRIGGER=6 RIGHT_TRIGGER=7 UP=8 DOWN=9 LEFT=A RIGHT=B");
	L(";   START=C BACK=D LEFT_THUMB=E RIGHT_THUMB=F");
#undef L

	return fclose(f) == 0;
}

// ---------------------------------------------------------------------------
//  IGR text
// ---------------------------------------------------------------------------

void nkpini_igr_names(const char *s, char *out, int outlen)
{
	unsigned mask = 0;
	int i, h;

	out[0] = 0;
	if (same(s, "OFF")) {
		copy(out, "not used", outlen);
		return;
	}
	for (; *s; s++) {
		h = hexval(*s);
		if (h >= 0)
			mask |= 1u << h;
	}
	for (i = 0; i < 16; i++)
		if (mask & (1u << i)) {
			if (out[0] && (int)strlen(out) + 1 < outlen)
				strcat(out, "+");
			if ((int)(strlen(out) + strlen(g_button_names[i])) < outlen)
				strcat(out, g_button_names[i]);
		}
}

void nkpini_mask_to_igr(unsigned mask, char *out)
{
	static const char hex[] = "0123456789ABCDEF";
	int i, n = 0;
	for (i = 0; i < 16; i++)
		if (mask & (1u << i))
			out[n++] = hex[i];
	out[n] = 0;
	if (!n)
		copy(out, "OFF", 4);
}
