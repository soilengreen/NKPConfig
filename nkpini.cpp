// nkpini.cpp - read / check / write nkpatcher.ini (NKPatcher 1.2)
// NKPConfig 2.16 - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026
//
// Copyright (C) 2026 soilengreen and Claude (Anthropic)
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
	ini->video = 0;
	ini->flicker = 0;
	ini->shadowc = 1;
	ini->hdd = 1;
	ini->bioscheck = 1;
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
		if (v >= 0 && v <= 2) ini->video = v;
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
	L("; ============================================================================");
	L(";  nkpatcher.ini - NKPatcher 1.2  (copy it to E:\\NKP12\\nkpatcher.ini)");
	L(";  soilengreen and Claude (Anthropic) 2026");
	L(";  (written by NKPConfig)");
	L(";");
	L(";  One option per line: KEY = value. Upper or lower case, it does not matter.");
	L(";  Anything after ; or # is a comment. If a key is missing or its value is");
	L(";  not valid, the setting from config.inc (at compile time) is used.");
	L(";  If this file does not exist, NKPatcher boots with config.inc only.");
	L("; ============================================================================");
	L("");
	L("; LED colour on normal boot:");
	L("; GREEN, GREEN_BLINK, GREEN_BLIP, RED, RED_BLINK, RED_BLIP, ORANGE,");
	L("; ORANGE_BLINK, ORANGE_BLIP, CYCLE, CYCLE_BLINK, RED_GREEN_FAST, OFF");
	L("; or a hexadecimal value (000F, 0x00F0, 00A5h)");
	fprintf(f, "LED = %s\r\n\r\n", ini->led);
	L("; Fan: 0 = 20 % (factory setting), or 20 to 100 (%)");
	L("; (1 to 19 are not valid)");
	fprintf(f, "FAN = %d\r\n\r\n", ini->fan);
	L("; Video: 0 = default");
	L(";        1 = force 480p (component / HDTV cable)");
	L(";        2 = VGA: RGB with sync on green + 480p (VGA monitor)");
	L(";        Kung Fu Chaos is never forced (it stays in 480i, see gamepatch.asm)");
	fprintf(f, "VIDEO = %d\r\n\r\n", ini->video);
	L("; Flicker filter: 0      = default (what the console or game uses)");
	L(";                 1 to 5 = force it with that value");
	fprintf(f, "FLICKER = %d\r\n\r\n", ini->flicker);
	L("; ShadowC: 1 = on, 0 = off");
	fprintf(f, "SHADOWC = %d\r\n\r\n", ini->shadowc);
	L("; Hard disk partitions (it must match how the disk was formatted; if the");
	L("; disk has its own partition table, the disk's table is used):");
	L(";   1 = F takes the rest of the disk");
	L(";   2 = F up to 137 GB and G the rest");
	fprintf(f, "HDD = %d\r\n\r\n", ini->hdd);
	L("; BIOS check: 1 = check that the BIOS is an original Microsoft one. With a");
	L(";                 hacked BIOS NKPatcher patches nothing and only starts the");
	L(";                 dash.");
	L(";             0 = do not check: NKPatcher always patches the kernel.");
	L(";                 WARNING: with a hacked BIOS the console will not boot");
	L(";                 (set it back to 1 by FTP or from a rescue dash).");
	fprintf(f, "BIOSCHECK = %d\r\n\r\n", ini->bioscheck);
	L("; First dash on normal boot.");
	L("; Drives C: E: F: G: X: Y: Z: (or a full path \\Device\\...).");
	L("; If it does not exist, NKPatcher tries the other dashes in config.inc.");
	fprintf(f, "DASH = %s\r\n\r\n", ini->dash);
	L("; ----------------------------------------------------------------------------");
	L(";  Dual boot: start another dash if the console is switched on with the");
	L(";  tray open");
	L("; ----------------------------------------------------------------------------");
	L("");
	L("; 1 = on, 0 = off");
	fprintf(f, "DUALBOOT = %d\r\n\r\n", ini->dualboot);
	L("; LED colour in dual boot mode (same values as LED)");
	fprintf(f, "LED_DUALBOOT = %s\r\n\r\n", ini->led_dual);
	L("; First dash in dual boot mode");
	fprintf(f, "DASH_DUALBOOT = %s\r\n\r\n", ini->dash_dual);
	L("; ----------------------------------------------------------------------------");
	L(";  IGR (in-game reset), as in Cerbios");
	L(";  One digit per button: A=0 B=1 X=2 Y=3 BLACK=4 WHITE=5 LEFT_TRIGGER=6");
	L(";  RIGHT_TRIGGER=7 UP=8 DOWN=9 LEFT=A RIGHT=B START=C BACK=D");
	L(";  LEFT_THUMB=E RIGHT_THUMB=F. OFF = do not use that combination.");
	L("; ----------------------------------------------------------------------------");
	L("");
	L("; Back to the dashboard (triggers + Start + Back)");
	fprintf(f, "IGR_DASH = %s\r\n\r\n", ini->igr_dash);
	L("; Restart the game (black + triggers + Start)");
	fprintf(f, "IGR_GAME = %s\r\n\r\n", ini->igr_game);
	L("; Full reboot of the console (black + triggers + Back)");
	fprintf(f, "IGR_FULL = %s\r\n", ini->igr_full);
#undef L

	return fclose(f) == 0;
}

int nkpini_copy(const char *from, const char *to)
{
	char buf[1024];
	size_t n;
	FILE *a, *b;

	a = fopen(from, "rb");
	if (!a)
		return 0;
	b = fopen(to, "wb");
	if (!b) {
		fclose(a);
		return 0;
	}
	while ((n = fread(buf, 1, sizeof(buf), a)) > 0)
		fwrite(buf, 1, n, b);
	fclose(a);
	return fclose(b) == 0;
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
