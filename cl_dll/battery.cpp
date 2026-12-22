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
// battery.cpp
//
// implementation of CHudBattery class
//
#include "hud.h"
#include "parsemsg.h"
#include "cl_util.h"
#include "draw_util.h"
#include "ui/common/hud_style.h"

DECLARE_MESSAGE(m_Battery, Battery);
DECLARE_MESSAGE(m_Battery, ArmorType);

int CHudBattery::Init(void)
{
	m_iBat = 0;
	m_fFade = 0;
	m_iFlags = 0;
	m_enArmorType = Vest;

	HOOK_MESSAGE(Battery);
	HOOK_MESSAGE(ArmorType);
	gHUD.AddHudElem(this);

	return 1;
}

int CHudBattery::VidInit(void)
{
	m_hEmpty[Vest].SetSpriteByName("suit_empty");
	m_hFull[Vest].SetSpriteByName("suit_full");
	m_hEmpty[VestHelm].SetSpriteByName("suithelmet_empty");
	m_hFull[VestHelm].SetSpriteByName("suithelmet_full");

	m_iHeight = m_hFull[Vest].rect.Height();
	m_fFade = 0;

	return 1;
}


int CHudBattery::MsgFunc_Battery(const char* pszName, int iSize, void* pbuf)
{
	BufferReader reader(pszName, pbuf, iSize);

	int x = reader.ReadShort();
	if (reader.Bad())
		return 0;
	m_iFlags |= HUD_DRAW;

	if (x != m_iBat)
	{
		m_fFade = FADE_TIME;
		m_iBat = x;
		if (m_iBat < 0)
			m_enArmorType = Vest;
	}

	return 1;
}

int CHudBattery::Draw(float flTime)
{
	if (g_iUser1 || (gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH) ||
		!(gHUD.m_iWeaponBits & (1 << WEAPON_SUIT)))
		return 1;

	if (!CS16_HudStyleModern(CS16_HUD_BOTTOMBAR))
	{
		int r, g, b, x, y, a;
		wrect_t rc = m_hEmpty[m_enArmorType].rect;
		rc.top += m_iHeight * ((float)(100 - (min(100, m_iBat))) * 0.01f);
		DrawUtils::UnpackRGB(r, g, b, gHUD.m_iDefaultHUDColor);
		if (m_fFade)
		{
			if (m_fFade > FADE_TIME) m_fFade = FADE_TIME;
			m_fFade -= gHUD.m_flTimeDelta * 20;
			if (m_fFade <= 0) m_fFade = 0;
			a = MIN_ALPHA + (m_fFade / FADE_TIME) * 128;
		}
		else a = MIN_ALPHA;
		DrawUtils::ScaleColors(r, g, b, a);
		y = ScreenHeight - gHUD.m_iFontHeight - gHUD.m_iFontHeight / 2;
		x = max(96, gHUD.m_iFontWidth * 5);
		SPR_Set(m_hFull[m_enArmorType].spr, r, g, b);
		SPR_DrawAdditive(0, x, y, &m_hFull[m_enArmorType].rect);
		if (rc.bottom > rc.top)
		{
			SPR_Set(m_hEmpty[m_enArmorType].spr, r, g, b);
			SPR_DrawAdditive(0, x, y + (rc.top - m_hEmpty[m_enArmorType].rect.top), &rc);
		}
		x += m_hEmpty[m_enArmorType].rect.Width();
		DrawUtils::DrawHudNumber(x, y, DHN_3DIGITS | DHN_DRAWZERO, m_iBat, r, g, b);
		return 1;
	}

	int r, g, b;
	DrawUtils::UnpackRGB(r, g, b, gHUD.m_iDefaultHUDColor);
	int alpha = MIN_ALPHA;
	if (m_fFade)
	{
		if (m_fFade > FADE_TIME) m_fFade = FADE_TIME;
		m_fFade -= gHUD.m_flTimeDelta * 20;
		if (m_fFade <= 0) m_fFade = 0;
		alpha = MIN_ALPHA + (m_fFade / FADE_TIME) * 128;
	}
	DrawUtils::ScaleColors(r, g, b, alpha);
	const int x = max(112, gHUD.m_iFontWidth * 12);
	const int y = ScreenHeight - gHUD.m_iFontHeight - gHUD.m_iFontHeight / 2;
	DrawUtils::DrawHudNumber(x, y, DHN_3DIGITS | DHN_DRAWZERO, m_iBat, r, g, b);
	return 1;
}

int CHudBattery::MsgFunc_ArmorType(const char* pszName, int iSize, void* pbuf)
{
	BufferReader reader(pszName, pbuf, iSize);

	const int armor = reader.ReadByte();
	if (reader.Bad() || armor > VestHelm)
		return 0;
	m_enArmorType = static_cast<armortype_t>(armor);

	return 1;
}
