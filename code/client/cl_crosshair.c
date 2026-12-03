/*
===========================================================================
Copyright (C) 2026 ioquakelive contributors

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
#include "client.h"
#include "../qcommon/crosshair_code.h"

static cvar_t* cl_crosshairShare;
static cvar_t* cl_crosshairCode;
static cvar_t* cl_crosshairShared;
static int xhLastCheck;

static int XH_Index(const xhField_t* f) {
    const char* s = Cvar_Flags(f->name) == CVAR_NONEXISTENT ? f->def : Cvar_VariableString(f->name);
    int v = (int)floor(atof(s) * f->scale + 0.5) - f->min;

    if (v < 0) {
        v = 0;
    }
    if (v >= f->count) {
        v = f->count - 1;
    }
    return v;
}

static void XH_Encode(char* raw) {
    uint64_t n = 0;
    int sym[XH_LEN];
    int i;

    for (i = 0; i < XH_NUM_FIELDS; i++) {
        n = n * (uint64_t)xhFields[i].count + (uint64_t)XH_Index(&xhFields[i]);
    }
    for (i = XH_DATA - 1; i >= 0; i--) {
        sym[i] = (int)(n & 31);
        n >>= 5;
    }
    sym[XH_DATA] = XH_Check(sym);
    for (i = 0; i < XH_LEN; i++) {
        raw[i] = xhAlphabet[sym[i]];
    }
    raw[XH_LEN] = '\0';
}

static void XH_Format(const char* raw, char* out, int size) {
    Com_sprintf(out, size, XH_PREFIX "-%.5s-%.5s", raw, raw + 5);
}

static qboolean CL_CrosshairApplyText(const char* text) {
    int idx[XH_NUM_FIELDS];
    char raw[XH_LEN + 1], shown[32];
    int i;

    if (!text || !XH_Decode(text, idx)) {
        Com_Printf("Invalid crosshair code\n");
        return qfalse;
    }
    for (i = 0; i < XH_NUM_FIELDS; i++) {
        int v = idx[i] + xhFields[i].min;

        if (xhFields[i].scale != 1) {
            Cvar_Set(xhFields[i].name, va("%g", (double)v / xhFields[i].scale));
        } else {
            Cvar_Set(xhFields[i].name, va("%i", v));
        }
    }
    XH_Encode(raw);
    XH_Format(raw, shown, sizeof(shown));
    Com_Printf("Crosshair applied: %s\n", shown);
    xhLastCheck = cls.realtime - 1000;
    return qtrue;
}

static void CL_CrosshairCode_f(void) {
    char raw[XH_LEN + 1], shown[32];

    XH_Encode(raw);
    XH_Format(raw, shown, sizeof(shown));
    Sys_SetClipboardData(shown);
    Com_Printf("Crosshair code: %s (copied to clipboard)\n", shown);
}

static void CL_CrosshairApply_f(void) {
    char* clip;

    if (Cmd_Argc() > 1) {
        CL_CrosshairApplyText(Cmd_ArgsFrom(1));
        return;
    }
    clip = Sys_GetClipboardData();
    CL_CrosshairApplyText(clip);
    if (clip) {
        Z_Free(clip);
    }
}

static void CL_CrosshairCopy_f(void) {
    const char* cs;
    const char* code;
    int n;

    if (clc.state != CA_ACTIVE || !cl.snap.valid) {
        Com_Printf("You are not following a player\n");
        return;
    }
    n = cl.snap.ps.clientNum;
    if (n < 0 || n >= MAX_CLIENTS || (!clc.demoplaying && n == clc.clientNum)) {
        Com_Printf("You are not following a player\n");
        return;
    }
    cs = cl.gameState.stringData + cl.gameState.stringOffsets[CS_PLAYERS + n];
    code = Info_ValueForKey(cs, "xh");
    if (!code[0]) {
        Com_Printf("%s^7 has not shared a crosshair code\n", Info_ValueForKey(cs, "n"));
        return;
    }
    CL_CrosshairApplyText(code);
}

void CL_CrosshairFrame(void) {
    char raw[XH_LEN + 1], shown[32];

    if (cls.realtime - xhLastCheck >= 0 && cls.realtime - xhLastCheck < 500) {
        return;
    }
    xhLastCheck = cls.realtime;
    XH_Encode(raw);
    XH_Format(raw, shown, sizeof(shown));
    if (strcmp(cl_crosshairCode->string, shown)) {
        Cvar_Set("cl_crosshairCode", shown);
    }
    if (!cl_crosshairShare->integer) {
        raw[0] = '\0';
    }
    if (strcmp(cl_crosshairShared->string, raw)) {
        Cvar_Set("xh", raw);
    }
}

void CL_CrosshairInit(void) {
    cl_crosshairShare = Cvar_Get("cl_crosshairShare", "1", CVAR_ARCHIVE);
    cl_crosshairCode = Cvar_Get("cl_crosshairCode", "", CVAR_ROM);
    cl_crosshairShared = Cvar_Get("xh", "", CVAR_USERINFO | CVAR_ROM);
    xhLastCheck = cls.realtime - 1000;
    Cmd_AddCommand("crosshair_code", CL_CrosshairCode_f);
    Cmd_AddCommand("crosshair_apply", CL_CrosshairApply_f);
    Cmd_AddCommand("crosshair_copy", CL_CrosshairCopy_f);
}

void CL_CrosshairShutdown(void) {
    Cmd_RemoveCommand("crosshair_code");
    Cmd_RemoveCommand("crosshair_apply");
    Cmd_RemoveCommand("crosshair_copy");
}
