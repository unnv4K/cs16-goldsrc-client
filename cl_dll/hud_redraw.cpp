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
	const int edge = 8;
	const int panelHeight = fontHeight + 18;
	const int panelY = ScreenHeight - panelHeight - 8;
	const int panelX = edge;
	const int panelWidth = ScreenWidth - edge * 2;
	const int valueY = panelY + fontHeight + 5;
	const int healthEnd = panelX + panelWidth * 22 / 100;
	const int fpsEnd = panelX + panelWidth * 34 / 100;
	const int timerEnd = panelX + panelWidth * 54 / 100;
	const int pingEnd = panelX + panelWidth * 66 / 100;
	const int ammoEnd = panelX + panelWidth * 84 / 100;

	// One continuous instrument rail: no floating cards or mismatched boxes.
	FillRGBABlend(panelX, panelY, panelWidth, panelHeight, 7, 9, 12, 218);
	FillRGBABlend(panelX, panelY, panelWidth, 1, 176, 184, 195, 235);
	FillRGBABlend(panelX, panelY + 1, panelWidth, 1, 48, 54, 62, 220);
	FillRGBABlend(panelX, panelY + panelHeight - 2, panelWidth, 1, 0, 0, 0, 220);
	FillRGBABlend(panelX, panelY, 1, panelHeight, 118, 126, 138, 190);
	FillRGBABlend(panelX + panelWidth - 1, panelY, 1, panelHeight, 0, 0, 0, 210);

	const int separators[] = { healthEnd, fpsEnd, timerEnd, pingEnd, ammoEnd };
	for (int i = 0; i < 5; ++i)
		FillRGBABlend(separators[i], panelY + 7, 1, panelHeight - 14, 105, 113, 124, 125);

	KERN_DrawHudLabel(panelX + 10, panelY + 3, healthEnd - 8, "HEALTH / ARMOR");
	KERN_DrawHudLabel(healthEnd + 8, panelY + 3, fpsEnd - 6, "FPS");
	KERN_DrawHudLabel(fpsEnd + 8, panelY + 3, timerEnd - 6, "ROUND");
	KERN_DrawHudLabel(timerEnd + 8, panelY + 3, pingEnd - 6, "PING");
	KERN_DrawHudLabel(pingEnd + 8, panelY + 3, ammoEnd - 6, "AMMO");
	KERN_DrawHudLabel(ammoEnd + 8, panelY + 3, panelX + panelWidth - 8, "CASH");

	const int fps = gHUD.m_flTimeDelta > 0.0001f
		? min(999, (int)(1.0f / gHUD.m_flTimeDelta + 0.5f)) : 0;
	const cl_entity_t* localEntity = gEngfuncs.GetLocalPlayer();
	const int localPlayer = localEntity ? localEntity->index : 0;
	const int ping = localPlayer > 0 && localPlayer <= MAX_PLAYERS
		? max(0, min(999, g_PlayerInfoList[localPlayer].ping)) : 0;

	char value[32];
	snprintf(value, sizeof(value), "%d", fps);
	DrawUtils::DrawHudString(healthEnd + 8, valueY, fpsEnd - 6, value, 224, 230, 238);
	snprintf(value, sizeof(value), "%d", gHUD.m_Timer.GetRemainingTime(gHUD.m_flTime));
	DrawUtils::DrawHudString(fpsEnd + 8, valueY, timerEnd - 6, value, 224, 230, 238);
	snprintf(value, sizeof(value), "%d", ping);
	DrawUtils::DrawHudString(timerEnd + 8, valueY, pingEnd - 6, value, 224, 230, 238);

	// Cash remains in the stock top-right region; only its label is integrated here.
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
