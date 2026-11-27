#include <gint/display.h>
#include <gint/keyboard.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RGB(r,g,b) ((((r)>>3)<<11)|(((g)>>2)<<5)|((b)>>3))
#define BG     RGB(244,246,250)
#define INK    RGB(28,34,48)
#define GRAY   RGB(110,118,135)
#define LINEC  RGB(205,210,222)
#define TEAL   RGB(13,148,136)
#define BLUE   RGB(37,84,199)
#define PURPLE RGB(124,58,200)
#define RED    RGB(200,40,50)
#define WHITE  0xFFFF

#define MAXE 14
#define MAXS 14
#define MAXR (MAXE + 1)

typedef struct { char l[24]; char v[72]; } Line;

#define LNP(a, ...) do { snprintf(ln[nl].l, sizeof ln[nl].l, "%s", a); \
    snprintf(ln[nl].v, sizeof ln[nl].v, __VA_ARGS__); nl++; } while(0)
#define LNH(a) do { snprintf(ln[nl].l, sizeof ln[nl].l, "%s", a); \
    ln[nl].v[0] = 0; nl++; } while(0)

/* ---------- grafica comune ---------- */

static void titlebar(const char *t, int col)
{
    drect(6, 4, 389, 28, col);
    dprint_opt(197, 16, WHITE, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "%s", t);
}

static void softbar(const char *t)
{
    drect(6, 202, 389, 219, LINEC);
    dprint_opt(197, 211, GRAY, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "%s", t);
}

static void softkeys(const char *l[6])
{
    for(int i = 0; i < 6; i++) {
        if(!l[i][0]) continue;
        int x = 6 + i * 64;
        drect(x, 202, x + 62, 219, INK);
        dprint_opt(x + 31, 211, WHITE, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "%s", l[i]);
    }
}

static int wrap(const char *s, int w, char out[][64], int maxl)
{
    int n = 0, len = 0;
    out[0][0] = 0;
    const char *p = s;
    while(*p) {
        char word[64]; int wl = 0;
        while(*p == ' ') p++;
        while(*p && *p != ' ' && wl < 60) word[wl++] = *p++;
        word[wl] = 0;
        if(!wl) break;
        if(len > 0 && len + 1 + wl > w) {
            if(n + 1 >= maxl) break;
            n++; out[n][0] = 0; len = 0;
        }
        if(len > 0) out[n][len++] = ' ';
        strcpy(out[n] + len, word);
        len += wl;
    }
    return n + 1;
}

static void results(const char *title, int col, Line *ln, int n)
{
    int top = 0;
    for(;;) {
        dclear(BG);
        titlebar(title, col);
        drect_border(10, 34, 385, 198, WHITE, 1, LINEC);
        for(int r = 0; r < 9 && top + r < n; r++) {
            Line *L = &ln[top + r];
            int y = 51 + r * 17;
            if(L->v[0] == 0)
                dprint_opt(20, y, col, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "%s", L->l);
            else if(L->l[0] == 0)
                dprint_opt(20, y, INK, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "%s", L->v);
            else {
                dprint_opt(20, y, GRAY, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "%s", L->l);
                dprint_opt(375, y, INK, C_NONE, DTEXT_RIGHT, DTEXT_MIDDLE, "%s", L->v);
            }
        }
        softbar(n > 9 ? "frecce: scorri    EXE: indietro" : "EXE: indietro");
        dupdate();
        int k = getkey().key;
        if(k == KEY_EXE || k == KEY_EXIT) return;
        if(k == KEY_UP && top > 0) top--;
        if(k == KEY_DOWN && top + 9 < n) top++;
    }
}

static void errore(const char *msg)
{
    Line ln[8]; int nl = 0;
    char w[6][64];
    LNH("Errore");
    int n = wrap(msg, 50, w, 6);
    for(int i = 0; i < n; i++) {
        ln[nl].l[0] = 0;
        snprintf(ln[nl].v, sizeof ln[nl].v, "%s", w[i]);
        nl++;
    }
    results("Attenzione", RED, ln, nl);
}

/* ---------- formule chimiche ---------- */

static int ne;
static char en[MAXE][3];
static char sp[MAXS][32];
static int sd[MAXS];
static long cnt[MAXS][MAXE], chg[MAXS];
static long long M[MAXR][MAXS];

static int eidx(const char *s)
{
    for(int i = 0; i < ne; i++) if(!strcmp(en[i], s)) return i;
    if(ne >= MAXE) return -1;
    strcpy(en[ne], s);
    return ne++;
}

static long num(const char **p)
{
    if(**p < '0' || **p > '9') return 1;
    long m = 0; int d = 0;
    while(**p >= '0' && **p <= '9' && d < 4) { m = m * 10 + (**p - '0'); (*p)++; d++; }
    return m;
}

static int parse_group(const char **p, long *c)
{
    while(**p && **p != ')' && **p != '^') {
        if(**p == '(') {
            long sub[MAXE];
            for(int i = 0; i < MAXE; i++) sub[i] = 0;
            (*p)++;
            if(parse_group(p, sub)) return -1;
            if(**p != ')') return -1;
            (*p)++;
            long m = num(p);
            for(int i = 0; i < MAXE; i++) c[i] += sub[i] * m;
        } else if(**p >= 'A' && **p <= 'Z') {
            char s[3] = {**p, 0, 0};
            (*p)++;
            if(**p >= 'a' && **p <= 'z') { s[1] = **p; (*p)++; }
            long m = num(p);
            int k = eidx(s);
            if(k < 0) return -1;
            c[k] += m;
        } else return -1;
    }
    return 0;
}

static int parse_species(const char *s, long *c, long *charge)
{
    const char *p = s;
    for(int i = 0; i < MAXE; i++) c[i] = 0;
    *charge = 0;
    if(parse_group(&p, c)) return -1;
    if(*p == '^') {
        p++;
        long m = 0; int dg = 0;
        while(*p >= '0' && *p <= '9') { m = m * 10 + (*p - '0'); p++; dg++; }
        if(!dg) m = 1;
        if(*p == '+') *charge = m;
        else if(*p == '-') *charge = -m;
        else return -1;
        p++;
    }
    return *p ? -1 : 0;
}

/* ---------- risoluzione ---------- */

static long long gcdll(long long a, long long b)
{
    if(a < 0) a = -a;
    if(b < 0) b = -b;
    while(b) { long long t = a % b; a = b; b = t; }
    return a;
}

/* 0 = ok, 1 = nessuna soluzione, 2 = soluzioni multiple */
static int solve(int nr, int nc, long long *x)
{
    int pc[MAXR], row = 0;
    for(int c = 0; c < nc && row < nr; c++) {
        int r = -1;
        for(int i = row; i < nr; i++) if(M[i][c]) { r = i; break; }
        if(r < 0) continue;
        if(r != row)
            for(int j = 0; j < nc; j++) {
                long long t = M[r][j]; M[r][j] = M[row][j]; M[row][j] = t;
            }
        for(int i = 0; i < nr; i++) {
            if(i == row || !M[i][c]) continue;
            long long a = M[row][c], b = M[i][c], g = 0;
            for(int j = 0; j < nc; j++) {
                M[i][j] = M[i][j] * a - M[row][j] * b;
                g = gcdll(g, M[i][j]);
            }
            if(g > 1) for(int j = 0; j < nc; j++) M[i][j] /= g;
        }
        pc[row++] = c;
    }
    if(row == nc) return 1;
    if(nc - row > 1) return 2;

    int f = -1;
    for(int c = 0; c < nc && f < 0; c++) {
        int isp = 0;
        for(int i = 0; i < row; i++) if(pc[i] == c) isp = 1;
        if(!isp) f = c;
    }
    long long L = 1;
    for(int i = 0; i < row; i++) {
        long long p = M[i][pc[i]], a = M[i][f];
        if(a == 0) continue;
        long long den = (p < 0 ? -p : p) / gcdll(p, a);
        L = L / gcdll(L, den) * den;
    }
    for(int j = 0; j < nc; j++) x[j] = 0;
    x[f] = L;
    for(int i = 0; i < row; i++) x[pc[i]] = -(M[i][f] * L) / M[i][pc[i]];
    long long g = 0;
    for(int j = 0; j < nc; j++) g = gcdll(g, x[j]);
    if(g > 1) for(int j = 0; j < nc; j++) x[j] /= g;
    if(x[0] < 0) for(int j = 0; j < nc; j++) x[j] = -x[j];
    return 0;
}

static void bilancia(int mode, const char *buf)
{
    int ns = 0, side = 1, arrows = 0, l = 0, nre = 0, npr = 0;
    char t[32];
    for(const char *q = buf;; q++) {
        char ch = *q;
        if(ch == ' ' || ch == '>' || ch == 0) {
            if(l) {
                if(ns >= MAXS - 2) { errore("Troppi composti (massimo 12)."); return; }
                t[l] = 0;
                strcpy(sp[ns], t);
                sd[ns] = side;
                ns++;
                if(side > 0) nre++; else npr++;
                l = 0;
            }
            if(ch == '>') { arrows++; side = -1; }
            if(ch == 0) break;
        } else if(l < 31) t[l++] = ch;
    }
    if(arrows != 1) { errore("Serve una sola freccia (tasto F3)."); return; }
    if(!nre || !npr) { errore("Servono almeno un reagente e un prodotto."); return; }

    int nuser = ns;
    if(mode >= 1) {
        const char *ex[2] = {"H2O", mode == 1 ? "H^+" : "OH^-"};
        for(int i = 0; i < 2; i++) {
            int dup = 0;
            for(int j = 0; j < ns; j++) if(!strcmp(sp[j], ex[i])) dup = 1;
            if(!dup) { strcpy(sp[ns], ex[i]); sd[ns] = 1; ns++; }
        }
    }

    ne = 0;
    for(int j = 0; j < ns; j++) {
        if(parse_species(sp[j], cnt[j], &chg[j])) {
            char m[64];
            snprintf(m, sizeof m, "Formula non valida: %s", sp[j]);
            errore(m);
            return;
        }
    }
    int nr = ne + 1;
    for(int i = 0; i < nr; i++)
        for(int j = 0; j < ns; j++)
            M[i][j] = (long long)sd[j] * (i < ne ? cnt[j][i] : chg[j]);

    long long x[MAXS];
    int rc = solve(nr, ns, x);
    if(rc == 1) { errore("Non si puo' bilanciare con questi composti. Controlla formule e lati."); return; }
    if(rc == 2) { errore("Soluzione non unica: ci sono piu' reazioni possibili. Togli qualche composto."); return; }
    for(int j = 0; j < nuser; j++)
        if(x[j] <= 0) { errore("Un composto resta a zero o e' dal lato sbagliato."); return; }

    char lhs[200] = "", rhs[200] = "", pc[48];
    for(int j = 0; j < ns; j++) {
        long long c = x[j];
        int s = sd[j];
        if(j >= nuser) {
            if(c == 0) continue;
            s = c > 0 ? 1 : -1;
            if(c < 0) c = -c;
        }
        char *dst = s > 0 ? lhs : rhs;
        if(dst[0]) strcat(dst, " + ");
        if(c != 1) { snprintf(pc, sizeof pc, "%ld ", (long)c); strcat(dst, pc); }
        strcat(dst, sp[j]);
    }
    char eq[420];
    snprintf(eq, sizeof eq, "%s -> %s", lhs, rhs);

    Line ln[40]; int nl = 0;
    char w[6][64];
    if(mode == 1) LNP("Ambiente", "acido");
    if(mode == 2) LNP("Ambiente", "basico");
    LNH("Equazione bilanciata");
    int n = wrap(eq, 50, w, 6);
    for(int i = 0; i < n; i++) {
        ln[nl].l[0] = 0;
        snprintf(ln[nl].v, sizeof ln[nl].v, "%s", w[i]);
        nl++;
    }
    LNH("Coefficienti");
    for(int j = 0; j < ns; j++) {
        long long c = x[j];
        int s = sd[j];
        if(j >= nuser) {
            if(c == 0) continue;
            s = c > 0 ? 1 : -1;
            if(c < 0) c = -c;
        }
        LNP(sp[j], "%ld  %s", (long)c, s > 0 ? "reag." : "prod.");
    }
    results("Reazione bilanciata", mode == 0 ? TEAL : (mode == 1 ? BLUE : PURPLE), ln, nl);
}

/* ---------- tavola periodica ---------- */

static const char *ROWS[9] = {
    "H . . . . . . . . . . . . . . . . He",
    "Li Be . . . . . . . . . . B C N O F Ne",
    "Na Mg . . . . . . . . . . Al Si P S Cl Ar",
    "K Ca Sc Ti V Cr Mn Fe Co Ni Cu Zn Ga Ge As Se Br Kr",
    "Rb Sr Y Zr Nb Mo Tc Ru Rh Pd Ag Cd In Sn Sb Te I Xe",
    "Cs Ba . Hf Ta W Re Os Ir Pt Au Hg Tl Pb Bi Po At Rn",
    "Fr Ra . Rf Db Sg Bh Hs Mt Ds Rg Cn Nh Fl Mc Lv Ts Og",
    ". . La Ce Pr Nd Pm Sm Eu Gd Tb Dy Ho Er Tm Yb Lu .",
    ". . Ac Th Pa U Np Pu Am Cm Bk Cf Es Fm Md No Lr .",
};
static char tb[9][18][3];
static int tb_ready = 0, sr = 3, sc = 7;

static void tb_init(void)
{
    for(int r = 0; r < 9; r++) {
        const char *p = ROWS[r];
        for(int c = 0; c < 18; c++) {
            while(*p == ' ') p++;
            int k = 0;
            while(*p && *p != ' ' && k < 2) tb[r][c][k++] = *p++;
            tb[r][c][k] = 0;
            if(k == 1 && tb[r][c][0] == '.') tb[r][c][0] = 0;
        }
    }
    tb_ready = 1;
}

static int nearest(int r, int c)
{
    for(int d = 0; d < 18; d++) {
        if(c - d >= 0 && tb[r][c - d][0]) return c - d;
        if(c + d < 18 && tb[r][c + d][0]) return c + d;
    }
    return -1;
}

static const char *pick(void)
{
    if(!tb_ready) tb_init();
    if(!tb[sr][sc][0]) { sr = 3; sc = 7; }
    for(;;) {
        dclear(BG);
        titlebar("Scegli l'elemento", TEAL);
        for(int r = 0; r < 9; r++)
            for(int c = 0; c < 18; c++) {
                if(!tb[r][c][0]) continue;
                int x = 9 + c * 21, y = 34 + r * 17 + (r >= 7 ? 4 : 0);
                int sel = (r == sr && c == sc);
                drect(x, y, x + 19, y + 15, sel ? BLUE : WHITE);
                drect_border(x, y, x + 19, y + 15, C_NONE, 1, LINEC);
                dprint_opt(x + 10, y + 8, sel ? WHITE : INK, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "%s", tb[r][c]);
            }
        softbar("frecce: muovi    EXE: scegli    EXIT: annulla");
        dupdate();
        int k = getkey().key;
        if(k == KEY_EXIT) return NULL;
        if(k == KEY_EXE) return tb[sr][sc];
        if(k == KEY_LEFT)
            for(int j = sc - 1; j >= 0; j--) if(tb[sr][j][0]) { sc = j; break; }
        if(k == KEY_RIGHT)
            for(int j = sc + 1; j < 18; j++) if(tb[sr][j][0]) { sc = j; break; }
        if(k == KEY_UP)
            for(int r = sr - 1; r >= 0; r--) {
                int n = nearest(r, sc);
                if(n >= 0) { sr = r; sc = n; break; }
            }
        if(k == KEY_DOWN)
            for(int r = sr + 1; r < 9; r++) {
                int n = nearest(r, sc);
                if(n >= 0) { sr = r; sc = n; break; }
            }
    }
}

/* ---------- editor ---------- */

static void editor(int mode)
{
    static const char *tt[3] = {"Reazione normale", "Redox in ambiente acido", "Redox in ambiente basico"};
    static const int cols[3] = {TEAL, BLUE, PURPLE};
    static const char *ex[3] = {"C3H8 O2>CO2 H2O", "MnO4^- Fe^2+>Mn^2+ Fe^3+", "MnO4^- I^->MnO2 I2"};
    static const int dk[10] = {KEY_0, KEY_1, KEY_2, KEY_3, KEY_4,
                               KEY_5, KEY_6, KEY_7, KEY_8, KEY_9};
    char buf[128];
    int bl = 0;
    buf[0] = 0;

    for(;;) {
        char disp[560];
        int dl = 0;
        for(int i = 0; i < bl; i++) {
            if(buf[i] == ' ') dl += sprintf(disp + dl, " + ");
            else if(buf[i] == '>') dl += sprintf(disp + dl, " -> ");
            else disp[dl++] = buf[i];
        }
        disp[dl++] = '_';
        disp[dl] = 0;
        char w[14][64];
        int n = wrap(disp, 46, w, 14);
        int start = n > 5 ? n - 5 : 0;

        dclear(BG);
        titlebar(tt[mode], cols[mode]);
        drect_border(10, 34, 385, 128, WHITE, 2, cols[mode]);
        for(int i = start; i < n; i++)
            dprint_opt(20, 48 + (i - start) * 17, INK, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "%s", w[i]);
        dprint_opt(20, 144, GRAY, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "0-9 cifre     ( ) gruppi     DEL cancella");
        dprint_opt(20, 160, GRAY, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "Carica: F4, cifra, poi + o -  (es. Fe^3+)");
        dprint_opt(20, 176, GRAY, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "Separa i composti con + NUOVO (F2)");
        dprint_opt(20, 192, GRAY, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "EXIT: torna al menu");
        const char *lb[6] = {"ELEMENTO", "+ NUOVO", "->", "CARICA", "ESEMPIO", "BILANCIA"};
        softkeys(lb);
        dupdate();

        int k = getkey().key;
        char last = bl ? buf[bl - 1] : 0;
        if(k == KEY_EXIT) return;
        if(k == KEY_F6 || k == KEY_EXE) { bilancia(mode, buf); continue; }
        if(k == KEY_F5) { strcpy(buf, ex[mode]); bl = strlen(buf); continue; }
        if(k == KEY_DEL && bl > 0) { buf[--bl] = 0; continue; }
        if(k == KEY_F1) {
            const char *s = pick();
            if(s && bl + 2 < 120) { strcat(buf, s); bl = strlen(buf); }
            continue;
        }
        if(k == KEY_F2 && bl > 0 && last != ' ' && last != '>' && bl < 120) {
            buf[bl++] = ' '; buf[bl] = 0; continue;
        }
        if(k == KEY_F3 && bl > 0 && !strchr(buf, '>')) {
            if(last == ' ') buf[bl - 1] = '>';
            else if(bl < 120) { buf[bl++] = '>'; buf[bl] = 0; }
            continue;
        }
        if(bl >= 120) continue;
        char add = 0;
        if(k == KEY_F4 || k == KEY_POWER) add = '^';
        if(k == KEY_LEFTP) add = '(';
        if(k == KEY_RIGHTP) add = ')';
        if(k == KEY_ADD) add = '+';
        if(k == KEY_SUB) add = '-';
        for(int i = 0; i < 10; i++) if(k == dk[i]) add = '0' + i;
        if(add) { buf[bl++] = add; buf[bl] = 0; }
    }
}

/* ---------- menu ---------- */

static void draw_menu(int sel)
{
    static const char *name[3] = {"Reazione normale", "Redox acido", "Redox basico"};
    static const char *sub[3] = {"bilancia atomi e carica", "aggiunge H+ e H2O", "aggiunge OH- e H2O"};
    static const int col[3] = {TEAL, BLUE, PURPLE};
    dclear(BG);
    titlebar("CHIMICA: bilancia reazioni", TEAL);
    for(int i = 0; i < 3; i++) {
        int y = 40 + i * 54;
        drect(14, y, 381, y + 49, col[i]);
        if(sel == i) drect_border(11, y - 3, 384, y + 52, C_NONE, 3, INK);
        drect(24, y + 11, 51, y + 38, WHITE);
        dprint_opt(37, y + 24, col[i], C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "%d", i + 1);
        dprint_opt(66, y + 16, WHITE, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "%s", name[i]);
        dprint_opt(66, y + 34, WHITE, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "%s", sub[i]);
    }
    softbar("tasti 1-3 o frecce + EXE        EXIT: esci");
    dupdate();
}

int main(void)
{
    int sel = 0;
    for(;;) {
        draw_menu(sel);
        int k = getkey().key;
        if(k == KEY_EXIT) return 1;
        if(k == KEY_1) { sel = 0; editor(0); }
        if(k == KEY_2) { sel = 1; editor(1); }
        if(k == KEY_3) { sel = 2; editor(2); }
        if(k == KEY_UP && sel > 0) sel--;
        if(k == KEY_DOWN && sel < 2) sel++;
        if(k == KEY_EXE) editor(sel);
    }
}