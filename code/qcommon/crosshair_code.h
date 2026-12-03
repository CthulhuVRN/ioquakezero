/*
===========================================================================
Copyright (C) 2026 ioquakelive contributors

This file is part of ioquakelive source code.

ioquakelive source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

ioquakelive source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with ioquakelive source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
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

static ID_INLINE int XH_Check(const int* sym) {
    int i, sum = 0;

    for (i = 0; i < XH_DATA; i++) {
        sum += (2 * i + 1) * sym[i];
    }
    return sum & 31;
}

static ID_INLINE int XH_Symbol(char c) {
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

static ID_INLINE qboolean XH_Decode(const char* text, int* idx) {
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
