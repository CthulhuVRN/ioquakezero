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

#define XH_PREFIX "XH"
#define XH_DATA 9
#define XH_LEN 10

typedef struct {
    const char* name;
    const char* def;
    int min;
    int count;
    int scale;
} xhField_t;

static const xhField_t xhFields[] = {
    {"cg_drawCrosshair", "2", 0, 30, 1},
    {"cg_crosshairSize", "32", 0, 321, 1},
    {"cg_crosshairHealth", "0", 0, 2, 1},
    {"cg_crosshairBrightness", "1.0", 0, 101, 100},
    {"cg_crosshairColor", "25", 1, 26, 1},
    {"cg_crosshairHitColor", "1", 1, 26, 1},
    {"cg_crosshairHitStyle", "1", 0, 9, 1},
    {"cg_crosshairHitTime", "200", 0, 1001, 1},
    {"cg_crosshairPulse", "1", 0, 2, 1},
};

#define XH_NUM_FIELDS ((int)ARRAY_LEN(xhFields))

static const char xhAlphabet[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";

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

static int XH_Check(const int* sym) {
    int i, sum = 0;

    for (i = 0; i < XH_DATA; i++) {
        sum += (2 * i + 1) * sym[i];
    }
    return sum & 31;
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

static int XH_Symbol(char c) {
    const char* p;

    c = (char)toupper((unsigned char)c);
    if (c == 'O') {
        c = '0';
    } else if (c == 'I' || c == 'L') {
        c = '1';
    }
    p = c ? strchr(xhAlphabet, c) : NULL;
    return p ? (int)(p - xhAlphabet) : -1;
}

static qboolean XH_Decode(const char* text, int* idx) {
    char clean[32];
    int sym[XH_LEN];
    uint64_t n = 0, limit = 1;
    int len = 0, i;

    for (; *text; text++) {
        if (*text == '-' || *text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') {
            continue;
        }
        if (len >= (int)sizeof(clean) - 1) {
            return qfalse;
        }
        clean[len++] = *text;
    }
    clean[len] = '\0';
    if (len == XH_LEN + 2 && !Q_stricmpn(clean, XH_PREFIX, 2)) {
        memmove(clean, clean + 2, XH_LEN + 1);
        len = XH_LEN;
    }
    if (len != XH_LEN) {
        return qfalse;
    }
    for (i = 0; i < XH_LEN; i++) {
        sym[i] = XH_Symbol(clean[i]);
        if (sym[i] < 0) {
            return qfalse;
        }
    }
    if (XH_Check(sym) != sym[XH_DATA]) {
        return qfalse;
    }
    for (i = 0; i < XH_DATA; i++) {
        n = (n << 5) | (uint64_t)sym[i];
    }
    for (i = 0; i < XH_NUM_FIELDS; i++) {
        limit *= (uint64_t)xhFields[i].count;
    }
    if (n >= limit) {
        return qfalse;
    }
    for (i = XH_NUM_FIELDS - 1; i >= 0; i--) {
        idx[i] = (int)(n % (uint64_t)xhFields[i].count);
        n /= (uint64_t)xhFields[i].count;
    }
    return qtrue;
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
