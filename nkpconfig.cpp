// nkpconfig.cpp - NKPConfig: editor of E:\NKP12\nkpatcher.ini on the Xbox
// NKPConfig 2.19 - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026
//
// Copyright (C) 2026 soilengreen and Claude (Anthropic)
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License version 2 as published
// by the Free Software Foundation. It is distributed WITHOUT ANY WARRANTY;
// see the file COPYING for details.
//
// Built with the Microsoft Xbox SDK (XDK): Direct3D 8 for the screen
// (640x480, the text is drawn by the CPU in a linear texture that the GPU
// copies to the screen) and
// XInput for the controllers. The nkpatcher.ini rules are in nkpini.cpp.
//
// Controls (list):
//   Up / Down        select a setting
//   Left / Right     change the value (LT / RT: FAN in steps of 10)
//   A                DASH: file browser; IGR: capture a combination
//   Y                DASH: on-screen keyboard
//   X                IGR: OFF / back to the previous value
//   A                CCI LOADERS: patch / restore the Repackinator loaders
//   Start            save
//   Back             exit (asks to save if there are changes)

#include <xtl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "nkpini.h"
#include "ccipatch.h"
#include "font.h"

#define APP_TITLE	"NKPConfig 2.19 - NKPatcher 1.2 settings"
#define INI_PATH	"E:\\NKP12\\nkpatcher.ini"
#define NKP_DIR		"E:\\NKP12"

// ---------------------------------------------------------------------------
//  kernel imports (not in the public XDK headers)
// ---------------------------------------------------------------------------

typedef struct _NKP_STRING {
	USHORT	Length;
	USHORT	MaximumLength;
	PCHAR	Buffer;
} NKP_STRING;

extern "C" {
	__declspec(dllimport) LONG __stdcall IoCreateSymbolicLink(NKP_STRING *link, NKP_STRING *device);
	__declspec(dllimport) LONG __stdcall IoDeleteSymbolicLink(NKP_STRING *link);
	__declspec(dllimport) VOID __stdcall HalReturnToFirmware(ULONG routine);
	__declspec(dllimport) PVOID __stdcall MmAllocateContiguousMemory(ULONG size);
	__declspec(dllimport) VOID __stdcall MmPersistContiguousMemory(PVOID base, ULONG size, BOOLEAN persist);
	__declspec(dllimport) extern PVOID LaunchDataPage;
}

#define FIRMWARE_REBOOT		1	// full reboot (NKPatcher runs again)
#define FIRMWARE_QUICKREBOOT	2	// quick reboot (with launch data: an XBE)

// ---------------------------------------------------------------------------
//  drives: C E F G X Y Z, the same partitions as NKPatcher (config.inc)
// ---------------------------------------------------------------------------

static const char *const g_drive_dev[7][2] = {
	{ "C", "\\Device\\Harddisk0\\Partition2" },
	{ "E", "\\Device\\Harddisk0\\Partition1" },
	{ "F", "\\Device\\Harddisk0\\Partition6" },
	{ "G", "\\Device\\Harddisk0\\Partition7" },
	{ "X", "\\Device\\Harddisk0\\Partition3" },
	{ "Y", "\\Device\\Harddisk0\\Partition4" },
	{ "Z", "\\Device\\Harddisk0\\Partition5" },
};

static void set_string(NKP_STRING *s, char *text)
{
	s->Length = (USHORT)strlen(text);
	s->MaximumLength = (USHORT)(s->Length + 1);
	s->Buffer = text;
}

static void mount_drives()
{
	char link[16], dev[64];
	NKP_STRING l, d;
	int i;

	for (i = 0; i < 7; i++) {
		sprintf(link, "\\??\\%s:", g_drive_dev[i][0]);
		strcpy(dev, g_drive_dev[i][1]);
		set_string(&l, link);
		set_string(&d, dev);
		IoDeleteSymbolicLink(&l);		// it may be there already
		IoCreateSymbolicLink(&l, &d);
	}
}

// "E:\dashboards\unleashx\default.xbe" or "\Device\...\default.xbe" ->
// "\Device\Harddisk0\Partition1\dashboards\unleashx;default.xbe"
static int launch_path(const char *path, char *out, int outlen)
{
	char tmp[300];
	char *last;
	int i;

	tmp[0] = 0;
	if (path[0] == '\\') {
		strncpy(tmp, path, sizeof(tmp) - 1);
		tmp[sizeof(tmp) - 1] = 0;
	} else if (path[1] == ':') {
		for (i = 0; i < 7; i++)
			if ((path[0] & ~0x20) == g_drive_dev[i][0][0]) {
				_snprintf(tmp, sizeof(tmp) - 1, "%s%s", g_drive_dev[i][1], path + 2);
				tmp[sizeof(tmp) - 1] = 0;
				break;
			}
	}
	last = strrchr(tmp, '\\');
	if (!tmp[0] || !last || (int)strlen(tmp) >= outlen)
		return 0;
	*last = ';';
	strcpy(out, tmp);
	return 1;
}

// quick reboot into an XBE (the same launch data page as ernie.xtf / NKPatcher)
static void launch_xbe(const char *path)
{
	char lp[300];
	DWORD *page;

	if (!launch_path(path, lp, sizeof(lp)))
		return;
	page = (DWORD *)LaunchDataPage;
	if (!page) {
		page = (DWORD *)MmAllocateContiguousMemory(0x1000);
		if (!page)
			return;
		LaunchDataPage = page;
	}
	MmPersistContiguousMemory(page, 0x1000, TRUE);
	memset(page, 0, 0x1000);
	page[0] = 0xFFFFFFFF;			// launch data type: "dashboard"
	page[1] = 0;				// title ID
	strcpy((char *)(page + 2), lp);		// path (folder;file)
	HalReturnToFirmware(FIRMWARE_QUICKREBOOT);
}

// ---------------------------------------------------------------------------
//  screen: 640x480, linear texture drawn by the CPU, 8x16 font
// ---------------------------------------------------------------------------

#define SCR_W		640
#define SCR_H		480
#define MARGIN_X	40		// TV safe area
#define MARGIN_Y	32
#define COL(c)		(MARGIN_X + (c) * FONT_W)
#define ROW(r)		(MARGIN_Y + (r) * FONT_H)

#define C_BG		0x00101828
#define C_TEXT		0x00E8E8E8
#define C_DIM		0x008890A0
#define C_TITLE		0x0060C8FF
#define C_SEL		0x00284C90
#define C_VALUE		0x00FFE070
#define C_OK		0x0070E070
#define C_WARN		0x00FF8060
#define C_BOX		0x00203050

static LPDIRECT3DDEVICE8	g_dev;
static LPDIRECT3DTEXTURE8	g_tex;		// 640x480 linear: the CPU draws here
static BYTE			*g_pix;
static int			g_pitch;

// The back buffer of the Xbox is tiled, so the CPU cannot write it line by
// line. Everything is drawn in a linear texture and the GPU copies it to
// the screen as a full-screen quad (point filter: pixel for pixel).
// Linear textures on the Xbox take the coordinates in texels.
typedef struct QuadVertex {
	float	x, y, z, rhw;
	float	u, v;
} QuadVertex;

#define QUAD_FVF	(D3DFVF_XYZRHW | D3DFVF_TEX1)

static BOOL video_init()
{
	LPDIRECT3D8 d3d = Direct3DCreate8(D3D_SDK_VERSION);
	D3DPRESENT_PARAMETERS pp;

	if (!d3d)
		return FALSE;
	memset(&pp, 0, sizeof(pp));
	pp.BackBufferWidth = SCR_W;
	pp.BackBufferHeight = SCR_H;
	pp.BackBufferFormat = D3DFMT_X8R8G8B8;
	pp.BackBufferCount = 1;
	pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	pp.EnableAutoDepthStencil = FALSE;
	pp.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_ONE;
	if (FAILED(d3d->CreateDevice(0, D3DDEVTYPE_HAL, NULL,
			D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, &g_dev)))
		return FALSE;
	if (FAILED(g_dev->CreateTexture(SCR_W, SCR_H, 1, 0, D3DFMT_LIN_X8R8G8B8,
			D3DPOOL_DEFAULT, &g_tex)))
		return FALSE;

	g_dev->SetRenderState(D3DRS_LIGHTING, FALSE);
	g_dev->SetRenderState(D3DRS_ZENABLE, FALSE);
	g_dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	g_dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	g_dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	g_dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	g_dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	g_dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	g_dev->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_POINT);
	g_dev->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_POINT);
	g_dev->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTEXF_NONE);
	g_dev->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
	g_dev->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
	return TRUE;
}

static void frame_begin()
{
	D3DLOCKED_RECT lr;
	int y;

	g_tex->LockRect(0, &lr, NULL, 0);
	g_pix = (BYTE *)lr.pBits;
	g_pitch = lr.Pitch;
	for (y = 0; y < SCR_H; y++) {
		DWORD *p = (DWORD *)(g_pix + y * g_pitch);
		for (int x = 0; x < SCR_W; x++)
			p[x] = C_BG;
	}
}

static void frame_end()
{
	// -0.5: pixel centres, so every texel lands on its own pixel
	static const QuadVertex q[4] = {
		{ -0.5f,         -0.5f,         0.0f, 1.0f, 0.0f,         0.0f         },
		{ SCR_W - 0.5f,  -0.5f,         0.0f, 1.0f, (float)SCR_W, 0.0f         },
		{ -0.5f,         SCR_H - 0.5f,  0.0f, 1.0f, 0.0f,         (float)SCR_H },
		{ SCR_W - 0.5f,  SCR_H - 0.5f,  0.0f, 1.0f, (float)SCR_W, (float)SCR_H },
	};

	g_tex->UnlockRect(0);
	g_dev->Clear(0, NULL, D3DCLEAR_TARGET, C_BG, 1.0f, 0);
	g_dev->BeginScene();
	g_dev->SetTexture(0, g_tex);
	g_dev->SetVertexShader(QUAD_FVF);
	g_dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(QuadVertex));
	g_dev->EndScene();
	g_dev->SetTexture(0, NULL);		// so the next Lock does not wait on it
	g_dev->Present(NULL, NULL, NULL, NULL);
}

static void fill(int x, int y, int w, int h, DWORD c)
{
	int i, j;
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > SCR_W) w = SCR_W - x;
	if (y + h > SCR_H) h = SCR_H - y;
	for (j = 0; j < h; j++) {
		DWORD *p = (DWORD *)(g_pix + (y + j) * g_pitch) + x;
		for (i = 0; i < w; i++)
			p[i] = c;
	}
}

static void text(int x, int y, const char *s, DWORD c)
{
	for (; *s; s++, x += FONT_W) {
		unsigned char ch = (unsigned char)*s;
		const unsigned char *g;
		if (ch < FONT_FIRST || ch > FONT_LAST)
			ch = '?';
		if (x + FONT_W > SCR_W)
			break;
		g = g_font[ch - FONT_FIRST];
		for (int r = 0; r < FONT_H; r++) {
			DWORD *p = (DWORD *)(g_pix + (y + r) * g_pitch) + x;
			for (int b = 0; b < FONT_W; b++)
				if (g[r] & (0x80 >> b))
					p[b] = c;
		}
	}
}

static void textc(int row, const char *s, DWORD c)	// centred
{
	text((SCR_W - (int)strlen(s) * FONT_W) / 2, ROW(row), s, c);
}

// ---------------------------------------------------------------------------
//  input: all controllers together, edges and auto repeat
// ---------------------------------------------------------------------------

#define B_UP		0x0001
#define B_DOWN		0x0002
#define B_LEFT		0x0004
#define B_RIGHT		0x0008
#define B_START		0x0010
#define B_BACK		0x0020
#define B_A		0x0100
#define B_B		0x0200
#define B_X		0x0400
#define B_Y		0x0800
#define B_LT		0x1000
#define B_RT		0x2000
#define B_BLACK		0x4000
#define B_WHITE		0x8000

static HANDLE	g_pad[4];
static DWORD	g_held, g_prev, g_igrmask;
static DWORD	g_rep_time;

static void input_init()
{
	DWORD d;
	XInitDevices(0, NULL);
	d = XGetDevices(XDEVICE_TYPE_GAMEPAD);
	for (int i = 0; i < 4; i++)
		if (d & (1 << i))
			g_pad[i] = XInputOpen(XDEVICE_TYPE_GAMEPAD, i, XDEVICE_NO_SLOT, NULL);
}

static void input_poll()
{
	DWORD ins, rem;
	XINPUT_STATE st;
	int i, k;

	if (XGetDeviceChanges(XDEVICE_TYPE_GAMEPAD, &ins, &rem)) {
		for (i = 0; i < 4; i++) {
			if ((rem & (1 << i)) && g_pad[i]) {
				XInputClose(g_pad[i]);
				g_pad[i] = 0;
			}
			if ((ins & (1 << i)) && !g_pad[i])
				g_pad[i] = XInputOpen(XDEVICE_TYPE_GAMEPAD, i, XDEVICE_NO_SLOT, NULL);
		}
	}
	g_prev = g_held;
	g_held = 0;
	g_igrmask = 0;
	for (i = 0; i < 4; i++) {
		if (!g_pad[i] || XInputGetState(g_pad[i], &st) != ERROR_SUCCESS)
			continue;
		XINPUT_GAMEPAD *gp = &st.Gamepad;
		g_held |= gp->wButtons & 0x3F;		// d-pad, start, back
		if (gp->sThumbLY > 20000)  g_held |= B_UP;
		if (gp->sThumbLY < -20000) g_held |= B_DOWN;
		if (gp->sThumbLX < -20000) g_held |= B_LEFT;
		if (gp->sThumbLX > 20000)  g_held |= B_RIGHT;
		if (gp->bAnalogButtons[XINPUT_GAMEPAD_A] > 30) g_held |= B_A;
		if (gp->bAnalogButtons[XINPUT_GAMEPAD_B] > 30) g_held |= B_B;
		if (gp->bAnalogButtons[XINPUT_GAMEPAD_X] > 30) g_held |= B_X;
		if (gp->bAnalogButtons[XINPUT_GAMEPAD_Y] > 30) g_held |= B_Y;
		if (gp->bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER] > 30) g_held |= B_LT;
		if (gp->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] > 30) g_held |= B_RT;
		if (gp->bAnalogButtons[XINPUT_GAMEPAD_BLACK] > 30) g_held |= B_BLACK;
		if (gp->bAnalogButtons[XINPUT_GAMEPAD_WHITE] > 30) g_held |= B_WHITE;
		// IGR mask, the same as NKPatcher: analog 0..7 (>= 40h), digital 8..15
		for (k = 0; k < 8; k++)
			if (gp->bAnalogButtons[k] >= 0x40)
				g_igrmask |= 1u << k;
		g_igrmask |= (DWORD)(gp->wButtons & 0xFF) << 8;
	}
}

// pressed now (edge), with auto repeat for the d-pad
static BOOL pressed(DWORD b)
{
	DWORD now = GetTickCount();
	if ((g_held & b) && !(g_prev & b)) {
		if (b & (B_UP | B_DOWN | B_LEFT | B_RIGHT | B_LT | B_RT))
			g_rep_time = now + 400;
		return TRUE;
	}
	if ((b & (B_UP | B_DOWN | B_LEFT | B_RIGHT | B_LT | B_RT)) &&
	    (g_held & b) && (LONG)(now - g_rep_time) >= 0) {
		g_rep_time = now + 90;
		return TRUE;
	}
	return FALSE;
}

static void wait_release()
{
	do {
		input_poll();
		Sleep(16);
	} while (g_held || g_igrmask);
}

// ---------------------------------------------------------------------------
//  the settings
// ---------------------------------------------------------------------------

enum {
	K_LED, K_FAN, K_VIDEO, K_FLICKER, K_SHADOWC, K_HDD, K_BIOSCHECK, K_DASH,
	K_DUALBOOT, K_LEDDUAL, K_DASHDUAL, K_IGRDASH, K_IGRGAME, K_IGRFULL,
	K_CCI,		// not in nkpatcher.ini: tool for the CCI loaders
	K_COUNT
};

static const char *const g_key_name[K_COUNT] = {
	"LED", "FAN", "VIDEO", "FLICKER", "SHADOWC", "HDD", "BIOSCHECK", "DASH",
	"DUALBOOT", "LED_DUALBOOT", "DASH_DUALBOOT", "IGR_DASH", "IGR_GAME",
	"IGR_FULL", "CCI LOADERS"
};

static const char *const g_key_help[K_COUNT][2] = {
	{ "LED colour on normal boot.", "Left/Right: colour name (or the hex value already in the file)." },
	{ "Fan speed: default (20 %, factory) or 21 to 100 %.", "Left/Right: 1 %   LT/RT: 10 %" },
	{ "Video: 0 = default, 1 = force 480p (component),", "2 = VGA (RGB + 480p). Kung Fu Chaos is never forced." },
	{ "Flicker filter: 0 = default,", "1 to 5 = force it with that value." },
	{ "ShadowC: 1 = on, 0 = off.", "LT + A: change (beware)" },
	{ "Partitions: 1 = F rest of the disk, 2 = F up to 137 GB + G.", "LT + A: change (beware)" },
	{ "BIOS check: 1 = on (hacked BIOS: only the dash), 0 = off.", "LT + A: change (beware)" },
	{ "First dash on normal boot (C: E: F: G: X: Y: Z: or \\Device\\...).", "A: browse for the .xbe   Y: type it (on-screen keyboard)" },
	{ "Dual boot (switch on with the tray open): 1 = on, 0 = off.", "" },
	{ "LED colour in dual boot mode.", "Left/Right: colour name." },
	{ "First dash in dual boot mode.", "A: browse for the .xbe   Y: type it (on-screen keyboard)" },
	{ "IGR: back to the dashboard (quick reboot).", "A: capture a combination   X: OFF / previous" },
	{ "IGR: restart the running game.", "A: capture a combination   X: OFF / previous" },
	{ "IGR: full reboot of the console.", "A: capture a combination   X: OFF / previous" },
	{ "Loaders of the CCI games (Repackinator default.xbe), like on the PC.", "A: patch them for NKPatcher or restore the originals" },
};

static NkpIni	g_ini, g_saved;
static BOOL	g_file_found;
static char	g_status[80];
static DWORD	g_status_color;
static char	g_igr_prev[3][NKPINI_IGR_MAX];

static BOOL dirty()
{
	return memcmp(&g_ini, &g_saved, sizeof(g_ini)) != 0;
}

static void status(const char *s, DWORD c)
{
	strncpy(g_status, s, sizeof(g_status) - 1);
	g_status[sizeof(g_status) - 1] = 0;
	g_status_color = c;
}

static char *igr_field(int k)
{
	return k == K_IGRDASH ? g_ini.igr_dash : k == K_IGRGAME ? g_ini.igr_game : g_ini.igr_full;
}

static void value_text(int k, char *out)
{
	char names[96];
	switch (k) {
	case K_LED:	 strcpy(out, g_ini.led); break;
	case K_FAN:	 if (g_ini.fan == 0 || g_ini.fan == 20) strcpy(out, "default"); else sprintf(out, "%d %%", g_ini.fan); break;
	case K_VIDEO:	 sprintf(out, "%d  (%s)", g_ini.video, g_ini.video == 0 ? "default" : g_ini.video == 1 ? "480p" : "VGA"); break;
	case K_FLICKER:	 if (g_ini.flicker == 0) strcpy(out, "0  (default)"); else sprintf(out, "%d", g_ini.flicker); break;
	case K_SHADOWC:	 sprintf(out, "%d  (%s)", g_ini.shadowc, g_ini.shadowc ? "on" : "off"); break;
	case K_HDD:	 sprintf(out, "%d  (%s)", g_ini.hdd, g_ini.hdd == 1 ? "F" : "F + G"); break;
	case K_BIOSCHECK: sprintf(out, "%d  (%s)", g_ini.bioscheck, g_ini.bioscheck ? "on" : "off"); break;
	case K_DASH:	 strcpy(out, g_ini.dash); break;
	case K_DUALBOOT: sprintf(out, "%d  (%s)", g_ini.dualboot, g_ini.dualboot ? "on" : "off"); break;
	case K_LEDDUAL:	 strcpy(out, g_ini.led_dual); break;
	case K_DASHDUAL: strcpy(out, g_ini.dash_dual); break;
	case K_CCI:	 strcpy(out, "patch / restore  (A)"); break;
	default:
		nkpini_igr_names(igr_field(k), names, sizeof(names));
		sprintf(out, "%-5s %s", igr_field(k), names);
		break;
	}
}

static int wrap(int v, int lo, int hi, int d)
{
	v += d;
	if (v < lo) return hi;
	if (v > hi) return lo;
	return v;
}

static void led_step(char *led, int d)
{
	int i, n = -1;
	for (i = 0; i < NKPINI_LED_NAMES; i++)
		if (!strcmp(led, g_led_names[i]))
			n = i;
	if (n < 0)				// hex value or LED_OFF: start the list
		n = d > 0 ? -1 : NKPINI_LED_NAMES;
	n = wrap(n, 0, NKPINI_LED_NAMES - 1, d);
	strcpy(led, g_led_names[n]);
}

// FAN values: default (FAN = 0, the factory 20 %; FAN = 20 is shown the
// same), 21 ... 100. d = +-1 wraps, d = +-10 stops at the ends.
static void fan_step(int d)
{
	int i = (g_ini.fan == 0 || g_ini.fan == 20) ? 0 : g_ini.fan - 20;	// 0 .. 80
	if (d == 1 || d == -1) {
		i = wrap(i, 0, 80, d);
		g_ini.fan = i == 0 ? 0 : i + 20;
	} else {				// steps of 10 from the % shown
		int v = (g_ini.fan == 0 ? 20 : g_ini.fan) + d;
		if (v > 100) v = 100;
		g_ini.fan = v <= 20 ? 0 : v;
	}
}

// BIOSCHECK, HDD and SHADOWC only change with LT + A (2.11)
static BOOL guarded(int k)
{
	return k == K_BIOSCHECK || k == K_HDD || k == K_SHADOWC;
}

static void beware(int k)
{
	if (k == K_BIOSCHECK)
		status("Beware: BIOSCHECK can stop the console from booting. Hold LT + A.", C_WARN);
	else if (k == K_HDD)
		status("Beware: HDD can mount the disk partitions wrong. Hold LT + A.", C_WARN);
	else
		status("Beware: SHADOWC can affect the boot. Hold LT + A.", C_WARN);
}

static void change(int k, int d)
{
	switch (k) {
	case K_LED:	 led_step(g_ini.led, d); break;
	case K_LEDDUAL:	 led_step(g_ini.led_dual, d); break;
	case K_FAN:	 fan_step(d); break;
	case K_VIDEO:	 g_ini.video = wrap(g_ini.video, 0, 2, d); break;
	case K_FLICKER:	 g_ini.flicker = wrap(g_ini.flicker, 0, 5, d); break;
	case K_SHADOWC:	 g_ini.shadowc ^= 1; break;
	case K_DUALBOOT: g_ini.dualboot ^= 1; break;
	case K_HDD:	 g_ini.hdd = g_ini.hdd == 1 ? 2 : 1; break;
	case K_BIOSCHECK: g_ini.bioscheck ^= 1; break;
	}
}

static void igr_toggle(int k)
{
	char *f = igr_field(k);
	char *prev = g_igr_prev[k - K_IGRDASH];
	if (strcmp(f, "OFF")) {
		strcpy(prev, f);
		strcpy(f, "OFF");
	} else if (prev[0]) {
		strcpy(f, prev);
	} else {
		strcpy(f, k == K_IGRDASH ? "67CD" : k == K_IGRGAME ? "467C" : "467D");
	}
}

// ---------------------------------------------------------------------------
//  screens
// ---------------------------------------------------------------------------

static void draw_header()
{
	text(COL(0), ROW(0), APP_TITLE, C_TITLE);
	char s[96];
	sprintf(s, "%s  %s%s", INI_PATH, g_file_found ? "" : "(new file)",
		dirty() ? "  * not saved" : "");
	text(COL(0), ROW(1), s, dirty() ? C_WARN : C_DIM);
	fill(COL(0), ROW(2) + 6, SCR_W - 2 * MARGIN_X, 2, C_DIM);
}

static void draw_list(int sel, int top)
{
	char v[160];
	draw_header();
	for (int i = 0; i < K_COUNT; i++) {
		int y = ROW(3 + i);
		if (i == sel)
			fill(COL(0) - 4, y, SCR_W - 2 * MARGIN_X + 8, FONT_H, C_SEL);
		text(COL(0), y, g_key_name[i], C_TEXT);
		value_text(i, v);
		v[(SCR_W - 2 * MARGIN_X) / FONT_W - 16] = 0;	// cut long paths
		text(COL(16), y, v, C_VALUE);
	}
	(void)top;
	fill(COL(0), ROW(18) + 6, SCR_W - 2 * MARGIN_X, 2, C_DIM);
	text(COL(0), ROW(19), g_key_help[sel][0], C_TEXT);
	text(COL(0), ROW(20), g_key_help[sel][1], C_DIM);
	if (g_status[0])
		text(COL(0), ROW(21), g_status, g_status_color);
	text(COL(0), ROW(23), "Up/Down: select   Left/Right: change   A: edit", C_DIM);
	text(COL(0), ROW(24), "Start: save   Back: exit", C_DIM);
}

static void draw_box(int r0, int r1)
{
	fill(COL(2) - 8, ROW(r0) - 8, SCR_W - 2 * MARGIN_X - 2 * 2 * FONT_W + 16,
	     (r1 - r0 + 1) * FONT_H + 16, C_BOX);
}

// on-screen keyboard; returns TRUE if the text was accepted
static const char *const g_kb_rows[] = {
	"ABCDEFGHIJKLM",
	"NOPQRSTUVWXYZ",
	"abcdefghijklm",
	"nopqrstuvwxyz",
	"0123456789:\\.",
	"_-()[]{}!&'+,",
	"@$%=~ ",
};
#define KB_ROWS (int)(sizeof(g_kb_rows) / sizeof(g_kb_rows[0]))

static BOOL keyboard(const char *title, char *buf, int size)
{
	char t[NKPINI_PATH_MAX + 2];
	int r = 0, c = 0;

	strcpy(t, buf);
	wait_release();
	for (;;) {
		input_poll();
		if (pressed(B_UP))    r = wrap(r, 0, KB_ROWS - 1, -1);
		if (pressed(B_DOWN))  r = wrap(r, 0, KB_ROWS - 1, 1);
		if (c >= (int)strlen(g_kb_rows[r])) c = (int)strlen(g_kb_rows[r]) - 1;
		if (pressed(B_LEFT))  c = wrap(c, 0, (int)strlen(g_kb_rows[r]) - 1, -1);
		if (pressed(B_RIGHT)) c = wrap(c, 0, (int)strlen(g_kb_rows[r]) - 1, 1);
		if (pressed(B_A) && (int)strlen(t) < size - 1) {
			int n = (int)strlen(t);
			t[n] = g_kb_rows[r][c];
			t[n + 1] = 0;
		}
		if (pressed(B_B) && t[0])
			t[strlen(t) - 1] = 0;
		if (pressed(B_X)) {			// clear
			t[0] = 0;
		}
		if (pressed(B_Y) && (int)strlen(t) + 3 < size)	// quick "E:\"
			strcat(t, "E:\\");
		if (pressed(B_START)) {
			if (nkpini_path_valid(t)) {
				strcpy(buf, t);
				wait_release();
				return TRUE;
			}
			status("Not a valid path: X:\\... (C E F G X Y Z) or \\Device\\...", C_WARN);
		}
		if (pressed(B_BACK)) {
			wait_release();
			return FALSE;
		}

		frame_begin();
		draw_header();
		text(COL(0), ROW(3), title, C_TEXT);
		fill(COL(0) - 4, ROW(5) - 4, SCR_W - 2 * MARGIN_X + 8, FONT_H + 8, C_BOX);
		{
			int max = (SCR_W - 2 * MARGIN_X) / FONT_W - 1;
			int len = (int)strlen(t);
			const char *shown = len > max ? t + (len - max) : t;
			text(COL(0), ROW(5), shown, C_VALUE);
			if ((GetTickCount() / 400) & 1)
				fill(COL((int)strlen(shown)), ROW(5) + FONT_H - 3, FONT_W, 2, C_VALUE);
		}
		for (int i = 0; i < KB_ROWS; i++)
			for (int j = 0; g_kb_rows[i][j]; j++) {
				char s[2] = { g_kb_rows[i][j], 0 };
				int x = COL(4 + j * 4), y = ROW(8 + i * 2);
				if (i == r && j == c)
					fill(x - 8, y - 2, FONT_W * 3, FONT_H + 4, C_SEL);
				text(x, y, s[0] == ' ' ? "_" : s, s[0] == ' ' ? C_DIM : C_TEXT);
			}
		if (g_status[0])
			text(COL(0), ROW(22), g_status, g_status_color);
		text(COL(0), ROW(23), "A: type   B: delete   X: clear   Y: add E:\\   ( _ = space )", C_DIM);
		text(COL(0), ROW(24), "Start: OK   Back: cancel", C_DIM);
		frame_end();
	}
}

// IGR capture: hold the buttons 2 seconds; 8 seconds with nothing = cancel
static BOOL igr_capture(const char *title, char *out)
{
	DWORD last = 0, since = GetTickCount(), idle = GetTickCount();
	char names[96], digits[NKPINI_IGR_MAX];

	wait_release();
	idle = since = GetTickCount();
	for (;;) {
		DWORD now = GetTickCount();
		input_poll();
		if (g_igrmask != last) {
			last = g_igrmask;
			since = now;
		}
		if (g_igrmask)
			idle = now;
		else if (now - idle > 8000) {
			status("IGR capture cancelled.", C_DIM);
			return FALSE;
		}

		int bits = 0;
		for (int i = 0; i < 16; i++)
			if (last & (1u << i))
				bits++;
		if (bits >= 2 && now - since >= 2000) {
			nkpini_mask_to_igr(last, out);
			wait_release();
			return TRUE;
		}

		frame_begin();
		draw_header();
		draw_box(4, 14);
		textc(5, title, C_TEXT);
		textc(7, "Hold the buttons of the combination for 2 seconds.", C_TEXT);
		textc(8, "(at least 2 buttons; nothing for 8 seconds = cancel)", C_DIM);
		nkpini_mask_to_igr(last, digits);
		nkpini_igr_names(digits, names, sizeof(names));
		textc(10, last ? digits : "-", C_VALUE);
		textc(11, last ? names : "", C_VALUE);
		if (bits >= 2) {
			int w = (int)((now - since) * 400 / 2000);
			fill((SCR_W - 400) / 2, ROW(13), 400, 8, C_DIM);
			fill((SCR_W - 400) / 2, ROW(13), w > 400 ? 400 : w, 8, C_OK);
		}
		frame_end();
	}
}

// ---------------------------------------------------------------------------
//  file browser for DASH / DASH_DUALBOOT: drives C E F G, folders and .xbe
// ---------------------------------------------------------------------------

#define BR_MAX		512
#define BR_ROWS		15

typedef struct BrEntry {
	char	name[64];		// FATX names are up to 42 characters
	char	dir;			// 1 = folder (or drive), 2 = "..", 0 = .xbe
} BrEntry;

static BrEntry	g_br[BR_MAX];
static int	g_br_n;
static BOOL	g_br_folders;		// folder mode: no .xbe, X chooses the folder

static char lower(char c)
{
	return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
}

static int name_cmp(const char *a, const char *b)	// case-insensitive
{
	while (*a && lower(*a) == lower(*b)) {
		a++; b++;
	}
	return (unsigned char)lower(*a) - (unsigned char)lower(*b);
}

static int is_xbe(const char *n)
{
	int l = (int)strlen(n);
	return l > 4 && n[l - 4] == '.' && lower(n[l - 3]) == 'x' &&
	       lower(n[l - 2]) == 'b' && lower(n[l - 1]) == 'e';
}

static void br_add(const char *name, char dir)
{
	if (g_br_n >= BR_MAX || strlen(name) >= sizeof(g_br[0].name))
		return;
	strcpy(g_br[g_br_n].name, name);
	g_br[g_br_n].dir = dir;
	g_br_n++;
}

static void br_sort(int from)		// folders first, then .xbe, A-Z
{
	for (int i = from + 1; i < g_br_n; i++) {
		BrEntry e = g_br[i];
		int j = i - 1;
		while (j >= from && (g_br[j].dir < e.dir ||
		       (g_br[j].dir == e.dir && name_cmp(g_br[j].name, e.name) > 0))) {
			g_br[j + 1] = g_br[j];
			j--;
		}
		g_br[j + 1] = e;
	}
}

static BOOL dir_exists(const char *dir)	// "E:" or "E:\dashboards"
{
	char pat[300];
	WIN32_FIND_DATA fd;
	HANDLE h;
	_snprintf(pat, sizeof(pat) - 1, "%s\\*", dir);
	pat[sizeof(pat) - 1] = 0;
	h = FindFirstFile(pat, &fd);
	if (h == INVALID_HANDLE_VALUE)
		return GetLastError() == ERROR_FILE_NOT_FOUND;	// empty folder
	FindClose(h);
	return TRUE;
}

// dir = "" (drives) or "E:" / "E:\dashboards"
static void br_read(const char *dir)
{
	char pat[300];
	WIN32_FIND_DATA fd;
	HANDLE h;

	g_br_n = 0;
	if (!dir[0]) {
		static const char *const drives[] = { "C:", "E:", "F:", "G:" };
		for (int i = 0; i < 4; i++)
			if (dir_exists(drives[i]))
				br_add(drives[i], 1);
		return;
	}
	br_add("..", 2);
	_snprintf(pat, sizeof(pat) - 1, "%s\\*", dir);
	pat[sizeof(pat) - 1] = 0;
	h = FindFirstFile(pat, &fd);
	if (h == INVALID_HANDLE_VALUE)
		return;
	do {
		if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, ".."))
			continue;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			br_add(fd.cFileName, 1);
		else if (!g_br_folders && is_xbe(fd.cFileName))
			br_add(fd.cFileName, 0);
	} while (FindNextFile(h, &fd));
	FindClose(h);
	br_sort(1);
}

// "E:\dashboards\unleashx" -> "E:\dashboards", child = "unleashx";
// "E:" -> "" (drives), child = "E:"
static void br_up(char *dir, char *child)
{
	char *p = strrchr(dir, '\\');
	if (p) {
		strcpy(child, p + 1);
		*p = 0;
	} else {
		strcpy(child, dir);
		dir[0] = 0;
	}
}

static int br_find(const char *name)
{
	for (int i = 0; i < g_br_n; i++)
		if (!name_cmp(g_br[i].name, name))
			return i;
	return 0;
}

// returns TRUE and the full path in 'out' if a .xbe was chosen
static BOOL browser(const char *title, char *out)
{
	char dir[300], child[64], full[300];
	int sel = 0, top = 0;

	// start in the folder of the current path, if it is there
	dir[0] = 0;
	child[0] = 0;
	if (out[0] && out[1] == ':' && strlen(out) < sizeof(dir)) {
		strcpy(dir, out);
		dir[0] = (char)(dir[0] & ~0x20);
		br_up(dir, child);			// folder, file name
		if (!dir_exists(dir)) {
			dir[0] = 0;
			child[0] = 0;
		}
	}
	br_read(dir);
	sel = child[0] ? br_find(child) : 0;

	wait_release();
	for (;;) {
		input_poll();
		if (g_br_n) {
			if (pressed(B_UP))   sel = wrap(sel, 0, g_br_n - 1, -1);
			if (pressed(B_DOWN)) sel = wrap(sel, 0, g_br_n - 1, 1);
			if (pressed(B_LT)) { sel -= BR_ROWS; if (sel < 0) sel = 0; }
			if (pressed(B_RT)) { sel += BR_ROWS; if (sel > g_br_n - 1) sel = g_br_n - 1; }
		}
		BOOL up = pressed(B_B) && dir[0];
		if (pressed(B_A) && g_br_n) {
			BrEntry *e = &g_br[sel];
			if (e->dir == 2) {
				up = TRUE;
			} else if (e->dir == 1) {
				if (!dir[0]) {
					strcpy(dir, e->name);
				} else if (strlen(dir) + strlen(e->name) + 2 < sizeof(dir)) {
					strcat(dir, "\\");
					strcat(dir, e->name);
				}
				br_read(dir);
				sel = top = 0;
			} else {
				_snprintf(full, sizeof(full) - 1, "%s\\%s", dir, e->name);
				full[sizeof(full) - 1] = 0;
				if (strlen(full) >= NKPINI_PATH_MAX) {
					status("Path too long (NKPatcher: 127 characters at most).", C_WARN);
				} else {
					strcpy(out, full);
					wait_release();
					return TRUE;
				}
			}
		}
		if (up) {
			br_up(dir, child);
			br_read(dir);
			sel = br_find(child);
			top = 0;
		}
		if (g_br_folders && pressed(B_X)) {
			if (!dir[0]) {
				status("Choose a drive or a folder first.", C_WARN);
			} else {
				strcpy(out, dir);
				wait_release();
				return TRUE;
			}
		}
		if (pressed(B_BACK)) {
			wait_release();
			return FALSE;
		}

		if (sel < top) top = sel;
		if (sel >= top + BR_ROWS) top = sel - BR_ROWS + 1;

		frame_begin();
		draw_header();
		text(COL(0), ROW(3), title, C_TEXT);
		text(COL(0), ROW(4), dir[0] ? dir : "Drives", C_TITLE);
		if (!g_br_n || (g_br_n == 1 && g_br[0].dir == 2))
			text(COL(2), ROW(6), g_br_folders ? "(no folders here)" : "(no folders or .xbe files here)", C_DIM);
		for (int i = top; i < g_br_n && i < top + BR_ROWS; i++) {
			char line[80];
			int y = ROW(5 + i - top);
			if (i == sel)
				fill(COL(0) - 4, y, SCR_W - 2 * MARGIN_X + 8, FONT_H, C_SEL);
			_snprintf(line, sizeof(line) - 1, "%s%s", g_br[i].name,
				  g_br[i].dir == 1 && dir[0] ? "\\" : "");
			line[sizeof(line) - 1] = 0;
			text(COL(2), y, line, g_br[i].dir ? C_TEXT : C_VALUE);
		}
		if (g_br_n > BR_ROWS) {
			char s[32];
			sprintf(s, "%d / %d", sel + 1, g_br_n);
			text(SCR_W - MARGIN_X - (int)strlen(s) * FONT_W, ROW(4), s, C_DIM);
		}
		if (g_status[0])
			text(COL(0), ROW(21), g_status, g_status_color);
		if (g_br_folders) {
			text(COL(0), ROW(23), "A: open   B: up   LT/RT: page", C_DIM);
			text(COL(0), ROW(24), "X: choose this folder   Back: cancel", C_DIM);
		} else {
			text(COL(0), ROW(23), "A: open / choose   B: up   LT/RT: page", C_DIM);
			text(COL(0), ROW(24), "Back: cancel", C_DIM);
		}
		frame_end();
	}
}

// folder mode: out gets the chosen folder ("E:\Games")
static BOOL browse_folder(const char *title, char *out)
{
	BOOL r;
	g_br_folders = TRUE;
	r = browser(title, out);
	g_br_folders = FALSE;
	return r;
}

// small dialog; returns the button pressed among 'buttons'
static DWORD dialog(const char *l1, const char *l2, const char *l3, DWORD buttons)
{
	wait_release();
	for (;;) {
		input_poll();
		for (DWORD b = 1; b; b <<= 1)
			if ((buttons & b) && pressed(b)) {
				wait_release();
				return b;
			}
		frame_begin();
		draw_header();
		draw_box(8, 14);
		textc(9, l1, C_TEXT);
		textc(11, l2, C_VALUE);
		textc(13, l3, C_VALUE);
		frame_end();
	}
}

static BOOL save()
{
	CreateDirectory(NKP_DIR, NULL);			// first time
	if (!nkpini_save(&g_ini, INI_PATH)) {
		status("ERROR: could not write " INI_PATH, C_WARN);
		return FALSE;
	}
	g_saved = g_ini;
	g_file_found = TRUE;
	{
		// NKPatcher 1.2 U22 reads at most 8191 bytes of the file
		FILE *f = fopen(INI_PATH, "rb");
		long size = 0;
		if (f) {
			fseek(f, 0, SEEK_END);
			size = ftell(f);
			fclose(f);
		}
		if (size > 8191) {
			status("Saved, but the file is over 8 KB: NKPatcher may not read it all.", C_WARN);
			return TRUE;
		}
	}
	status("Saved. Reboot to apply it.", C_OK);
	return TRUE;
}

// ---------------------------------------------------------------------------
//  CCI LOADERS: the same patch as parchear_loader_cci.bat on the PC
//
//  Only the folders right inside the chosen folders (E:\Games, F:\Games,
//  G:\Games or a custom one) with at least one .cci and a default.xbe.
//  Patch:   the original default.xbe becomes default.xbe.cerbios and the
//           patched one is written as default.xbe. A folder that already
//           has default.xbe.cerbios is taken as patched.
//  Restore: default.xbe.cerbios goes back to default.xbe.
// ---------------------------------------------------------------------------

#define CC_BC		"default.xbe.cerbios"	// original (the one for Cerbios)
#define CC_TMP		"default.xbe.nkptmp"	// only while restoring
#define CC_MAX		512			// folders to change in one go
#define CC_PROB		64			// problems kept for the report
#define CC_XBE_MAX	(8 * 1024 * 1024)	// new loaders are about 3.5 MB

#define CC_MODEL	"D:\\attach.bin"	// 2.19: modern loader (model), next to NKPConfig

typedef struct CcCount {
	int	todo, already, unknown, errors, done;
	int	upgrade;		// 2.19: old loaders to make modern
	int	upgraded;		// 2.19: made modern
	int	old_left;		// 2.19: old loaders only patched (no model)
} CcCount;

static char		g_cc_dir[CC_MAX][300];	// folders to change
static int		g_cc_n;
static char		g_cc_prob[CC_PROB][80];	// "folder - reason"
static int		g_cc_np;
static unsigned char	*g_cc_buf;
static char		g_cc_up[CC_MAX];	// 2.19: 1 = make it modern
static unsigned char	*g_cc_model;		// 2.19: attach.bin
static unsigned long	g_cc_mlen;		//       its size (0 = none)
static int		g_cc_mstate;		//       0 none, 1 ok, 2 not valid
static unsigned char	*g_cc_out;		//       the new loader

static void cc_problem(const char *dir, const char *why)
{
	const char *name = strrchr(dir, '\\');
	name = name ? name + 1 : dir;
	if (g_cc_np < CC_PROB) {
		_snprintf(g_cc_prob[g_cc_np], 79, "%s - %s", name, why);
		g_cc_prob[g_cc_np][79] = 0;
	}
	g_cc_np++;
}

static int ends_with(const char *n, const char *ext)	// case-insensitive
{
	int l = (int)strlen(n), e = (int)strlen(ext);
	return l > e && !name_cmp(n + l - e, ext);
}

// files of one folder: any .cci, default.xbe, default.xbe.cerbios
static void cc_files(const char *dir, BOOL *cci, BOOL *xbe, BOOL *bc)
{
	char pat[300];
	WIN32_FIND_DATA fd;
	HANDLE h;

	*cci = *xbe = *bc = FALSE;
	_snprintf(pat, sizeof(pat) - 1, "%s\\*", dir);
	pat[sizeof(pat) - 1] = 0;
	h = FindFirstFile(pat, &fd);
	if (h == INVALID_HANDLE_VALUE)
		return;
	do {
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			continue;
		if (ends_with(fd.cFileName, ".cci"))
			*cci = TRUE;
		else if (!name_cmp(fd.cFileName, "default.xbe"))
			*xbe = TRUE;
		else if (!name_cmp(fd.cFileName, CC_BC))
			*bc = TRUE;
	} while (FindNextFile(h, &fd));
	FindClose(h);
}

static void cc_join(char *out, const char *dir, const char *name)
{
	_snprintf(out, 299, "%s\\%s", dir, name);
	out[299] = 0;
}

// whole default.xbe into g_cc_buf; returns the size, 0 on error
static unsigned long cc_read(const char *dir)
{
	char path[300];
	unsigned long len;
	FILE *f;

	cc_join(path, dir, "default.xbe");
	f = fopen(path, "rb");
	if (!f)
		return 0;
	fseek(f, 0, SEEK_END);
	len = (unsigned long)ftell(f);
	fseek(f, 0, SEEK_SET);
	if (len == 0 || len > CC_XBE_MAX || fread(g_cc_buf, 1, len, f) != len)
		len = 0;
	fclose(f);
	return len;
}

static BOOL cc_write(const char *path, const unsigned char *buf, unsigned long len)
{
	FILE *f = fopen(path, "wb");
	BOOL ok;
	if (!f)
		return FALSE;
	ok = fwrite(buf, 1, len, f) == len;
	if (fclose(f) != 0)
		ok = FALSE;
	return ok;
}

static void cc_progress(const char *title, const char *dir, int i, int n)
{
	char s[96];
	const char *name = strrchr(dir, '\\');
	frame_begin();
	draw_header();
	draw_box(8, 14);
	textc(9, title, C_TEXT);
	if (n)
		sprintf(s, "%d / %d", i + 1, n);
	else
		strcpy(s, "please wait");
	textc(11, s, C_DIM);
	_snprintf(s, sizeof(s) - 1, "%s", name ? name + 1 : dir);
	s[(SCR_W - 2 * MARGIN_X) / FONT_W - 6] = 0;
	textc(13, s, C_VALUE);
	frame_end();
}

// look at the game folders of 'root' (no changes yet)
static void cc_scan_root(const char *root, BOOL restore, CcCount *c)
{
	char pat[300], dir[300];
	WIN32_FIND_DATA fd;
	HANDLE h;

	_snprintf(pat, sizeof(pat) - 1, "%s\\*", root);
	pat[sizeof(pat) - 1] = 0;
	h = FindFirstFile(pat, &fd);
	if (h == INVALID_HANDLE_VALUE)
		return;
	do {
		BOOL cci, xbe, bc;
		if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
		    !strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, ".."))
			continue;
		if (strlen(root) + strlen(fd.cFileName) + 2 + sizeof(CC_BC) > sizeof(dir))
			continue;
		cc_join(dir, root, fd.cFileName);
		cc_progress(restore ? "Looking for the originals..." : "Checking the loaders...", dir, 0, 0);
		cc_files(dir, &cci, &xbe, &bc);

		if (restore) {
			if (!bc)
				continue;
		} else {
			if (!cci || !xbe)
				continue;
			if (bc) {			// done before
				c->already++;
				continue;
			}
			unsigned long len = cc_read(dir);
			int r;
			if (!len) {
				c->errors++;
				cc_problem(dir, "could not read default.xbe");
				continue;
			}
			if (ccipatch_is_old(g_cc_buf, len)) {
				if (g_cc_mstate == 1) {		// make it modern
					if (g_cc_n >= CC_MAX) {
						cc_problem(dir, "too many folders: run it again");
						continue;
					}
					g_cc_up[g_cc_n] = 1;
					strcpy(g_cc_dir[g_cc_n++], dir);
					c->todo++;
					c->upgrade++;
					continue;
				}
				c->old_left++;
			}
			r = ccipatch_bytes(g_cc_buf, len, NULL);
			if (r == CP_ALREADY) {
				c->already++;
				continue;
			}
			if (r != CP_PATCHED) {
				c->unknown++;
				cc_problem(dir, r == CP_NOHERMES ? "not the Hermes loader" : "loader not recognised");
				continue;
			}
		}
		if (g_cc_n >= CC_MAX) {
			cc_problem(dir, "too many folders: run it again");
			continue;
		}
		g_cc_up[g_cc_n] = 0;
		strcpy(g_cc_dir[g_cc_n++], dir);
		c->todo++;
	} while (FindNextFile(h, &fd));
	FindClose(h);
}

// 2.19: reads D:\\attach.bin (the modern loader, unpatched) once
static void cc_load_model()
{
	FILE *f;
	long len;

	if (g_cc_mstate == 1)
		return;
	g_cc_mstate = 0;
	f = fopen(CC_MODEL, "rb");
	if (!f)
		return;				// no attach.bin: only patch
	fseek(f, 0, SEEK_END);
	len = ftell(f);
	fseek(f, 0, SEEK_SET);
	g_cc_mstate = 2;
	if (len > 0 && len <= CC_XBE_MAX) {
		if (!g_cc_model)
			g_cc_model = (unsigned char *)malloc(CC_XBE_MAX);
		if (!g_cc_out)
			g_cc_out = (unsigned char *)malloc(CC_XBE_MAX);
		if (g_cc_model && g_cc_out &&
		    fread(g_cc_model, 1, (size_t)len, f) == (size_t)len &&
		    ccipatch_is_model(g_cc_model, (unsigned long)len)) {
			g_cc_mlen = (unsigned long)len;
			g_cc_mstate = 1;
		}
	}
	fclose(f);
}

// up = 1: old loader, the new one is made from attach.bin (2.19)
static BOOL cc_patch_one(const char *dir, int up)
{
	char xbe[300], bc[300];
	unsigned long len = cc_read(dir), olen = 0;
	const unsigned char *data = g_cc_buf;

	if (up) {
		if (!len || ccipatch_upgrade(g_cc_buf, len, g_cc_model, g_cc_mlen,
					     g_cc_out, &olen) != CP_PATCHED) {
			cc_problem(dir, "could not make the modern loader");
			return FALSE;
		}
		data = g_cc_out;
		len = olen;
	} else if (!len || ccipatch_bytes(g_cc_buf, len, NULL) != CP_PATCHED) {
		cc_problem(dir, "could not read default.xbe");
		return FALSE;
	}
	cc_join(xbe, dir, "default.xbe");
	cc_join(bc, dir, CC_BC);
	SetFileAttributes(xbe, FILE_ATTRIBUTE_NORMAL);
	if (!MoveFile(xbe, bc)) {
		cc_problem(dir, "could not rename default.xbe");
		return FALSE;
	}
	if (!cc_write(xbe, data, len)) {		// undo
		DeleteFile(xbe);
		if (MoveFile(bc, xbe))
			cc_problem(dir, "could not write (original left as it was)");
		else
			cc_problem(dir, "could not write (original is " CC_BC ")");
		return FALSE;
	}
	return TRUE;
}

static BOOL cc_restore_one(const char *dir)
{
	char xbe[300], bc[300], tmp[300];
	BOOL had_xbe;

	cc_join(xbe, dir, "default.xbe");
	cc_join(bc, dir, CC_BC);
	cc_join(tmp, dir, CC_TMP);
	SetFileAttributes(xbe, FILE_ATTRIBUTE_NORMAL);
	DeleteFile(tmp);
	had_xbe = MoveFile(xbe, tmp);			// keep it until the end
	if (!MoveFile(bc, xbe)) {
		if (had_xbe)
			MoveFile(tmp, xbe);
		cc_problem(dir, "could not rename " CC_BC);
		return FALSE;
	}
	if (had_xbe)
		DeleteFile(tmp);
	return TRUE;
}

static void cc_report(const char *title, BOOL restore, const CcCount *c)
{
	int top = 0, rows = 8;
	wait_release();
	for (;;) {
		char s[96];
		input_poll();
		if (pressed(B_UP) && top > 0) top--;
		if (pressed(B_DOWN) && top + rows < g_cc_np && top + rows < CC_PROB) top++;
		if (pressed(B_A) || pressed(B_B) || pressed(B_BACK)) {
			wait_release();
			return;
		}
		frame_begin();
		draw_header();
		text(COL(0), ROW(3), title, C_TITLE);
		if (restore) {
			sprintf(s, "Restored: %d", c->done);
			text(COL(2), ROW(5), s, C_OK);
		} else {
			sprintf(s, "Patched: %d", c->done);
			text(COL(2), ROW(5), s, C_OK);
			sprintf(s, "Already patched: %d", c->already);
			text(COL(2), ROW(6), s, C_TEXT);
			sprintf(s, "Not recognised (not touched): %d", c->unknown);
			text(COL(2), ROW(7), s, c->unknown ? C_WARN : C_TEXT);
			if (g_cc_mstate == 1)
				sprintf(s, "Old loaders made modern (attach.bin): %d", c->upgraded);
			else if (g_cc_mstate == 2)
				strcpy(s, "attach.bin is not a modern loader: not used");
			else if (c->old_left)
				sprintf(s, "Old loaders kept (no attach.bin): %d", c->old_left);
			else
				s[0] = 0;
			text(COL(2), ROW(9), s, g_cc_mstate == 2 ? C_WARN : C_TEXT);
		}
		sprintf(s, "Errors: %d", c->errors);
		text(COL(2), ROW(8), s, c->errors ? C_WARN : C_TEXT);
		if (g_cc_np) {
			text(COL(0), ROW(10), "Folders with problems:", C_TEXT);
			for (int i = top; i < g_cc_np && i < CC_PROB && i < top + rows; i++) {
				char line[80];
				strcpy(line, g_cc_prob[i]);
				line[(SCR_W - 2 * MARGIN_X) / FONT_W - 2] = 0;
				text(COL(2), ROW(11 + i - top), line, C_WARN);
			}
			if (g_cc_np > rows)
				text(COL(0), ROW(20), "Up/Down: more", C_DIM);
		} else if (!c->todo && !c->already) {
			text(COL(0), ROW(10), restore ? "No folders with " CC_BC "." :
			     "No folders with a .cci and a default.xbe.", C_DIM);
		}
		text(COL(0), ROW(24), "A / B: back", C_DIM);
		frame_end();
	}
}

static void cci_loaders()
{
	static char custom[300] = "";
	static const char *const games[3] = { "E:\\Games", "F:\\Games", "G:\\Games" };
	const char *roots[3];
	char where[96];
	int nroots = 0, i;
	CcCount c;
	BOOL restore;
	DWORD b;

	b = dialog("CCI loaders (Repackinator default.xbe)",
		   "A: patch for NKPatcher     X: restore the originals",
		   "B: back", B_A | B_X | B_B);
	if (b == B_B)
		return;
	restore = b == B_X;

	b = dialog(restore ? "Restore: where are the games?" : "Patch: where are the games?",
		   "A: E:\\Games  F:\\Games  G:\\Games",
		   "X: choose a folder     B: back", B_A | B_X | B_B);
	if (b == B_B)
		return;
	if (b == B_A) {
		where[0] = 0;
		for (i = 0; i < 3; i++)
			if (dir_exists(games[i])) {
				roots[nroots++] = games[i];
				strcat(where, where[0] ? "  " : "");
				strcat(where, games[i]);
			}
		if (!nroots) {
			status("There is no E:\\Games, F:\\Games or G:\\Games.", C_WARN);
			return;
		}
	} else {
		if (!browse_folder(restore ? "Restore: choose the folder with the games" :
				   "Patch: choose the folder with the games", custom))
			return;
		roots[nroots++] = custom;
		_snprintf(where, sizeof(where) - 1, "%s", custom);
		where[sizeof(where) - 1] = 0;
		where[(SCR_W - 2 * MARGIN_X) / FONT_W - 6] = 0;
	}

	if (!g_cc_buf)
		g_cc_buf = (unsigned char *)malloc(CC_XBE_MAX);
	if (!g_cc_buf) {
		status("Not enough memory.", C_WARN);
		return;
	}
	memset(&c, 0, sizeof(c));
	g_cc_n = g_cc_np = 0;
	if (!restore)
		cc_load_model();
	for (i = 0; i < nroots; i++)
		cc_scan_root(roots[i], restore, &c);

	if (c.todo) {
		char l2[96];
		if (restore)
			sprintf(l2, "%d to restore", c.todo);
		else if (c.upgrade)
			sprintf(l2, "%d to patch (%d made modern), %d already", c.todo, c.upgrade, c.already);
		else
			sprintf(l2, "%d to patch, %d already, %d not recognised", c.todo, c.already, c.unknown);
		b = dialog(where, l2, restore ? "A: restore     B: cancel" :
			   "A: patch     B: cancel", B_A | B_B);
		if (b == B_B) {
			status("Nothing changed.", C_DIM);
			return;
		}
		for (i = 0; i < g_cc_n; i++) {
			cc_progress(restore ? "Restoring..." : "Patching...", g_cc_dir[i], i, g_cc_n);
			if (restore ? cc_restore_one(g_cc_dir[i]) : cc_patch_one(g_cc_dir[i], g_cc_up[i])) {
				c.done++;
				if (!restore && g_cc_up[i])
					c.upgraded++;
			} else {
				c.errors++;
			}
		}
	}
	cc_report(restore ? "Restore the CCI loaders" : "Patch the CCI loaders", restore, &c);
	if (c.done)
		status(restore ? "CCI loaders restored." : "CCI loaders patched.", C_OK);
}

static void exit_menu()
{
	for (;;) {
		DWORD b = dialog("Exit NKPConfig",
				 "A: launch the dash (DASH)     X: full reboot",
				 "B: back to the settings",
				 B_A | B_X | B_B);
		if (b == B_B)
			return;
		if (b == B_X)
			HalReturnToFirmware(FIRMWARE_REBOOT);
		if (b == B_A) {
			launch_xbe(g_ini.dash);
			status("Could not launch the dash (path not valid?).", C_WARN);
			return;
		}
	}
}

// ---------------------------------------------------------------------------
//  main
// ---------------------------------------------------------------------------

void __cdecl main()
{
	int sel = 0;

	mount_drives();
	if (!video_init())
		HalReturnToFirmware(FIRMWARE_QUICKREBOOT);
	input_init();

	nkpini_defaults(&g_ini);
	g_file_found = nkpini_load(&g_ini, INI_PATH) ? TRUE : FALSE;
	g_saved = g_ini;
	if (!g_file_found)
		status("No nkpatcher.ini: default values. Start saves a new one.", C_WARN);

	wait_release();
	for (;;) {
		input_poll();

		{
			int old = sel;
			if (pressed(B_UP))   sel = wrap(sel, 0, K_COUNT - 1, -1);
			if (pressed(B_DOWN)) sel = wrap(sel, 0, K_COUNT - 1, 1);
			if (sel != old)
				g_status[0] = 0;	// the message was for the other line
		}
		if (guarded(sel)) {			// BIOSCHECK, HDD, SHADOWC
			if (pressed(B_LEFT) || pressed(B_RIGHT))
				beware(sel);
		} else {
			if (pressed(B_LEFT))  change(sel, -1);
			if (pressed(B_RIGHT)) change(sel, 1);
		}
		if (sel == K_FAN && pressed(B_LT)) fan_step(-10);
		if (sel == K_FAN && pressed(B_RT)) fan_step(10);

		if (pressed(B_Y)) {
			if (sel == K_DASH)
				keyboard("DASH (first dash, normal boot)", g_ini.dash, NKPINI_PATH_MAX);
			else if (sel == K_DASHDUAL)
				keyboard("DASH_DUALBOOT (first dash, dual boot)", g_ini.dash_dual, NKPINI_PATH_MAX);
		}
		if (pressed(B_A)) {
			if (guarded(sel)) {
				if (g_held & B_LT) {
					change(sel, 1);
					status("Changed. Beware: check it before saving.", C_WARN);
				} else {
					beware(sel);
				}
			} else if (sel == K_DASH) {
				if (browser("DASH (first dash, normal boot): choose the .xbe", g_ini.dash))
					status("Dash chosen.", C_OK);
			} else if (sel == K_DASHDUAL) {
				if (browser("DASH_DUALBOOT (first dash, dual boot): choose the .xbe", g_ini.dash_dual))
					status("Dash chosen.", C_OK);
			} else if (sel == K_CCI) {
				cci_loaders();
			} else if (sel >= K_IGRDASH) {
				char cap[NKPINI_IGR_MAX];
				if (igr_capture(g_key_name[sel], cap)) {
					strcpy(igr_field(sel), cap);
					status("Combination captured.", C_OK);
				}
			}
		}
		if (pressed(B_X) && sel >= K_IGRDASH && sel <= K_IGRFULL)
			igr_toggle(sel);

		if (pressed(B_START))
			save();

		if (pressed(B_BACK)) {
			if (dirty()) {
				DWORD b = dialog("There are changes not saved.",
						 "A: save     B: do not save",
						 "Y: back to the settings",
						 B_A | B_B | B_Y);
				if (b == B_Y)
					continue;
				if (b == B_A && !save())
					continue;
			}
			exit_menu();
		}

		frame_begin();
		draw_list(sel, 0);
		frame_end();
	}
}
