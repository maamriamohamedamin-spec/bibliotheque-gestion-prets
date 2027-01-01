/* gui.c — Interface graphique Win32 de l'application « Bibliothèque Municipale ».
   Même charte que la maquette HTML (bleu nuit et or) : en-tête avec onglets,
   bandeau d'accueil, cartes de livres, tableaux, boutons, formulaires, listes
   déroulantes, boîtes de confirmation et notifications. C99 + API Windows. */

#define WINVER 0x0601
#define _WIN32_WINNT 0x0601
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "adherent.h"
#include "config.h"
#include "fichier.h"
#include "livre.h"
#include "pret.h"
#include "ui.h" /* ui_normaliser, ui_formater_euros, ui_longueur */

/* ------------------------------------------------------------------ */
/* Thème (identique à la maquette web, thème sombre)                   */
/* ------------------------------------------------------------------ */

#define C_BG          RGB(0x0c, 0x12, 0x20)
#define C_SF          RGB(0x15, 0x1d, 0x30)
#define C_TX          RGB(0xe8, 0xeb, 0xf2)
#define C_MU          RGB(0x98, 0xa2, 0xb3)
#define C_LN          RGB(0x27, 0x32, 0x4a)
#define C_NAVY        RGB(0x0f, 0x1f, 0x3d)
#define C_NAVY2       RGB(0x1c, 0x34, 0x61)
#define C_GOLD        RGB(0xc8, 0xa2, 0x4a)
#define C_GOLD_TXT    RGB(0x1b, 0x15, 0x03)
#define C_OK          RGB(0x5f, 0xd3, 0x94)
#define C_WARN        RGB(0xf0, 0xb9, 0x55)
#define C_BAD         RGB(0xff, 0x8a, 0x7e)
#define C_OKB         RGB(0x12, 0x30, 0x1f)
#define C_WB          RGB(0x33, 0x28, 0x0e)
#define C_BB          RGB(0x3a, 0x17, 0x13)
#define C_BTN_TXT     RGB(0x1b, 0x15, 0x03)
#define C_GHOST_BORD  RGB(0x4b, 0x62, 0x8c)
#define C_TAB_TXT     RGB(0xc9, 0xd3, 0xe6)
#define C_PARA        RGB(0xc9, 0xd3, 0xe6)
#define C_FOOT_TXT    RGB(0x9f, 0xb0, 0xcf)
#define C_CREAM       RGB(0xf1, 0xdf, 0xae)
#define CLR_NONE      ((COLORREF)0xFFFFFFFF)

#define HEADER_H 62

enum { F_TXT, F_TXB, F_SM, F_SMB, F_XS, F_H1, F_H2, F_H3, F_LOGO, F_NUM, F_ICON, F_EYE, F_COUNT };

static HFONT g_font[F_COUNT];
static HWND g_hwnd = NULL;
static int g_W = 1280, g_H = 900;

/* ------------------------------------------------------------------ */
/* État de l'interface                                                 */
/* ------------------------------------------------------------------ */

static int g_view = 0;           /* 0 accueil, 1 livres, 2 adhérents, 3 prêts, 4 params */
static int g_scroll[5];
static int g_content_h[5];

enum { OV_NONE = 0, OV_CONFIRM, OV_COMBO_LIVRE, OV_COMBO_ADH };
static int g_overlay = OV_NONE;
static char g_confirm_txt[200];
static int g_confirm_act = 0, g_confirm_arg = 0;
enum { CA_NONE = 0, CA_DEL_LIVRE, CA_DEL_ADH, CA_RESET };

static int g_livre_choisi = 0, g_adh_choisi = 0;
static RECT g_combo_rect[2];
static int g_hist_num = 0;

#define TOAST_MAX 320
static char g_toast[TOAST_MAX];
static DWORD g_toast_fin = 0;

/* Champs de saisie */
typedef struct {
    char *buf;
    int cap;
    int max;
    int numeric;
    int decimal;
    RECT r; /* coordonnées client */
} Field;

static Field g_fields[16];
static int g_nfields = 0;
static int g_focus = -1;

/* Zones cliquables */
enum {
    H_TAB = 1, H_HERO_PREN, H_HERO_CAT, H_DEL_LIVRE, H_ADD_LIVRE, H_FIELD,
    H_COMBO_LIVRE, H_COMBO_ADH, H_COMBO_ITEM, H_LEND, H_RENDRE, H_PROLONGER,
    H_HIST, H_DEL_ADH, H_ADD_ADH, H_SAVE_PARAMS, H_RESET, H_CONFIRM_OUI, H_CONFIRM_NON
};

typedef struct {
    int type;
    int arg;
    RECT r;
} Hot;

#define HOT_MAX 900
static Hot g_hots[HOT_MAX];
static int g_nhots = 0;
static int g_hot_type = 0, g_hot_arg = 0;
static int g_oy = 0;            /* décalage vertical du contenu (coordonnées client) */
static int g_clip_content = 0;  /* 1 pendant le dessin du contenu défilant */

/* ------------------------------------------------------------------ */
/* Polices                                                             */
/* ------------------------------------------------------------------ */

static HFONT creer_police(int px, int gras, int serif)
{
    return CreateFontW(-px, 0, 0, 0, gras ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, serif ? L"Georgia" : L"Segoe UI");
}

static void creer_polices(void)
{
    g_font[F_TXT] = creer_police(14, 0, 0);
    g_font[F_TXB] = creer_police(14, 1, 0);
    g_font[F_SM] = creer_police(13, 0, 0);
    g_font[F_SMB] = creer_police(13, 1, 0);
    g_font[F_XS] = creer_police(11, 0, 0);
    g_font[F_H1] = creer_police(38, 1, 1);
    g_font[F_H2] = creer_police(26, 1, 1);
    g_font[F_H3] = creer_police(17, 1, 1);
    g_font[F_LOGO] = creer_police(19, 1, 1);
    g_font[F_NUM] = creer_police(31, 1, 1);
    g_font[F_ICON] = creer_police(18, 0, 0);
    g_font[F_EYE] = creer_police(12, 1, 0);
}

/* ------------------------------------------------------------------ */
/* Primitives de dessin                                                */
/* ------------------------------------------------------------------ */

static COLORREF mixer(COLORREF a, COLORREF b, int pct_a)
{
    int r = (GetRValue(a) * pct_a + GetRValue(b) * (100 - pct_a)) / 100;
    int g = (GetGValue(a) * pct_a + GetGValue(b) * (100 - pct_a)) / 100;
    int bl = (GetBValue(a) * pct_a + GetBValue(b) * (100 - pct_a)) / 100;
    return RGB(r, g, bl);
}

static void remplir(HDC dc, int x, int y, int w, int h, COLORREF c)
{
    RECT r;
    HBRUSH b = CreateSolidBrush(c);
    r.left = x;
    r.top = y;
    r.right = x + w;
    r.bottom = y + h;
    FillRect(dc, &r, b);
    DeleteObject(b);
}

static void arrondi(HDC dc, int x, int y, int w, int h, int rad, COLORREF fond, COLORREF bord, int ep)
{
    HBRUSH br = (fond == CLR_NONE) ? (HBRUSH)GetStockObject(NULL_BRUSH) : CreateSolidBrush(fond);
    HPEN pen = (bord == CLR_NONE) ? (HPEN)GetStockObject(NULL_PEN) : CreatePen(PS_SOLID, ep, bord);
    HGDIOBJ ob = SelectObject(dc, br);
    HGDIOBJ op = SelectObject(dc, pen);
    RoundRect(dc, x, y, x + w, y + h, rad, rad);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    if (fond != CLR_NONE)
        DeleteObject(br);
    if (bord != CLR_NONE)
        DeleteObject(pen);
}

static void degrade(HDC dc, int x, int y, int w, int h, COLORREF haut, COLORREF bas)
{
    int i;
    if (h <= 0 || w <= 0)
        return;
    for (i = 0; i < h; i++) {
        int pct = (h > 1) ? (i * 100) / (h - 1) : 0;
        remplir(dc, x, y + i, w, 1, mixer(bas, haut, 100 - pct));
    }
}

static COLORREF couleur_hsl(int h, int s, int l)
{
    float hh = (float)h / 360.0f, ss = (float)s / 100.0f, ll = (float)l / 100.0f;
    float c = (1.0f - fabsf(2.0f * ll - 1.0f)) * ss;
    float x2 = c * (1.0f - fabsf(fmodf(hh * 6.0f, 2.0f) - 1.0f));
    float m = ll - c / 2.0f;
    float r = 0, g = 0, b = 0;
    int seg = (int)(hh * 6.0f) % 6;
    switch (seg) {
    case 0: r = c; g = x2; break;
    case 1: r = x2; g = c; break;
    case 2: g = c; b = x2; break;
    case 3: g = x2; b = c; break;
    case 4: r = x2; b = c; break;
    default: r = c; b = x2; break;
    }
    return RGB((int)((r + m) * 255.0f + 0.5f), (int)((g + m) * 255.0f + 0.5f), (int)((b + m) * 255.0f + 0.5f));
}

/* Conversion UTF-8 -> UTF-16 (anneau de tampons). */
static const wchar_t *wt(const char *s)
{
    static wchar_t ring[12][1024];
    static int idx = 0;
    wchar_t *b = ring[idx];
    int n;
    idx = (idx + 1) % 12;
    if (s == NULL)
        s = "";
    n = MultiByteToWideChar(CP_UTF8, 0, s, -1, b, 1024);
    if (n <= 0)
        b[0] = 0;
    return b;
}

static int largeur_texte(HDC dc, int f, const char *s)
{
    SIZE sz;
    const wchar_t *t = wt(s);
    HGDIOBJ old = SelectObject(dc, g_font[f]);
    SetBkMode(dc, TRANSPARENT);
    GetTextExtentPoint32W(dc, t, (int)wcslen(t), &sz);
    SelectObject(dc, old);
    return sz.cx;
}

static void texte_xy(HDC dc, int f, COLORREF c, int x, int y, const char *s)
{
    const wchar_t *t = wt(s);
    SelectObject(dc, g_font[f]);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    TextOutW(dc, x, y, t, (int)wcslen(t));
}

static void texte_zone(HDC dc, int f, COLORREF c, int x, int y, int w, int h, const char *s, UINT drapeaux)
{
    RECT r;
    const wchar_t *t = wt(s);
    r.left = x;
    r.top = y;
    r.right = x + w;
    r.bottom = y + h;
    SelectObject(dc, g_font[f]);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, t, -1, &r, drapeaux);
}

/* ------------------------------------------------------------------ */
/* Zones cliquables                                                    */
/* ------------------------------------------------------------------ */

static void hot_add(int type, int arg, int x, int y, int w, int h)
{
    RECT r;
    if (g_nhots >= HOT_MAX)
        return;
    r.left = x;
    r.top = y + g_oy;
    r.right = x + w;
    r.bottom = y + h + g_oy;
    if (g_clip_content) {
        if (r.top < HEADER_H)
            r.top = HEADER_H;
        if (r.bottom > g_H)
            r.bottom = g_H;
        if (r.left < 0)
            r.left = 0;
        if (r.right > g_W)
            r.right = g_W;
    }
    if (r.right - r.left <= 0 || r.bottom - r.top <= 0)
        return;
    g_hots[g_nhots].type = type;
    g_hots[g_nhots].arg = arg;
    g_hots[g_nhots].r = r;
    g_nhots++;
}

static Hot *hot_find(int mx, int my)
{
    int i;
    POINT pt;
    pt.x = mx;
    pt.y = my;
    for (i = g_nhots - 1; i >= 0; i--) {
        if (PtInRect(&g_hots[i].r, pt))
            return &g_hots[i];
    }
    return NULL;
}

/* ------------------------------------------------------------------ */
/* Boutons, pastilles, champs                                          */
/* ------------------------------------------------------------------ */

enum { BTN_GOLD = 0, BTN_GHOST, BTN_LINE, BTN_RED };

static void bouton(HDC dc, int x, int y, int w, int h, const char *label, int style, int survol)
{
    COLORREF fond, bord = CLR_NONE, txt;
    int f = (h <= 32) ? F_SMB : F_TXB;
    switch (style) {
    case BTN_GOLD:
        fond = survol ? mixer(C_GOLD, RGB(255, 255, 255), 88) : C_GOLD;
        txt = C_BTN_TXT;
        break;
    case BTN_GHOST:
        fond = survol ? C_NAVY2 : C_NAVY;
        bord = C_GHOST_BORD;
        txt = RGB(255, 255, 255);
        break;
    case BTN_RED:
        fond = survol ? mixer(C_BB, RGB(255, 255, 255), 92) : C_BB;
        txt = C_BAD;
        break;
    default:
        fond = survol ? mixer(C_NAVY2, C_SF, 55) : C_SF;
        bord = survol ? C_GOLD : C_LN;
        txt = C_TX;
        break;
    }
    arrondi(dc, x, y, w, h, 9, fond, bord, 1);
    texte_zone(dc, f, txt, x, y, w, h, label, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

static int largeur_bouton(HDC dc, const char *label, int petit)
{
    return largeur_texte(dc, petit ? F_SMB : F_TXB, label) + (petit ? 24 : 40);
}

static int pastille(HDC dc, int x, int y, const char *txt, COLORREF fg, COLORREF bg)
{
    int lw = largeur_texte(dc, F_SMB, txt);
    int w = lw + 20, h = 24;
    arrondi(dc, x, y, w, h, h, bg, CLR_NONE, 0);
    texte_zone(dc, F_SMB, fg, x, y, w, h, txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    return w;
}

static int curseur_visible(void)
{
    return ((GetTickCount() / 530) & 1) == 0;
}

static void fields_begin(void)
{
    g_nfields = 0;
}

static int field_draw(HDC dc, int x, int y, int w, int h, const char *invite, char *buf, int cap, int max,
                      int numeric, int decimal_h)
{
    int idx = g_nfields;
    int focus;
    if (idx >= 16)
        return -1;
    g_fields[idx].buf = buf;
    g_fields[idx].cap = cap;
    g_fields[idx].max = max;
    g_fields[idx].numeric = numeric;
    g_fields[idx].decimal = decimal_h;
    g_fields[idx].r.left = x;
    g_fields[idx].r.top = y + g_oy;
    g_fields[idx].r.right = x + w;
    g_fields[idx].r.bottom = y + h + g_oy;
    g_nfields++;
    focus = (idx == g_focus);
    arrondi(dc, x, y, w, h, 9, C_SF, focus ? C_GOLD : C_LN, focus ? 2 : 1);
    if (buf[0] == '\0')
        texte_zone(dc, F_TXT, C_MU, x + 12, y, w - 22, h, invite, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    else
        texte_zone(dc, F_TXT, C_TX, x + 12, y, w - 22, h, buf, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (focus && curseur_visible()) {
        int lx = x + 12 + (buf[0] ? largeur_texte(dc, F_TXT, buf) : 0) + 1;
        if (lx > x + w - 8)
            lx = x + w - 8;
        remplir(dc, lx, y + h / 2 - 10, 2, 20, C_TX);
    }
    hot_add(H_FIELD, idx, x, y, w, h);
    return idx;
}

static void field_append(int wc)
{
    Field *f;
    wchar_t w2[2];
    char add[8];
    int n;
    size_t len;
    if (g_focus < 0 || g_focus >= g_nfields)
        return;
    f = &g_fields[g_focus];
    if (wc < 32)
        return;
    if (f->numeric && !((wc >= '0' && wc <= '9') || (f->decimal && (wc == '.' || wc == ','))))
        return;
    w2[0] = (wchar_t)wc;
    w2[1] = 0;
    n = WideCharToMultiByte(CP_UTF8, 0, w2, 1, add, sizeof add, NULL, NULL);
    if (n <= 0)
        return;
    len = strlen(f->buf);
    if (len + (size_t)n >= (size_t)f->cap)
        return;
    if (ui_longueur(f->buf) >= f->max && !(f->numeric || f->decimal))
        return;
    memcpy(f->buf + len, add, (size_t)n);
    f->buf[len + (size_t)n] = '\0';
}

static void field_backspace(void)
{
    Field *f;
    size_t len;
    if (g_focus < 0 || g_focus >= g_nfields)
        return;
    f = &g_fields[g_focus];
    len = strlen(f->buf);
    if (len == 0)
        return;
    len--;
    while (len > 0 && (((unsigned char)f->buf[len]) & 0xC0) == 0x80)
        len--;
    f->buf[len] = '\0';
}

/* ------------------------------------------------------------------ */
/* Données des formulaires (persistantes entre les rafraîchissements)  */
/* ------------------------------------------------------------------ */

static char f_q[80];
static char fb_bc[16], fb_bt[110], fb_ba[70], fb_bg[40], fb_by[8], fb_bn[8] = "1";
static char f_qa[80];
static char fb_mn[12], fb_mnom[50], fb_mpre[50], fb_mtel[20];
static char fb_s1[10], fb_s2[10], fb_s3[10], fb_s4[12];

static void toast(const char *m)
{
    snprintf(g_toast, sizeof g_toast, "%s", m);
    g_toast_fin = GetTickCount() + 3200;
}

static void sauver(void)
{
    if (fichier_sauvegarder_tout() != 0)
        toast("Erreur : impossible d'enregistrer les données.");
}

static void remplir_champs_parametres(void)
{
    Config *c = config_get();
    snprintf(fb_s1, sizeof fb_s1, "%d", c->duree_pret);
    snprintf(fb_s2, sizeof fb_s2, "%d", c->max_prets);
    snprintf(fb_s3, sizeof fb_s3, "%d", c->duree_prolongation);
    snprintf(fb_s4, sizeof fb_s4, "%g", c->amende_jour);
}

static void init_selections(void)
{
    int i;
    const Livre *l = livre_trouver(g_livre_choisi);
    if (l == NULL || livre_disponibles(l) < 1) {
        g_livre_choisi = 0;
        for (i = 0; i < livre_nb(); i++) {
            l = livre_get(i);
            if (livre_disponibles(l) > 0) {
                g_livre_choisi = l->code;
                break;
            }
        }
        if (g_livre_choisi == 0 && livre_nb() > 0)
            g_livre_choisi = livre_get(0)->code;
    }
    if (adherent_trouver(g_adh_choisi) == NULL)
        g_adh_choisi = adherent_nb() > 0 ? adherent_get(0)->numero : 0;
    if (g_hist_num > 0 && adherent_trouver(g_hist_num) == NULL)
        g_hist_num = 0;
}

/* ------------------------------------------------------------------ */
/* Actions métier                                                      */
/* ------------------------------------------------------------------ */

static void action_add_livre(void)
{
    Livre l;
    int code = atoi(fb_bc), nb = atoi(fb_bn), annee = atoi(fb_by);
    if (code <= 0 || fb_bt[0] == '\0' || fb_ba[0] == '\0' || nb < 1) {
        toast("Code, titre, auteur et exemplaires sont obligatoires.");
        return;
    }
    if (livre_trouver(code) != NULL) {
        toast("Ce code existe déjà.");
        return;
    }
    memset(&l, 0, sizeof l);
    l.code = code;
    snprintf(l.titre, sizeof l.titre, "%s", fb_bt);
    snprintf(l.auteur, sizeof l.auteur, "%s", fb_ba);
    snprintf(l.categorie, sizeof l.categorie, "%s", fb_bg[0] ? fb_bg : "Divers");
    l.annee = annee;
    l.nb_exemplaires = nb;
    l.nb_disponibles = nb;
    if (livre_ajouter(&l) != 0) {
        toast("Impossible d'ajouter le livre.");
        return;
    }
    fb_bc[0] = fb_bt[0] = fb_ba[0] = fb_bg[0] = fb_by[0] = '\0';
    strcpy(fb_bn, "1");
    toast("Livre ajouté.");
    sauver();
}

static void action_add_adherent(void)
{
    Adherent a;
    int num = atoi(fb_mn);
    if (num <= 0 || fb_mnom[0] == '\0' || fb_mpre[0] == '\0') {
        toast("Numéro, nom et prénom sont obligatoires.");
        return;
    }
    if (adherent_trouver(num) != NULL) {
        toast("Ce numéro existe déjà.");
        return;
    }
    memset(&a, 0, sizeof a);
    a.numero = num;
    snprintf(a.nom, sizeof a.nom, "%s", fb_mnom);
    snprintf(a.prenom, sizeof a.prenom, "%s", fb_mpre);
    snprintf(a.telephone, sizeof a.telephone, "%s", fb_mtel);
    a.date_inscription = date_du_jour();
    if (adherent_ajouter(&a) != 0) {
        toast("Impossible d'ajouter l'adhérent.");
        return;
    }
    fb_mn[0] = fb_mnom[0] = fb_mpre[0] = fb_mtel[0] = '\0';
    toast("Adhérent ajouté.");
    sauver();
}

static void action_lend(void)
{
    Pret cree;
    char msg[240], d[16], t[300];
    if (g_livre_choisi == 0 || g_adh_choisi == 0) {
        toast("Sélection invalide.");
        return;
    }
    if (pret_emprunter(g_livre_choisi, g_adh_choisi, &cree, msg, sizeof msg) != PRET_OK) {
        toast(msg);
        return;
    }
    date_formater(cree.date_retour_prevue, d, sizeof d);
    snprintf(t, sizeof t, "Prêt enregistré. Retour prévu le %s.", d);
    init_selections();
    toast(t);
    sauver();
}

static void action_rendre(int id)
{
    Pret *p = pret_trouver(id);
    int retard = (p != NULL) ? pret_retard_jours(p) : 0;
    Pret rendu;
    char msg[240], t[300], montant[40];
    if (pret_rendre(id, &rendu, msg, sizeof msg) != PRET_OK) {
        toast(msg);
        return;
    }
    if (retard > 0) {
        ui_formater_euros((double)retard * config_get()->amende_jour, montant, sizeof montant);
        snprintf(t, sizeof t, "Livre rendu avec %d j de retard. Amende : %s.", retard, montant);
        toast(t);
    } else {
        toast("Retour enregistré.");
    }
    init_selections();
    sauver();
}

static void action_prolonger(int id)
{
    Pret res;
    char msg[240], t[300], d[16];
    if (pret_prolonger(id, &res, msg, sizeof msg) != PRET_OK) {
        toast(msg);
        return;
    }
    date_formater(res.date_retour_prevue, d, sizeof d);
    snprintf(t, sizeof t, "Prêt prolongé jusqu'au %s.", d);
    toast(t);
    sauver();
}

static void action_save_params(void)
{
    Config c;
    char msg[120], tmp[24];
    size_t i;
    c.duree_pret = atoi(fb_s1);
    c.max_prets = atoi(fb_s2);
    c.duree_prolongation = atoi(fb_s3);
    snprintf(tmp, sizeof tmp, "%s", fb_s4);
    for (i = 0; tmp[i] != '\0'; i++) {
        if (tmp[i] == ',')
            tmp[i] = '.';
    }
    c.amende_jour = atof(tmp);
    if (!config_valider(&c, msg, sizeof msg)) {
        toast(msg);
        return;
    }
    *config_get() = c;
    remplir_champs_parametres();
    sauver();
    toast("Paramètres enregistrés.");
}

static void action_reset(void)
{
    fichier_charger_exemple();
    g_hist_num = 0;
    g_livre_choisi = 0;
    g_adh_choisi = 0;
    remplir_champs_parametres();
    init_selections();
    sauver();
    toast("Données réinitialisées.");
}

static void ouvrir_confirm(const char *question, int act, int arg)
{
    snprintf(g_confirm_txt, sizeof g_confirm_txt, "%s", question);
    g_confirm_act = act;
    g_confirm_arg = arg;
    g_overlay = OV_CONFIRM;
}

static void confirmer_oui(void)
{
    switch (g_confirm_act) {
    case CA_DEL_LIVRE:
        if (livre_supprimer(g_confirm_arg) == 0) {
            g_hist_num = 0;
            init_selections();
            sauver();
        }
        break;
    case CA_DEL_ADH:
        if (adherent_supprimer(g_confirm_arg) == 0) {
            init_selections();
            sauver();
        }
        break;
    case CA_RESET:
        action_reset();
        break;
    default:
        break;
    }
    g_confirm_act = CA_NONE;
}

/* ------------------------------------------------------------------ */
/* Habillage commun                                                    */
/* ------------------------------------------------------------------ */

static int view_width(void)
{
    int cw = g_W - 40;
    if (cw > 1180)
        cw = 1180;
    if (cw < 400)
        cw = 400;
    return cw;
}

static int view_x(void)
{
    return (g_W - view_width()) / 2;
}

static void draw_header(HDC dc)
{
    static const char *onglets[5] = {"Accueil", "Livres", "Adhérents", "Prêts", "Paramètres"};
    int x = view_x(), cw = view_width();
    int i, lw[5], total = 0, tx;
    remplir(dc, 0, 0, g_W, HEADER_H, C_NAVY);
    remplir(dc, 0, HEADER_H - 2, g_W, 2, C_GOLD);
    /* logo : livre stylisé */
    arrondi(dc, x, 15, 32, 32, 8, C_GOLD, CLR_NONE, 0);
    remplir(dc, x + 8, 23, 7, 15, C_NAVY);
    remplir(dc, x + 17, 23, 7, 15, C_NAVY);
    remplir(dc, x + 16, 23, 1, 15, C_GOLD);
    texte_xy(dc, F_LOGO, RGB(255, 255, 255), x + 44, 19, "Bibliothèque Municipale");
    for (i = 0; i < 5; i++) {
        lw[i] = largeur_texte(dc, F_TXB, onglets[i]) + 28;
        total += lw[i] + 4;
    }
    tx = x + cw - total;
    for (i = 0; i < 5; i++) {
        int survol = (g_hot_type == H_TAB && g_hot_arg == i);
        if (i == g_view)
            arrondi(dc, tx, 14, lw[i], 34, 8, C_GOLD, CLR_NONE, 0);
        else if (survol)
            arrondi(dc, tx, 14, lw[i], 34, 8, C_NAVY2, CLR_NONE, 0);
        texte_zone(dc, F_TXB, (i == g_view) ? C_BTN_TXT : C_TAB_TXT, tx, 14, lw[i], 34, onglets[i],
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        hot_add(H_TAB, i, tx, 14, lw[i], 34);
        tx += lw[i] + 4;
    }
}

static int draw_footer(HDC dc, int y)
{
    remplir(dc, 0, y, g_W, 64, C_NAVY);
    texte_zone(dc, F_SM, C_FOOT_TXT, 0, y, g_W, 64,
               "© 2026 Bibliothèque Municipale · Application de gestion des prêts · Données conservées sur cet appareil",
               DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    return y + 64;
}

static void draw_shelf(HDC dc, int ax, int ay)
{
    static const struct {
        int x, y, w, h;
        COLORREF c;
    } livres[] = {
        {40, 110, 34, 160, RGB(0x2f, 0x5a, 0xa8)}, {78, 80, 30, 190, RGB(0x8a, 0x6a, 0x2c)},
        {112, 130, 38, 140, RGB(0x8a, 0x2f, 0x45)}, {154, 95, 30, 175, RGB(0x3d, 0x8f, 0x78)},
        {188, 140, 34, 130, RGB(0x8a, 0x84, 0x66)}, {226, 70, 36, 200, RGB(0x47, 0x63, 0x9c)},
        {266, 120, 30, 150, RGB(0xb9, 0x79, 0x2f)}, {300, 100, 40, 170, RGB(0x1f, 0x3e, 0x73)},
        {344, 150, 28, 120, RGB(0x7a, 0x4a, 0xa0)}
    };
    int i;
    arrondi(dc, ax + 20, ay + 270, 360, 12, 4, C_GOLD, CLR_NONE, 0);
    for (i = 0; i < 9; i++)
        arrondi(dc, ax + livres[i].x, ay + livres[i].y, livres[i].w, livres[i].h, 3, livres[i].c, CLR_NONE, 0);
    remplir(dc, ax + 48, ay + 130, 18, 3, RGB(0x0b, 0x1a, 0x35));
    remplir(dc, ax + 86, ay + 105, 14, 3, RGB(0x0b, 0x1a, 0x35));
    remplir(dc, ax + 236, ay + 95, 16, 3, RGB(0x0b, 0x1a, 0x35));
    remplir(dc, ax + 310, ay + 125, 20, 3, RGB(0x0b, 0x1a, 0x35));
    arrondi(dc, ax + 308, ay + 18, 44, 44, 44, RGB(0x4f, 0x4a, 0x2d), CLR_NONE, 0);
    arrondi(dc, ax + 54, ay + 44, 12, 12, 12, C_GOLD, CLR_NONE, 0);
}

static void alert_box(HDC dc, int x, int y, int w, const char *icone, const char *titre, const char *reste,
                      COLORREF fg, COLORREF bg)
{
    int lt;
    arrondi(dc, x, y, w, 48, 12, bg, CLR_NONE, 0);
    texte_zone(dc, F_ICON, fg, x + 12, y, 32, 48, icone, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    lt = largeur_texte(dc, F_TXB, titre);
    texte_xy(dc, F_TXB, fg, x + 48, y + 14, titre);
    if (reste[0] != '\0')
        texte_xy(dc, F_TXT, fg, x + 48 + lt, y + 14, reste);
}

/* ------------------------------------------------------------------ */
/* Vue Accueil                                                         */
/* ------------------------------------------------------------------ */

static int draw_accueil(HDC dc)
{
    int x = view_x(), cw = view_width();
    int y, i;
    char buf[128];

    /* Bandeau d'accueil */
    degrade(dc, 0, 0, g_W, 364, RGB(0x1a, 0x32, 0x60), RGB(0x0a, 0x15, 0x30));
    if (cw >= 860)
        draw_shelf(dc, x + cw - 420, 0);
    texte_xy(dc, F_EYE, C_GOLD, x, 40, "ESPACE AGENT · GESTION DES PRÊTS");
    texte_zone(dc, F_H1, RGB(255, 255, 255), x, 66, (cw * 55) / 100, 108,
               "Chaque livre à sa place,\nchaque retour dans les temps.",
               DT_LEFT | DT_WORDBREAK | DT_EDITCONTROL);
    texte_zone(dc, F_TXT, C_PARA, x, 180, 470, 48,
               "Suivez les livres, les adhérents, les prêts et les retards depuis un seul tableau de bord clair et fiable.",
               DT_LEFT | DT_WORDBREAK);
    {
        const char *l1 = "Enregistrer un prêt", *l2 = "Parcourir le catalogue";
        int w1 = largeur_bouton(dc, l1, 0), w2 = largeur_bouton(dc, l2, 0);
        int bx = x, by = 248;
        bouton(dc, bx, by, w1, 42, l1, BTN_GOLD, g_hot_type == H_HERO_PREN);
        hot_add(H_HERO_PREN, 0, bx, by, w1, 42);
        bouton(dc, bx + w1 + 12, by, w2, 42, l2, BTN_GHOST, g_hot_type == H_HERO_CAT);
        hot_add(H_HERO_CAT, 0, bx + w1 + 12, by, w2, 42);
    }

    /* Cartes de synthèse (elles chevauchent le bas du bandeau) */
    {
        char vt[16], va[16], vp[16], ve[16], vr[16];
        const char *vals[5], *legs[5];
        COLORREF cols[5];
        int sy = 364 - 52;
        int sw = (cw - 4 * 16) / 5;
        snprintf(vt, sizeof vt, "%d", livre_nb());
        snprintf(va, sizeof va, "%d", adherent_nb());
        snprintf(vp, sizeof vp, "%d", pret_actifs());
        snprintf(ve, sizeof ve, "%d", pret_compter_echeances(3));
        snprintf(vr, sizeof vr, "%d", pret_compter_retards());
        vals[0] = vt; vals[1] = va; vals[2] = vp; vals[3] = ve; vals[4] = vr;
        legs[0] = "Titres au catalogue"; legs[1] = "Adhérents inscrits"; legs[2] = "Prêts en cours";
        legs[3] = "Échéances sous 3 jours"; legs[4] = "Prêts en retard";
        cols[0] = C_TX; cols[1] = C_TX; cols[2] = C_TX; cols[3] = C_WARN; cols[4] = C_BAD;
        for (i = 0; i < 5; i++) {
            int sx = x + i * (sw + 16);
            arrondi(dc, sx, sy, sw, 112, 14, C_SF, C_LN, 1);
            texte_xy(dc, F_NUM, cols[i], sx + 20, sy + 16, vals[i]);
            texte_xy(dc, F_SM, C_MU, sx + 20, sy + 68, legs[i]);
        }
        y = sy + 112;
    }

    /* Alertes du jour */
    y += 26;
    texte_xy(dc, F_H2, C_TX, x, y, "Alertes du jour");
    y += 42;
    date_formater_longue(date_du_jour(), buf, sizeof buf);
    texte_xy(dc, F_SM, C_MU, x, y, buf);
    y += 28;
    {
        int n = 0;
        for (i = 0; i < pret_nb(); i++) {
            const Pret *p = pret_get(i);
            int retard, restants;
            char titre[140], nom[100], reste[200];
            const Livre *l;
            if (p->rendu)
                continue;
            retard = pret_retard_jours(p);
            restants = pret_jours_restants(p);
            if (retard <= 0 && !(restants >= 0 && restants <= 3))
                continue;
            l = livre_trouver(p->code_livre);
            snprintf(titre, sizeof titre, "%s", l != NULL ? l->titre : "?");
            adherent_nom_complet(p->numero_adherent, nom, sizeof nom);
            if (retard > 0) {
                snprintf(reste, sizeof reste, " — %s : %d jour(s) de retard", nom, retard);
                alert_box(dc, x, y, cw, "⚠", titre, reste, C_BAD, C_BB);
            } else {
                char d[16];
                date_formater(p->date_retour_prevue, d, sizeof d);
                snprintf(reste, sizeof reste, " — %s : à rendre le %s", nom, d);
                alert_box(dc, x, y, cw, "⏰", titre, reste, C_WARN, C_WB);
            }
            y += 58;
            n++;
        }
        if (n == 0) {
            alert_box(dc, x, y, cw, "✓", "Aucun retard ni échéance proche.", "", C_OK, C_OKB);
            y += 58;
        }
    }

    /* Cartes de présentation */
    y += 28;
    {
        static const char *ic[3] = {"📚", "⏱", "🛡"};
        static const char *ti[3] = {"Catalogue maîtrisé", "Échéances automatiques", "Règles contrôlées"};
        static const char *de[3] = {
            "Codes uniques, exemplaires et disponibilité en temps réel.",
            "Date de retour calculée, retards et rappels à 3 jours.",
            "Maximum de prêts, adhérent en retard, prolongation unique."
        };
        int colw = (cw - 2 * 20) / 3;
        for (i = 0; i < 3; i++) {
            int cx = x + i * (colw + 20);
            arrondi(dc, cx, y, colw, 156, 14, C_SF, C_LN, 1);
            arrondi(dc, cx + 20, y + 20, 44, 44, 11, C_NAVY, CLR_NONE, 0);
            texte_zone(dc, F_ICON, C_GOLD, cx + 20, y + 20, 44, 44, ic[i], DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            texte_xy(dc, F_H3, C_TX, cx + 20, y + 74, ti[i]);
            texte_zone(dc, F_SM, C_MU, cx + 20, y + 100, colw - 40, 46, de[i], DT_LEFT | DT_WORDBREAK);
        }
        y += 156;
    }
    y += 40;
    y = draw_footer(dc, y);
    return y;
}

/* ------------------------------------------------------------------ */
/* Vue Livres                                                          */
/* ------------------------------------------------------------------ */

static void draw_book_card(HDC dc, int x, int y, int w, int h, const Livre *l)
{
    const wchar_t *wtt = wt(l->titre);
    const wchar_t *p;
    int hash = 0;
    int dispo = livre_disponibles(l);
    char txt[200];
    int ch = 190;
    COLORREF haut, bas;

    for (p = wtt; *p != 0; p++)
        hash = (hash * 31 + (int)(*p)) % 360;
    haut = couleur_hsl(hash, 45, 30);
    bas = couleur_hsl(hash, 50, 14);

    arrondi(dc, x, y, w, h, 14, C_SF, C_LN, 1);

    /* Couverture en dégradé, coins arrondis */
    {
        HRGN rgn = CreateRoundRectRgn(x + 1, y + 1 + g_oy, x + w - 1, y + 1 + ch + g_oy, 26, 26);
        int etat = SaveDC(dc);
        ExtSelectClipRgn(dc, rgn, RGN_AND);
        degrade(dc, x + 1, y + 1, w - 2, ch, haut, bas);
        RestoreDC(dc, etat);
        DeleteObject(rgn);
    }
    remplir(dc, x + 1, y + 12, 8, ch - 12, mixer(haut, RGB(0, 0, 0), 75));
    {
        COLORREF bc = mixer(C_CREAM, haut, 35);
        remplir(dc, x + 10, y + 11, w - 20 - 8, 1, bc);
        remplir(dc, x + 10, y + ch - 10, w - 20 - 8, 1, bc);
        remplir(dc, x + 10, y + 11, 1, ch - 21, bc);
        remplir(dc, x + w - 11, y + 11, 1, ch - 21, bc);
    }
    texte_xy(dc, F_XS, mixer(C_CREAM, haut, 82), x + 24, y + 22, l->categorie);
    texte_zone(dc, F_H3, C_CREAM, x + 20, y + 48, w - 40, 84, l->titre, DT_LEFT | DT_WORDBREAK | DT_EDITCONTROL);
    texte_zone(dc, F_XS, mixer(C_CREAM, bas, 82), x + 20, y + ch - 34, w - 40, 18, l->auteur,
               DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    snprintf(txt, sizeof txt, "Code %d · %d", l->code, l->annee);
    texte_xy(dc, F_SM, C_MU, x + 14, y + 203, txt);
    if (dispo > 0)
        snprintf(txt, sizeof txt, "Disponible (%d/%d)", dispo, l->nb_exemplaires);
    else
        snprintf(txt, sizeof txt, "Prêté");
    pastille(dc, x + 14, y + 228, txt, dispo > 0 ? C_OK : C_WARN, dispo > 0 ? C_OKB : C_WB);
    {
        int bw = largeur_bouton(dc, "Supprimer", 1);
        int by = y + h - 14 - 30;
        bouton(dc, x + 14, by, bw, 30, "Supprimer", BTN_LINE, g_hot_type == H_DEL_LIVRE && g_hot_arg == l->code);
        hot_add(H_DEL_LIVRE, l->code, x + 14, by, bw, 30);
    }
}

static int draw_livres(HDC dc)
{
    int x = view_x(), cw = view_width();
    int y = 26, i, col = 0, row = 0, shown = 0;
    int ncols, cardw, cardh = 298;
    char norm[400], ch[400], low_q[128];

    texte_xy(dc, F_H2, C_TX, x, y, "Catalogue des livres");
    y += 42;
    texte_xy(dc, F_SM, C_MU, x, y, "Recherche par code, titre ou auteur.");
    y += 28;
    field_draw(dc, x, y, cw < 460 ? cw : 460, 42, "Rechercher un livre…", f_q, sizeof f_q, 60, 0, 0);
    y += 62;

    ncols = (cw + 20) / 240;
    if (ncols < 2)
        ncols = 2;
    if (ncols > 5)
        ncols = 5;
    cardw = (cw - (ncols - 1) * 20) / ncols;

    ui_normaliser(f_q, low_q, sizeof low_q);
    for (i = 0; i < livre_nb(); i++) {
        const Livre *l = livre_get(i);
        snprintf(ch, sizeof ch, "%d %s %s", l->code, l->titre, l->auteur);
        ui_normaliser(ch, norm, sizeof norm);
        if (low_q[0] != '\0' && strstr(norm, low_q) == NULL)
            continue;
        draw_book_card(dc, x + col * (cardw + 20), y + row * (cardh + 20), cardw, cardh, l);
        col++;
        if (col >= ncols) {
            col = 0;
            row++;
        }
        shown++;
    }
    if (shown == 0) {
        texte_xy(dc, F_TXT, C_MU, x, y, "Aucun résultat.");
        y += 34;
    } else {
        y += row * (cardh + 20) + (col > 0 ? cardh + 20 : 0);
    }

    /* Formulaire d'ajout */
    y += 10;
    texte_xy(dc, F_H2, C_TX, x, y, "Ajouter un livre");
    y += 44;
    {
        static const char *lab[6] = {"Code", "Titre", "Auteur", "Catégorie", "Année", "Exemplaires"};
        char *bufs[6];
        int caps[6] = {16, 110, 70, 40, 8, 8};
        int maxs[6] = {6, 99, 59, 29, 4, 5};
        int nums[6] = {1, 0, 0, 0, 1, 1};
        int pad = 20, gap = 12, btnw = largeur_bouton(dc, "Ajouter", 0);
        int fw = (cw - 2 * pad - btnw - 6 * gap) / 6;
        int cy = y, fx = x + pad, fy = cy + 20;
        bufs[0] = fb_bc; bufs[1] = fb_bt; bufs[2] = fb_ba; bufs[3] = fb_bg; bufs[4] = fb_by; bufs[5] = fb_bn;
        arrondi(dc, x, cy, cw, 106, 14, C_SF, C_LN, 1);
        for (i = 0; i < 6; i++) {
            texte_xy(dc, F_SM, C_MU, fx, fy, lab[i]);
            field_draw(dc, fx, fy + 22, fw, 40, "", bufs[i], caps[i], maxs[i], nums[i], 0);
            fx += fw + gap;
        }
        bouton(dc, fx, fy + 22, btnw, 40, "Ajouter", BTN_GOLD, g_hot_type == H_ADD_LIVRE);
        hot_add(H_ADD_LIVRE, 0, fx, fy + 22, btnw, 40);
        y = cy + 106;
    }
    y += 40;
    y = draw_footer(dc, y);
    return y;
}

/* ------------------------------------------------------------------ */
/* Vue Adhérents                                                       */
/* ------------------------------------------------------------------ */

static int draw_adherents(HDC dc)
{
    int x = view_x(), cw = view_width();
    int y = 26, i, n = 0;
    char low_q[128], norm[400], ch[400], txt[200], date_txt[16];

    texte_xy(dc, F_H2, C_TX, x, y, "Adhérents");
    y += 42;
    texte_xy(dc, F_SM, C_MU, x, y, "Inscription, recherche et historique des prêts.");
    y += 28;
    field_draw(dc, x, y, cw < 460 ? cw : 460, 42, "Rechercher par numéro ou nom…", f_qa, sizeof f_qa, 60, 0, 0);
    y += 62;

    ui_normaliser(f_qa, low_q, sizeof low_q);
    for (i = 0; i < adherent_nb(); i++) {
        const Adherent *a = adherent_get(i);
        snprintf(ch, sizeof ch, "%d %s %s", a->numero, a->nom, a->prenom);
        ui_normaliser(ch, norm, sizeof norm);
        if (low_q[0] != '\0' && strstr(norm, low_q) == NULL)
            continue;
        n++;
    }

    /* Tableau des adhérents */
    {
        int c_num = 46, c_tel = 130, c_ins = 105, c_nb = 115;
        int bw1 = largeur_bouton(dc, "Historique", 1);
        int bw2 = largeur_bouton(dc, "Supprimer", 1);
        int c_act = bw1 + bw2 + 22;
        int c_nom = cw - c_num - c_tel - c_ins - c_nb - c_act;
        int hdrh = 40, rowh = 48;
        int total = hdrh + (n > 0 ? n : 1) * rowh + 6;
        int k = 0;
        arrondi(dc, x, y, cw, total, 14, C_SF, C_LN, 1);
        texte_xy(dc, F_XS, C_MU, x + 14, y + 14, "N°");
        texte_xy(dc, F_XS, C_MU, x + 14 + c_num, y + 14, "Nom");
        texte_xy(dc, F_XS, C_MU, x + 14 + c_num + c_nom, y + 14, "Téléphone");
        texte_xy(dc, F_XS, C_MU, x + 14 + c_num + c_nom + c_tel, y + 14, "Inscription");
        texte_xy(dc, F_XS, C_MU, x + 14 + c_num + c_nom + c_tel + c_ins, y + 14, "Prêts en cours");
        for (i = 0; i < adherent_nb(); i++) {
            const Adherent *a = adherent_get(i);
            int ry;
            snprintf(ch, sizeof ch, "%d %s %s", a->numero, a->nom, a->prenom);
            ui_normaliser(ch, norm, sizeof norm);
            if (low_q[0] != '\0' && strstr(norm, low_q) == NULL)
                continue;
            ry = y + hdrh + k * rowh;
            remplir(dc, x + 14, ry + rowh - 1, cw - 28, 1, C_LN);
            snprintf(txt, sizeof txt, "%d", a->numero);
            texte_zone(dc, F_TXT, C_TX, x + 14, ry, c_num, rowh, txt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            snprintf(txt, sizeof txt, "%s %s", a->prenom, a->nom);
            texte_zone(dc, F_TXT, C_TX, x + 14 + c_num, ry, c_nom - 8, rowh, txt,
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            texte_zone(dc, F_TXT, C_TX, x + 14 + c_num + c_nom, ry, c_tel - 8, rowh, a->telephone,
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            date_formater(a->date_inscription, date_txt, sizeof date_txt);
            texte_zone(dc, F_TXT, C_TX, x + 14 + c_num + c_nom + c_tel, ry, c_ins - 8, rowh, date_txt,
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            snprintf(txt, sizeof txt, "%d", pret_actifs_adherent(a->numero));
            texte_zone(dc, F_TXT, C_TX, x + 14 + c_num + c_nom + c_tel + c_ins, ry, c_nb - 8, rowh, txt,
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            {
                int bx = x + cw - 14 - bw1 - 8 - bw2;
                int by = ry + (rowh - 30) / 2;
                bouton(dc, bx, by, bw1, 30, "Historique", BTN_LINE,
                       g_hot_type == H_HIST && g_hot_arg == a->numero);
                hot_add(H_HIST, a->numero, bx, by, bw1, 30);
                bouton(dc, bx + bw1 + 8, by, bw2, 30, "Supprimer", BTN_RED,
                       g_hot_type == H_DEL_ADH && g_hot_arg == a->numero);
                hot_add(H_DEL_ADH, a->numero, bx + bw1 + 8, by, bw2, 30);
            }
            k++;
        }
        if (n == 0)
            texte_zone(dc, F_TXT, C_MU, x + 14, y + hdrh, cw - 28, rowh, "Aucun adhérent.",
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        y += total + 26;
    }

    /* Historique d'un adhérent */
    if (g_hist_num > 0) {
        const Adherent *a = adherent_trouver(g_hist_num);
        if (a != NULL) {
            int nprets = 0, hdrh = 40, rowh = 46, total;
            int c_pret = 105, c_ret = 120, c_stat = 200;
            int c_livre = cw - c_pret - c_ret - c_stat - 28;
            char titre[140];
            snprintf(titre, sizeof titre, "Historique — %s %s", a->prenom, a->nom);
            texte_xy(dc, F_H2, C_TX, x, y, titre);
            y += 44;
            for (i = 0; i < pret_nb(); i++) {
                const Pret *p = pret_get(i);
                if (p->numero_adherent == g_hist_num)
                    nprets++;
            }
            total = hdrh + (nprets > 0 ? nprets : 1) * rowh + 6;
            arrondi(dc, x, y, cw, total, 14, C_SF, C_LN, 1);
            texte_xy(dc, F_XS, C_MU, x + 14, y + 14, "Livre");
            texte_xy(dc, F_XS, C_MU, x + 14 + c_livre, y + 14, "Prêt");
            texte_xy(dc, F_XS, C_MU, x + 14 + c_livre + c_pret, y + 14, "Retour prévu");
            texte_xy(dc, F_XS, C_MU, x + 14 + c_livre + c_pret + c_ret, y + 14, "Statut");
            {
                int k = 0;
                for (i = 0; i < pret_nb(); i++) {
                    const Pret *p = pret_get(i);
                    const Livre *l;
                    int ry, cx;
                    if (p->numero_adherent != g_hist_num)
                        continue;
                    ry = y + hdrh + k * rowh;
                    l = livre_trouver(p->code_livre);
                    remplir(dc, x + 14, ry + rowh - 1, cw - 28, 1, C_LN);
                    texte_zone(dc, F_TXT, C_TX, x + 14, ry, c_livre - 8, rowh, l != NULL ? l->titre : "?",
                               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    date_formater(p->date_pret, date_txt, sizeof date_txt);
                    texte_zone(dc, F_TXT, C_TX, x + 14 + c_livre, ry, c_pret, rowh, date_txt,
                               DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    date_formater(p->date_retour_prevue, date_txt, sizeof date_txt);
                    texte_zone(dc, F_TXT, C_TX, x + 14 + c_livre + c_pret, ry, c_ret, rowh, date_txt,
                               DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    cx = x + 14 + c_livre + c_pret + c_ret;
                    if (p->rendu) {
                        date_formater(p->date_retour_reelle, date_txt, sizeof date_txt);
                        snprintf(txt, sizeof txt, "Rendu le %s", date_txt);
                        texte_zone(dc, F_TXT, C_TX, cx, ry, c_stat, rowh, txt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    } else {
                        int retard = pret_retard_jours(p);
                        int restants = pret_jours_restants(p);
                        if (retard > 0) {
                            snprintf(txt, sizeof txt, "%d j de retard", retard);
                            pastille(dc, cx, ry + (rowh - 24) / 2, txt, C_BAD, C_BB);
                        } else if (restants <= 3) {
                            if (restants == 0)
                                snprintf(txt, sizeof txt, "Aujourd'hui");
                            else
                                snprintf(txt, sizeof txt, "%d j restants", restants);
                            pastille(dc, cx, ry + (rowh - 24) / 2, txt, C_WARN, C_WB);
                        } else {
                            snprintf(txt, sizeof txt, "%d j restants", restants);
                            pastille(dc, cx, ry + (rowh - 24) / 2, txt, C_OK, C_OKB);
                        }
                    }
                    k++;
                }
                if (nprets == 0)
                    texte_zone(dc, F_TXT, C_MU, x + 14, y + hdrh, cw - 28, rowh, "Aucun prêt.",
                               DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }
            y += total + 26;
        } else {
            g_hist_num = 0;
        }
    }

    /* Formulaire d'ajout */
    texte_xy(dc, F_H2, C_TX, x, y, "Ajouter un adhérent");
    y += 44;
    {
        static const char *lab[4] = {"Numéro", "Nom", "Prénom", "Téléphone"};
        char *bufs[4];
        int caps[4] = {12, 50, 50, 20};
        int maxs[4] = {6, 39, 39, 15};
        int nums[4] = {1, 0, 0, 0};
        int pad = 20, gap = 12, btnw = largeur_bouton(dc, "Ajouter", 0);
        int fw = (cw - 2 * pad - btnw - 4 * gap) / 4;
        int cy = y, fx = x + pad, fy = cy + 20;
        bufs[0] = fb_mn; bufs[1] = fb_mnom; bufs[2] = fb_mpre; bufs[3] = fb_mtel;
        arrondi(dc, x, cy, cw, 106, 14, C_SF, C_LN, 1);
        for (i = 0; i < 4; i++) {
            texte_xy(dc, F_SM, C_MU, fx, fy, lab[i]);
            field_draw(dc, fx, fy + 22, fw, 40, "", bufs[i], caps[i], maxs[i], nums[i], 0);
            fx += fw + gap;
        }
        bouton(dc, fx, fy + 22, btnw, 40, "Ajouter", BTN_GOLD, g_hot_type == H_ADD_ADH);
        hot_add(H_ADD_ADH, 0, fx, fy + 22, btnw, 40);
        y = cy + 106;
    }
    y += 40;
    y = draw_footer(dc, y);
    return y;
}

/* ------------------------------------------------------------------ */
/* Vue Prêts                                                           */
/* ------------------------------------------------------------------ */

static void draw_combo(HDC dc, int x, int y, int w, int h, const char *txt, int survol)
{
    arrondi(dc, x, y, w, h, 9, C_SF, survol ? C_GOLD : C_LN, survol ? 2 : 1);
    texte_zone(dc, F_TXT, C_TX, x + 12, y, w - 40, h, txt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    texte_zone(dc, F_TXT, C_MU, x + w - 30, y, 22, h, "▾", DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static int draw_prets(HDC dc)
{
    int x = view_x(), cw = view_width();
    int y = 26, i;
    char txt[300], nom[100], date_txt[16];

    texte_xy(dc, F_H2, C_TX, x, y, "Prêts et retours");
    y += 42;
    texte_xy(dc, F_SM, C_MU, x, y, "Nouveau prêt, retour, prolongation et suivi des échéances.");
    y += 28;

    /* Formulaire de prêt */
    {
        int pad = 20, gap = 12, cwid = 300, btnw = largeur_bouton(dc, "Enregistrer le prêt", 0);
        int cy = y, fy = cy + 20, cbx, cby;
        const Livre *l = livre_trouver(g_livre_choisi);
        arrondi(dc, x, cy, cw, 106, 14, C_SF, C_LN, 1);
        if (l != NULL)
            snprintf(txt, sizeof txt, "%s (%d dispo)", l->titre, livre_disponibles(l));
        else
            snprintf(txt, sizeof txt, "—");
        texte_xy(dc, F_SM, C_MU, x + pad, fy, "Livre");
        cbx = x + pad;
        cby = fy + 22;
        draw_combo(dc, cbx, cby, cwid, 40, txt, g_hot_type == H_COMBO_LIVRE);
        hot_add(H_COMBO_LIVRE, 0, cbx, cby, cwid, 40);
        g_combo_rect[0].left = cbx;
        g_combo_rect[0].top = cby + g_oy;
        g_combo_rect[0].right = cbx + cwid;
        g_combo_rect[0].bottom = cby + 40 + g_oy;

        adherent_nom_complet(g_adh_choisi, nom, sizeof nom);
        texte_xy(dc, F_SM, C_MU, cbx + cwid + gap, fy, "Adhérent");
        draw_combo(dc, cbx + cwid + gap, cby, cwid, 40, g_adh_choisi > 0 ? nom : "—", g_hot_type == H_COMBO_ADH);
        hot_add(H_COMBO_ADH, 0, cbx + cwid + gap, cby, cwid, 40);
        g_combo_rect[1].left = cbx + cwid + gap;
        g_combo_rect[1].top = cby + g_oy;
        g_combo_rect[1].right = cbx + 2 * cwid + gap;
        g_combo_rect[1].bottom = cby + 40 + g_oy;

        {
            int bx = cbx + 2 * cwid + 2 * gap;
            bouton(dc, bx, cby, btnw, 40, "Enregistrer le prêt", BTN_GOLD, g_hot_type == H_LEND);
            hot_add(H_LEND, 0, bx, cby, btnw, 40);
        }
        y = cy + 106;
    }

    /* Prêts en cours */
    y += 18;
    texte_xy(dc, F_H2, C_TX, x, y, "Prêts en cours");
    y += 44;
    {
        int bw1 = largeur_bouton(dc, "Rendre", 1);
        int bw2 = largeur_bouton(dc, "Prolonger", 1);
        int c_act = bw1 + bw2 + 22;
        int c_adh = 150, c_pret = 95, c_ret = 165, c_etat = 130, c_am = 85;
        int c_livre = cw - c_act - c_adh - c_pret - c_ret - c_etat - c_am - 28;
        int hdrh = 40, rowh = 48, n = pret_actifs(), total, k = 0;
        if (c_livre < 120)
            c_livre = 120;
        total = hdrh + (n > 0 ? n : 1) * rowh + 6;
        arrondi(dc, x, y, cw, total, 14, C_SF, C_LN, 1);
        {
            int cx = x + 14;
            texte_xy(dc, F_XS, C_MU, cx, y + 14, "Livre"); cx += c_livre;
            texte_xy(dc, F_XS, C_MU, cx, y + 14, "Adhérent"); cx += c_adh;
            texte_xy(dc, F_XS, C_MU, cx, y + 14, "Prêt"); cx += c_pret;
            texte_xy(dc, F_XS, C_MU, cx, y + 14, "Retour prévu"); cx += c_ret;
            texte_xy(dc, F_XS, C_MU, cx, y + 14, "État"); cx += c_etat;
            texte_xy(dc, F_XS, C_MU, cx, y + 14, "Amende");
        }
        for (i = 0; i < pret_nb(); i++) {
            const Pret *p = pret_get(i);
            const Livre *l;
            int ry, cx, retard, restants;
            if (p->rendu)
                continue;
            ry = y + hdrh + k * rowh;
            l = livre_trouver(p->code_livre);
            adherent_nom_complet(p->numero_adherent, nom, sizeof nom);
            remplir(dc, x + 14, ry + rowh - 1, cw - 28, 1, C_LN);
            cx = x + 14;
            texte_zone(dc, F_TXT, C_TX, cx, ry, c_livre - 8, rowh, l != NULL ? l->titre : "?",
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            cx += c_livre;
            texte_zone(dc, F_TXT, C_TX, cx, ry, c_adh - 8, rowh, nom, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            cx += c_adh;
            date_formater(p->date_pret, date_txt, sizeof date_txt);
            texte_zone(dc, F_TXT, C_TX, cx, ry, c_pret - 6, rowh, date_txt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            cx += c_pret;
            date_formater(p->date_retour_prevue, date_txt, sizeof date_txt);
            if (p->prolonge)
                snprintf(txt, sizeof txt, "%s (prolongé)", date_txt);
            else
                snprintf(txt, sizeof txt, "%s", date_txt);
            texte_zone(dc, F_TXT, C_TX, cx, ry, c_ret - 8, rowh, txt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            cx += c_ret;
            retard = pret_retard_jours(p);
            restants = pret_jours_restants(p);
            if (retard > 0) {
                snprintf(txt, sizeof txt, "%d j de retard", retard);
                pastille(dc, cx, ry + (rowh - 24) / 2, txt, C_BAD, C_BB);
            } else if (restants <= 3) {
                if (restants == 0)
                    snprintf(txt, sizeof txt, "Aujourd'hui");
                else
                    snprintf(txt, sizeof txt, "%d j restants", restants);
                pastille(dc, cx, ry + (rowh - 24) / 2, txt, C_WARN, C_WB);
            } else {
                snprintf(txt, sizeof txt, "%d j restants", restants);
                pastille(dc, cx, ry + (rowh - 24) / 2, txt, C_OK, C_OKB);
            }
            cx += c_etat;
            if (retard > 0) {
                ui_formater_euros(pret_amende(p), txt, sizeof txt);
                texte_zone(dc, F_TXT, C_TX, cx, ry, c_am, rowh, txt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            } else {
                texte_zone(dc, F_TXT, C_MU, cx, ry, c_am, rowh, "—", DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }
            {
                int bx = x + cw - 14 - bw1 - 8 - bw2;
                int by = ry + (rowh - 30) / 2;
                bouton(dc, bx, by, bw1, 30, "Rendre", BTN_GOLD,
                       g_hot_type == H_RENDRE && g_hot_arg == p->id_pret);
                hot_add(H_RENDRE, p->id_pret, bx, by, bw1, 30);
                bouton(dc, bx + bw1 + 8, by, bw2, 30, "Prolonger", BTN_LINE,
                       g_hot_type == H_PROLONGER && g_hot_arg == p->id_pret);
                hot_add(H_PROLONGER, p->id_pret, bx + bw1 + 8, by, bw2, 30);
            }
            k++;
        }
        if (n == 0)
            texte_zone(dc, F_TXT, C_MU, x + 14, y + hdrh, cw - 28, rowh, "Aucun prêt en cours.",
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        y += total + 26;
    }

    /* Prêts terminés */
    texte_xy(dc, F_H2, C_TX, x, y, "Prêts terminés");
    y += 44;
    {
        int c_adh = 180, c_pret = 115, c_ret = 115;
        int c_livre = cw - c_adh - c_pret - c_ret - 28;
        int hdrh = 40, rowh = 44, n = 0, total, k = 0;
        for (i = 0; i < pret_nb(); i++) {
            if (pret_get(i)->rendu)
                n++;
        }
        total = hdrh + (n > 0 ? n : 1) * rowh + 6;
        arrondi(dc, x, y, cw, total, 14, C_SF, C_LN, 1);
        {
            int cx = x + 14;
            texte_xy(dc, F_XS, C_MU, cx, y + 14, "Livre"); cx += c_livre;
            texte_xy(dc, F_XS, C_MU, cx, y + 14, "Adhérent"); cx += c_adh;
            texte_xy(dc, F_XS, C_MU, cx, y + 14, "Prêt"); cx += c_pret;
            texte_xy(dc, F_XS, C_MU, cx, y + 14, "Rendu le");
        }
        for (i = 0; i < pret_nb(); i++) {
            const Pret *p = pret_get(i);
            const Livre *l;
            int ry, cx;
            if (!p->rendu)
                continue;
            ry = y + hdrh + k * rowh;
            l = livre_trouver(p->code_livre);
            adherent_nom_complet(p->numero_adherent, nom, sizeof nom);
            remplir(dc, x + 14, ry + rowh - 1, cw - 28, 1, C_LN);
            cx = x + 14;
            texte_zone(dc, F_TXT, C_TX, cx, ry, c_livre - 8, rowh, l != NULL ? l->titre : "?",
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            cx += c_livre;
            texte_zone(dc, F_TXT, C_TX, cx, ry, c_adh - 8, rowh, nom, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            cx += c_adh;
            date_formater(p->date_pret, date_txt, sizeof date_txt);
            texte_zone(dc, F_TXT, C_TX, cx, ry, c_pret, rowh, date_txt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            cx += c_pret;
            date_formater(p->date_retour_reelle, date_txt, sizeof date_txt);
            texte_zone(dc, F_TXT, C_TX, cx, ry, c_ret, rowh, date_txt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            k++;
        }
        if (n == 0)
            texte_zone(dc, F_TXT, C_MU, x + 14, y + hdrh, cw - 28, rowh, "Aucun.",
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        y += total;
    }
    y += 40;
    y = draw_footer(dc, y);
    return y;
}

/* ------------------------------------------------------------------ */
/* Vue Paramètres                                                      */
/* ------------------------------------------------------------------ */

static int draw_params(HDC dc)
{
    int x = view_x(), cw = view_width();
    int y = 26, i;
    static const char *lab[4] = {"Durée de prêt (jours)", "Prêts max par adhérent", "Prolongation (jours)",
                                 "Amende par jour de retard (€)"};
    char *bufs[4];
    int caps[4] = {10, 10, 10, 12};
    int maxs[4] = {3, 2, 3, 5};
    int nums[4] = {1, 1, 1, 1};
    int dec[4] = {0, 0, 0, 1};
    int pad = 20, gap = 12, btnw = largeur_bouton(dc, "Enregistrer", 0);
    int fw = (cw - 2 * pad - btnw - 4 * gap) / 4;
    int cy, fx, fy;

    texte_xy(dc, F_H2, C_TX, x, y, "Paramètres");
    y += 42;
    texte_xy(dc, F_SM, C_MU, x, y, "Règles appliquées à tous les prêts.");
    y += 28;

    bufs[0] = fb_s1; bufs[1] = fb_s2; bufs[2] = fb_s3; bufs[3] = fb_s4;
    cy = y;
    fx = x + pad;
    fy = cy + 20;
    arrondi(dc, x, cy, cw, 152, 14, C_SF, C_LN, 1);
    for (i = 0; i < 4; i++) {
        texte_xy(dc, F_SM, C_MU, fx, fy, lab[i]);
        field_draw(dc, fx, fy + 22, fw, 40, "", bufs[i], caps[i], maxs[i], nums[i], dec[i]);
        fx += fw + gap;
    }
    bouton(dc, fx, fy + 22, btnw, 40, "Enregistrer", BTN_GOLD, g_hot_type == H_SAVE_PARAMS);
    hot_add(H_SAVE_PARAMS, 0, fx, fy + 22, btnw, 40);
    {
        const char *lr = "Réinitialiser les données d'exemple";
        int wr = largeur_bouton(dc, lr, 1);
        bouton(dc, x + pad, fy + 22 + 40 + 16, wr, 32, lr, BTN_RED, g_hot_type == H_RESET);
        hot_add(H_RESET, 0, x + pad, fy + 22 + 40 + 16, wr, 32);
    }
    y = cy + 152 + 40;
    y = draw_footer(dc, y);
    return y;
}

/* ------------------------------------------------------------------ */
/* Superpositions : liste déroulante, confirmation, notification       */
/* ------------------------------------------------------------------ */

static void draw_liste_combo(HDC dc)
{
    int which = (g_overlay == OV_COMBO_LIVRE) ? 0 : 1;
    RECT cr = g_combo_rect[which];
    int n = which == 0 ? livre_nb() : adherent_nb();
    int itemh = 40, ww = 520, hh, lx, ly, i, shown = n < 12 ? n : 12;
    char txt[300], nom[120];

    if (shown == 0)
        shown = 1;
    hh = shown * itemh + 12;
    lx = cr.left;
    if (lx + ww > g_W - 10)
        lx = g_W - 10 - ww;
    if (lx < 10)
        lx = 10;
    ly = cr.bottom + 4;
    if (ly + hh > g_H - 8)
        ly = cr.top - 4 - hh;
    if (ly < HEADER_H + 4)
        ly = HEADER_H + 4;

    arrondi(dc, lx, ly, ww, hh, 12, C_SF, C_GOLD, 1);
    for (i = 0; i < shown; i++) {
        int iy = ly + 6 + i * itemh;
        int survol = (g_hot_type == H_COMBO_ITEM && g_hot_arg == i);
        int sel;
        if (which == 0) {
            const Livre *l = livre_get(i);
            snprintf(txt, sizeof txt, "%s (%d dispo)", l->titre, livre_disponibles(l));
            sel = (l->code == g_livre_choisi);
        } else {
            const Adherent *a = adherent_get(i);
            snprintf(nom, sizeof nom, "%s %s", a->prenom, a->nom);
            snprintf(txt, sizeof txt, "%s (n° %d)", nom, a->numero);
            sel = (a->numero == g_adh_choisi);
        }
        if (survol || sel)
            arrondi(dc, lx + 6, iy, ww - 12, itemh - 4, 8, C_NAVY2, CLR_NONE, 0);
        texte_zone(dc, F_TXT, sel ? C_GOLD : C_TX, lx + 18, iy, ww - 36, itemh - 4, txt,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        hot_add(H_COMBO_ITEM, i, lx + 6, iy, ww - 12, itemh - 4);
    }
    if (n == 0)
        texte_zone(dc, F_TXT, C_MU, lx + 18, ly + 6, ww - 36, itemh, "Aucun élément.",
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

static void draw_confirm(HDC dc)
{
    int ww = 430, hh = 172;
    int x = (g_W - ww) / 2, y = (g_H - hh) / 2;
    int bw = 96;
    HDC mdc = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, g_W, g_H);
    HGDIOBJ ob = SelectObject(mdc, bmp);
    RECT r;
    HBRUSH b = CreateSolidBrush(RGB(0, 0, 0));
    BLENDFUNCTION bf;
    r.left = 0; r.top = 0; r.right = g_W; r.bottom = g_H;
    FillRect(mdc, &r, b);
    DeleteObject(b);
    bf.BlendOp = AC_SRC_OVER;
    bf.BlendFlags = 0;
    bf.SourceConstantAlpha = 105;
    bf.AlphaFormat = 0;
    AlphaBlend(dc, 0, 0, g_W, g_H, mdc, 0, 0, g_W, g_H, bf);
    SelectObject(mdc, ob);
    DeleteObject(bmp);
    DeleteDC(mdc);

    arrondi(dc, x, y, ww, hh, 14, C_SF, C_LN, 1);
    texte_zone(dc, F_TXB, C_TX, x + 24, y + 26, ww - 48, 56, g_confirm_txt, DT_CENTER | DT_WORDBREAK);
    bouton(dc, x + ww - 24 - bw - 10 - bw, y + hh - 30 - 38, bw, 38, "Oui", BTN_GOLD, g_hot_type == H_CONFIRM_OUI);
    hot_add(H_CONFIRM_OUI, 0, x + ww - 24 - bw - 10 - bw, y + hh - 30 - 38, bw, 38);
    bouton(dc, x + ww - 24 - bw, y + hh - 30 - 38, bw, 38, "Non", BTN_LINE, g_hot_type == H_CONFIRM_NON);
    hot_add(H_CONFIRM_NON, 0, x + ww - 24 - bw, y + hh - 30 - 38, bw, 38);
}

static void draw_toast(HDC dc)
{
    int tw, ww, h = 46, x, y;
    if (g_toast[0] == '\0' || (long)(g_toast_fin - GetTickCount()) <= 0)
        return;
    tw = largeur_texte(dc, F_TXT, g_toast);
    ww = tw + 48;
    if (ww > g_W - 40)
        ww = g_W - 40;
    x = (g_W - ww) / 2;
    y = g_H - 24 - h;
    arrondi(dc, x, y, ww, h, 10, C_NAVY, RGB(0x33, 0x44, 0x66), 1);
    remplir(dc, x + 1, y + 8, 4, h - 16, C_GOLD);
    texte_zone(dc, F_TXT, RGB(255, 255, 255), x + 20, y, ww - 36, h, g_toast,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

/* ------------------------------------------------------------------ */
/* Peinture                                                            */
/* ------------------------------------------------------------------ */

static int draw_view(HDC dc)
{
    fields_begin();
    switch (g_view) {
    case 1: return draw_livres(dc);
    case 2: return draw_adherents(dc);
    case 3: return draw_prets(dc);
    case 4: return draw_params(dc);
    default: return draw_accueil(dc);
    }
}

static void peindre(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC ecran = BeginPaint(hwnd, &ps);
    RECT rc;
    HDC dc;
    HBITMAP bmp;
    HGDIOBJ ob;
    int etat, vh, maxs, i;

    GetClientRect(hwnd, &rc);
    g_W = rc.right;
    g_H = rc.bottom;
    if (g_W < 100)
        g_W = 100;
    if (g_H < 100)
        g_H = 100;

    dc = CreateCompatibleDC(ecran);
    bmp = CreateCompatibleBitmap(ecran, g_W, g_H);
    ob = SelectObject(dc, bmp);
    remplir(dc, 0, 0, g_W, g_H, C_BG);
    g_nhots = 0;

    /* Contenu défilant, découpé sous l'en-tête */
    g_clip_content = 1;
    g_oy = HEADER_H - g_scroll[g_view];
    etat = SaveDC(dc);
    IntersectClipRect(dc, 0, HEADER_H, g_W, g_H);
    SetViewportOrgEx(dc, 0, g_oy, NULL);
    g_content_h[g_view] = draw_view(dc);
    RestoreDC(dc, etat);
    g_clip_content = 0;
    g_oy = 0;

    /* En-tête */
    draw_header(dc);

    /* Barre de défilement simplifiée */
    vh = g_H - HEADER_H;
    maxs = g_content_h[g_view] - vh;
    if (maxs > 0) {
        int piste = vh - 8;
        int pouce = piste * vh / g_content_h[g_view];
        int py = HEADER_H + 4 + (piste - pouce) * g_scroll[g_view] / maxs;
        arrondi(dc, g_W - 9, HEADER_H + 4, 5, piste, 4, RGB(0x1c, 0x26, 0x3c), CLR_NONE, 0);
        arrondi(dc, g_W - 9, py, 5, pouce, 4, RGB(0x3a, 0x4a, 0x6e), CLR_NONE, 0);
    }

    /* Superpositions */
    if (g_overlay == OV_CONFIRM)
        draw_confirm(dc);
    else if (g_overlay == OV_COMBO_LIVRE || g_overlay == OV_COMBO_ADH)
        draw_liste_combo(dc);
    draw_toast(dc);

    /* Ajustement du défilement */
    vh = g_H - HEADER_H;
    maxs = g_content_h[g_view] - vh;
    if (maxs < 0)
        maxs = 0;
    for (i = 0; i < 5; i++) {
        if (g_scroll[i] > maxs && i == g_view)
            g_scroll[i] = maxs;
    }

    BitBlt(ecran, 0, 0, g_W, g_H, dc, 0, 0, SRCCOPY);
    SelectObject(dc, ob);
    DeleteObject(bmp);
    DeleteDC(dc);
    EndPaint(hwnd, &ps);
}

/* ------------------------------------------------------------------ */
/* Interactions                                                        */
/* ------------------------------------------------------------------ */

static void changer_vue(int v)
{
    g_view = v;
    g_focus = -1;
    g_scroll[v] = 0;
    g_overlay = OV_NONE;
    g_hot_type = 0;
    g_hot_arg = 0;
}

static void clic_gauche(int mx, int my)
{
    Hot *h = hot_find(mx, my);
    if (g_overlay == OV_CONFIRM) {
        if (h != NULL && h->type == H_CONFIRM_OUI) {
            g_overlay = OV_NONE;
            confirmer_oui();
        } else if (h != NULL && h->type == H_CONFIRM_NON) {
            g_overlay = OV_NONE;
        }
        return;
    }
    if (g_overlay == OV_COMBO_LIVRE || g_overlay == OV_COMBO_ADH) {
        if (h != NULL && h->type == H_COMBO_ITEM) {
            if (g_overlay == OV_COMBO_LIVRE) {
                if (h->arg >= 0 && h->arg < livre_nb())
                    g_livre_choisi = livre_get(h->arg)->code;
            } else {
                if (h->arg >= 0 && h->arg < adherent_nb())
                    g_adh_choisi = adherent_get(h->arg)->numero;
            }
        }
        g_overlay = OV_NONE;
        return;
    }
    if (h == NULL) {
        g_focus = -1;
        return;
    }
    switch (h->type) {
    case H_FIELD:
        g_focus = h->arg;
        break;
    case H_TAB:
        changer_vue(h->arg);
        break;
    case H_HERO_PREN:
        changer_vue(3);
        break;
    case H_HERO_CAT:
        changer_vue(1);
        break;
    case H_DEL_LIVRE:
        if (pret_actifs_livre(h->arg) > 0)
            toast("Suppression interdite : livre actuellement prêté.");
        else
            ouvrir_confirm("Supprimer ce livre ?", CA_DEL_LIVRE, h->arg);
        break;
    case H_ADD_LIVRE:
        action_add_livre();
        break;
    case H_COMBO_LIVRE:
        g_overlay = OV_COMBO_LIVRE;
        break;
    case H_COMBO_ADH:
        g_overlay = OV_COMBO_ADH;
        break;
    case H_LEND:
        action_lend();
        break;
    case H_RENDRE:
        action_rendre(h->arg);
        break;
    case H_PROLONGER:
        action_prolonger(h->arg);
        break;
    case H_HIST:
        g_hist_num = h->arg;
        break;
    case H_DEL_ADH:
        if (pret_actifs_adherent(h->arg) > 0)
            toast("Suppression interdite : prêt en cours.");
        else
            ouvrir_confirm("Supprimer cet adhérent ?", CA_DEL_ADH, h->arg);
        break;
    case H_ADD_ADH:
        action_add_adherent();
        break;
    case H_SAVE_PARAMS:
        action_save_params();
        break;
    case H_RESET:
        ouvrir_confirm("Remplacer toutes les données par les données d'exemple ?", CA_RESET, 0);
        break;
    default:
        break;
    }
}

static void touche_champ(int wc)
{
    if (g_overlay != OV_NONE) {
        if (wc == 27)
            g_overlay = OV_NONE;
        return;
    }
    if (wc == '\b') {
        field_backspace();
    } else if (wc == '\t') {
        if (g_nfields > 0)
            g_focus = (g_focus < 0) ? 0 : (g_focus + 1) % g_nfields;
    } else if (wc == '\r' || wc == '\n') {
        if (g_focus >= 0) {
            switch (g_view) {
            case 1: action_add_livre(); break;
            case 2: action_add_adherent(); break;
            case 3: action_lend(); break;
            case 4: action_save_params(); break;
            default: break;
            }
        }
    } else if (wc == 27) {
        g_focus = -1;
    } else if (wc >= 32) {
        field_append(wc);
    }
}

/* ------------------------------------------------------------------ */
/* Fenêtre                                                             */
/* ------------------------------------------------------------------ */

static LRESULT CALLBACK fenetre_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_PAINT:
        peindre(hwnd);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mmi = (MINMAXINFO *)lp;
        mmi->ptMinTrackSize.x = 1000;
        mmi->ptMinTrackSize.y = 700;
        return 0;
    }
    case WM_MOUSEMOVE: {
        int mx = (int)(short)LOWORD(lp), my = (int)(short)HIWORD(lp);
        Hot *h = hot_find(mx, my);
        int t = h != NULL ? h->type : 0;
        int a = h != NULL ? h->arg : 0;
        if (t != g_hot_type || a != g_hot_arg) {
            g_hot_type = t;
            g_hot_arg = a;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        SetCursor(LoadCursor(NULL, h != NULL ? IDC_HAND : IDC_ARROW));
        return 0;
    }
    case WM_LBUTTONDOWN: {
        int mx = (int)(short)LOWORD(lp), my = (int)(short)HIWORD(lp);
        clic_gauche(mx, my);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    case WM_MOUSEWHEEL: {
        int delta = (int)(short)HIWORD(wp);
        int pas = (delta / 120) * 60;
        int vh = g_H - HEADER_H;
        int maxs = g_content_h[g_view] - vh;
        if (maxs < 0)
            maxs = 0;
        g_scroll[g_view] -= pas;
        if (g_scroll[g_view] < 0)
            g_scroll[g_view] = 0;
        if (g_scroll[g_view] > maxs)
            g_scroll[g_view] = maxs;
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    case WM_CHAR:
        touche_champ((int)wp);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_TIMER: {
        int actif = 0;
        if (g_toast[0] != '\0' && (long)(g_toast_fin - GetTickCount()) <= 0)
            g_toast[0] = '\0';
        if (g_toast[0] != '\0' || g_focus >= 0)
            actif = 1;
        if (actif)
            InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) {
            if (g_overlay != OV_NONE)
                g_overlay = OV_NONE;
            else
                g_focus = -1;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_DESTROY:
        fichier_sauvegarder_tout();
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static void initialiser_donnees(void)
{
    int etat;
    livre_init();
    adherent_init();
    pret_init();
    config_defaut();
    etat = fichier_charger_tout();
    if (etat == 0) {
        fichier_charger_exemple();
        fichier_sauvegarder_tout();
    } else if (etat < 0) {
        livre_vider();
        adherent_vider();
        pret_vider();
        fichier_charger_exemple();
        fichier_sauvegarder_tout();
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSEXW wc;
    RECT r;
    DWORD style = WS_OVERLAPPEDWINDOW;
    MSG msg;
    int argc = __argc, i;

    (void)hPrevInstance;
    if (lpCmdLine != NULL && strstr(lpCmdLine, "--version") != NULL)
        return 0;

    initialiser_donnees();
    remplir_champs_parametres();
    init_selections();

    /* Option --vue accueil|livres|adherents|prets|params */
    for (i = 1; i + 1 < argc; i++) {
        if (strcmp(__argv[i], "--vue") == 0) {
            const char *v = __argv[i + 1];
            if (strcmp(v, "livres") == 0) g_view = 1;
            else if (strcmp(v, "adherents") == 0) g_view = 2;
            else if (strcmp(v, "prets") == 0) g_view = 3;
            else if (strcmp(v, "params") == 0) g_view = 4;
            else g_view = 0;
        }
    }

    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = fenetre_proc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"BibliothequeMunicipaleGUI";
    if (!RegisterClassExW(&wc))
        return 1;

    creer_polices();

    r.left = 0;
    r.top = 0;
    r.right = 1300;
    r.bottom = 920;
    AdjustWindowRect(&r, style, FALSE);
    g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"Bibliothèque Municipale — Gestion des prêts",
                             style | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left,
                             r.bottom - r.top, NULL, NULL, hInstance, NULL);
    if (g_hwnd == NULL)
        return 1;

    SetTimer(g_hwnd, 1, 200, NULL);
    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    livre_liberer();
    adherent_liberer();
    pret_liberer();
    return 0;
}
