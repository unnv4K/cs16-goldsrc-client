/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
//
// hud_redraw.cpp
//
#include <math.h>
#include "hud.h"
#include "cl_util.h"
#include "triangleapi.h"

#include <string.h>
#if defined(_CS16CLIENT_STARTUP_TRACE)
#include <stdio.h>
#endif

#include "draw_util.h"
#include "ui/common/hud_style.h"

#define MAX_LOGO_FRAMES 56

int grgLogoFrame[MAX_LOGO_FRAMES] =
{
	1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 13, 13, 13, 13, 13, 12, 11, 10, 9, 8, 14, 15,
	16, 17, 18, 19, 20, 20, 20, 20, 20, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
	29, 29, 29, 29, 29, 28, 27, 26, 25, 24, 30, 31
};


extern int g_iVisibleMouse;

float HUD_GetFOV(void);

// KERN graphite HUD rail. Native values and game calculations remain untouched.
static void KERN_DrawHudPanel(int x, int y, int width, int height)
{
	if (width <= 0 || height <= 0)
		return;
	FillRGBABlend(x, y, width, height, 7, 9, 12, 205);
	FillRGBABlend(x, y, width, 1, 164, 172, 184, 225);
	FillRGBABlend(x, y + 1, width, 1, 42, 47, 54, 220);
	FillRGBABlend(x, y + height - 2, width, 1, 0, 0, 0, 210);
	FillRGBABlend(x, y, 2, height, 105, 113, 124, 175);
	FillRGBABlend(x + width - 2, y, 2, height, 0, 0, 0, 190);
	FillRGBABlend(x + 7, y + height - 4, width - 14, 1, 178, 184, 194, 125);
}

static void KERN_DrawHudLabel(int x, int y, int right, const char* label)
{
	DrawUtils::DrawHudString(x, y, right, (char*)label, 130, 139, 151);
}

static void KERN_DrawHudRail(void)
{
	if (!CS16_HudStyleModern(CS16_HUD_BOTTOMBAR)
		|| (gHUD.m_iHideHUDDisplay & HIDEHUD_ALL)
		|| (gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH)
		|| !(gHUD.m_iWeaponBits & (1 << WEAPON_SUIT))
		|| gEngfuncs.IsSpectateOnly())
		return;

	const int fontHeight = max(10, gHUD.m_iFontHeight);
	const int bottomValueY = ScreenHeight - fontHeight - fontHeight / 2;
	const int edge = 8;
	const int panelHeight = fontHeight + 18;
	const int panelY = bottomValueY - 14;
	const int healthWidth = max(174, min(194, ScreenWidth / 4));
	const int ammoWidth = max(144, min(164, ScreenWidth / 4));
	const int timerWidth = max(118, min(138, ScreenWidth / 5));
	const int moneyWidth = max(124, min(144, ScreenWidth / 5));
	const int moneyY = MONEY_YPOS - 14;

	// Combined health + armor module.
	KERN_DrawHudPanel(edge, panelY, healthWidth, panelHeight);
	KERN_DrawHudLabel(edge + 8, panelY + 2, edge + healthWidth / 2 - 4, "HEALTH");
	KERN_DrawHudLabel(edge + healthWidth / 2 + 5, panelY + 2, edge + healthWidth - 7, "ARMOR");
	FillRGBABlend(edge + healthWidth / 2, panelY + 4, 1, panelHeight - 9, 105, 113, 124, 110);

	// Round clock, centered and visually independent from the side modules.
	const int timerX = (ScreenWidth - timerWidth) / 2;
	KERN_DrawHudPanel(timerX, panelY, timerWidth, panelHeight);
	KERN_DrawHudLabel(timerX + 8, panelY + 2, timerX + timerWidth - 8, "ROUND");

	// Compact live performance readouts fit into the gaps beside the clock.
	const int statWidth = max(56, min(64, ScreenWidth / 10));
	const int fpsGap = timerX - (edge + healthWidth);
	const int pingGap = (ScreenWidth - ammoWidth - edge) - (timerX + timerWidth);
	const int fpsX = edge + healthWidth + max(0, (fpsGap - statWidth) / 2);
	const int pingX = timerX + timerWidth + max(0, (pingGap - statWidth) / 2);
	const int fps = gHUD.m_flTimeDelta > 0.0001f
		? min(999, (int)(1.0f / gHUD.m_flTimeDelta + 0.5f)) : 0;
	const cl_entity_t* localEntity = gEngfuncs.GetLocalPlayer();
	const int localPlayer = localEntity ? localEntity->index : 0;
	const int ping = localPlayer > 0 && localPlayer <= MAX_PLAYERS
		? max(0, min(999, g_PlayerInfoList[localPlayer].ping)) : 0;

	if (fpsX + statWidth <= timerX && pingX + statWidth <= ScreenWidth - ammoWidth - edge)
	{
		KERN_DrawHudPanel(fpsX, panelY, statWidth, panelHeight);
		KERN_DrawHudLabel(fpsX + 7, panelY + 2, fpsX + statWidth - 5, "FPS");
		DrawUtils::DrawHudNumber(fpsX + 7, bottomValueY, DHN_3DIGITS | DHN_DRAWZERO,
			fps, 220, 226, 234);

		KERN_DrawHudPanel(pingX, panelY, statWidth, panelHeight);
		KERN_DrawHudLabel(pingX + 7, panelY + 2, pingX + statWidth - 5, "PING");
		DrawUtils::DrawHudNumber(pingX + 7, bottomValueY, DHN_3DIGITS | DHN_DRAWZERO,
			ping, 220, 226, 234);
	}

	// Active weapon ammunition follows the engine's weapon-HUD hide flag.
	const int ammoX = ScreenWidth - ammoWidth - edge;
	if (!(gHUD.m_iHideHUDDisplay & HIDEHUD_WEAPONS))
	{
		KERN_DrawHudPanel(ammoX, panelY, ammoWidth, panelHeight);
		KERN_DrawHudLabel(ammoX + 8, panelY + 2, ammoX + ammoWidth - 8, "AMMO");
	}

	// Cash stays in the stock top-right position, but gets its own matching module.
	const int moneyX = ScreenWidth - moneyWidth - edge;
	KERN_DrawHudPanel(moneyX, moneyY, moneyWidth, panelHeight);
	KERN_DrawHudLabel(moneyX + 8, moneyY + 2, moneyX + moneyWidth - 8, "CASH");
}

// Think
void CHud::Think(void)
{
	int newfov;

	extern int g_weaponselect_frames;
	if (g_weaponselect_frames)
		g_weaponselect_frames--;

	for (HUDLIST* pList = m_pHudList; pList; pList = pList->pNext)
	{
		if (pList->p->m_iFlags & HUD_THINK)
			pList->p->Think();
	}

	newfov = HUD_GetFOV();
	m_iFOV = newfov ? newfov : default_fov->value;

	// the clients fov is actually set in the client data update section of the hud

	// Set a new sensitivity
	if (m_iFOV == default_fov->value)
	{
		// reset to saved sensitivity
		m_flMouseSensitivity = 0;
	}
	else
	{
		// set a new sensitivity that is proportional to the change from the FOV default
		m_flMouseSensitivity = sensitivity->value * ((float)newfov / (float)default_fov->value) * zoom_sens_ratio->value;
	}

	// think about default fov
	if (m_iFOV == 0)
	{  // only let players adjust up in fov,  and only if they are not overriden by something else
		m_iFOV = max(default_fov->value, 90);
	}

}

// Redraw
// step through the local data,  placing the appropriate graphics & text as appropriate
// returns 1 if they've changed, 0 otherwise
int CHud::Redraw(float flTime, int intermission)
{
	static bool tracedFirstRedraw = false;
	const bool traceThisRedraw = !tracedFirstRedraw || CS16_RuntimeTraceEnabled();
	CS16VGUI2_BeginHudTextFrame();

	m_fOldTime = m_flTime;	// save time of previous redraw
	m_flTime = flTime;
	m_flTimeDelta = (double)m_flTime - m_fOldTime;
	static int m_flShotTime = 0;

	// Clock was reset, reset delta
	if (m_flTimeDelta < 0)
		m_flTimeDelta = 0;

	if (m_flShotTime && m_flShotTime < flTime)
	{
		gEngfuncs.pfnClientCmd("snapshot\n");
		m_flShotTime = 0;
	}

	m_iIntermission = intermission;

	if (traceThisRedraw)
		CS16_StartupTrace("CHud::Redraw: color enter");
	UpdateDefaultHUDColor();
	if (traceThisRedraw)
		CS16_StartupTrace("CHud::Redraw: color complete");

	if (m_pCvarDraw->value && (intermission || !(m_iHideHUDDisplay & HIDEHUD_ALL)))
	{
		if (!intermission)
			KERN_DrawHudRail();
		int hudElementIndex = 0;
		if (traceThisRedraw)
			CS16_StartupTrace("CHud::Redraw: HUD list enter");
		for (HUDLIST* pList = m_pHudList; pList; pList = pList->pNext)
		{
			if (pList->p->m_iFlags & HUD_DRAW)
			{
				if (intermission && !(pList->p->m_iFlags & HUD_INTERMISSION))
					continue; // skip no-intermission during intermission

				if (traceThisRedraw)
				{
					char stage[64];
					snprintf(stage, sizeof(stage), "CHud::Redraw: element %d enter", hudElementIndex);
					CS16_StartupTrace(stage);
				}

				// Spectator weapon state belongs to the local client, so its
				// clip/reserve values are always zero. Keep CHudAmmo running for
				// the in-eye sniper scope, but suppress only its weapon readout.
				const int savedHideHud = m_iHideHUDDisplay;
				if (g_iUser1 && pList->p == &m_Ammo)
					m_iHideHUDDisplay |= HIDEHUD_WEAPONS;
				pList->p->Draw(flTime);
				m_iHideHUDDisplay = savedHideHud;

				if (traceThisRedraw)
				{
					char stage[64];
					snprintf(stage, sizeof(stage), "CHud::Redraw: element %d complete", hudElementIndex);
					CS16_StartupTrace(stage);
				}
			}
			hudElementIndex++;
		}
		if (traceThisRedraw)
			CS16_StartupTrace("CHud::Redraw: HUD list complete");
	}

	// are we in demo mode? do we need to draw the logo in the top corner?
	if (m_iLogo)
	{
		int x, y, i;

		if (m_hsprLogo == 0)
			m_hsprLogo = LoadSprite("sprites/%d_logo.spr");

		SPR_Set(m_hsprLogo, 250, 250, 250);

		x = SPR_Width(m_hsprLogo, 0);
		x = ScreenWidth - x;
		y = SPR_Height(m_hsprLogo, 0) / 2;

		// Draw the logo at 20 fps
		int iFrame = (int)(flTime * 20) % MAX_LOGO_FRAMES;
		i = grgLogoFrame[iFrame] - 1;

		SPR_DrawAdditive(i, x, y, NULL);
	}

	if (traceThisRedraw)
		CS16_StartupTrace("CHud::Redraw: charset enter");

	// Xash exposes cl_charset/con_charset itself; Steam GoldSrc does not. The
	// pointers are normally backed by our compatibility cvars, but keep this
	// path null-safe if a third-party engine rejects their creation.
	const char* consoleCharset = con_charset && con_charset->string ? con_charset->string : "";
	const char* clientCharset = cl_charset && cl_charset->string ? cl_charset->string : "";
	if (!stricmp(consoleCharset, "cp1251"))
	{
		g_codepage = 1251;
	}
	else if (!stricmp(consoleCharset, "cp1252"))
	{
		g_codepage = 1252;
	}
	else
	{
		g_codepage = 0;
	}

	g_accept_utf8 = !stricmp(clientCharset, "utf-8");
	if (traceThisRedraw)
	{
		CS16_StartupTrace("CHud::Redraw: charset complete");
		tracedFirstRedraw = true;
	}

	return 1;
}

void CHud::UpdateDefaultHUDColor()
{
	int r, g, b;

	if (sscanf(m_pCvarColor->string, "%d %d %d", &r, &g, &b) == 3) {
		r = max(r, 0);
		g = max(g, 0);
		b = max(b, 0);

		r = min(r, 255);
		g = min(g, 255);
		b = min(b, 255);

		m_iDefaultHUDColor = (r << 16) | (g << 8) | b;
	}
	else {
		m_iDefaultHUDColor = RGB_YELLOWISH;
	}
}

int CHud::DrawHudString(int xpos, int ypos, int iMaxX, char* szIt, int r, int g, int b)
{
	// One text path for the whole HUD, so the menus cannot end up on a
	// different font than the scoreboard.
	return DrawUtils::DrawHudString(xpos, ypos, iMaxX, szIt, r, g, b);
}

int CHud::DrawHudNumberString(int xpos, int ypos, int iMinX, int iNumber, int r, int g, int b)
{
	char szString[32];
	sprintf(szString, "%d", iNumber);
	return DrawHudStringReverse(xpos, ypos, iMinX, szString, r, g, b);

}

// draws a string from right to left (right-aligned)
int CHud::DrawHudStringReverse(int xpos, int ypos, int iMinX, char* szString, int r, int g, int b)
{
	return DrawUtils::DrawHudStringReverse(xpos, ypos, iMinX, szString, r, g, b);
}

int CHud::DrawHudNumber(int x, int y, int iFlags, int iNumber, int r, int g, int b)
{
	int iWidth = GetSpriteRect(m_HUD_number_0).right - GetSpriteRect(m_HUD_number_0).left;
	int k;

	if (iNumber > 0)
	{
		// SPR_Draw 100's
		if (iNumber >= 100)
		{
			k = iNumber / 100;
			SPR_Set(GetSprite(m_HUD_number_0 + k), r, g, b);
			SPR_DrawAdditive(0, x, y, &GetSpriteRect(m_HUD_number_0 + k));
			x += iWidth;
		}
		else if (iFlags & (DHN_3DIGITS))
		{
			//SPR_DrawAdditive( 0, x, y, &rc );
			x += iWidth;
		}

		// SPR_Draw 10's
		if (iNumber >= 10)
		{
			k = (iNumber % 100) / 10;
			SPR_Set(GetSprite(m_HUD_number_0 + k), r, g, b);
			SPR_DrawAdditive(0, x, y, &GetSpriteRect(m_HUD_number_0 + k));
			x += iWidth;
		}
		else if (iFlags & (DHN_3DIGITS | DHN_2DIGITS))
		{
			//SPR_DrawAdditive( 0, x, y, &rc );
			x += iWidth;
		}

		// SPR_Draw ones
		k = iNumber % 10;
		SPR_Set(GetSprite(m_HUD_number_0 + k), r, g, b);
		SPR_DrawAdditive(0, x, y, &GetSpriteRect(m_HUD_number_0 + k));
		x += iWidth;
	}
	else if (iFlags & DHN_DRAWZERO)
	{
		SPR_Set(GetSprite(m_HUD_number_0), r, g, b);

		// SPR_Draw 100's
		if (iFlags & (DHN_3DIGITS))
		{
			//SPR_DrawAdditive( 0, x, y, &rc );
			x += iWidth;
		}

		if (iFlags & (DHN_3DIGITS | DHN_2DIGITS))
		{
			//SPR_DrawAdditive( 0, x, y, &rc );
			x += iWidth;
		}

		// SPR_Draw ones

		SPR_DrawAdditive(0, x, y, &GetSpriteRect(m_HUD_number_0));
		x += iWidth;
	}

	return x;
}


int CHud::GetNumWidth(int iNumber, int iFlags)
{
	if (iFlags & (DHN_3DIGITS))
		return 3;

	if (iFlags & (DHN_2DIGITS))
		return 2;

	if (iNumber <= 0)
	{
		if (iFlags & (DHN_DRAWZERO))
			return 1;
		else
			return 0;
	}

	if (iNumber < 10)
		return 1;

	if (iNumber < 100)
		return 2;

	return 3;

}
