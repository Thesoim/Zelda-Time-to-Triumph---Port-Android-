#include "Arabic.h"
#include "../assets/arabic_data.h"
#include "../native/platform/platform.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

namespace Arabic {
using namespace arabic_data;

static std::map<std::string, std::string> sDict;
static FILE* sDump = 0;

bool enabled() { return z3t::isArabic() && !sDict.empty(); }

static std::string normalize(const std::string& s, std::string& digits) {
    std::string out; digits.clear();
    for (size_t i = 0; i < s.size();) {
        if (s[i] >= '0' && s[i] <= '9') {
            size_t j = i; while (j < s.size() && s[j] >= '0' && s[j] <= '9') j++;
            digits += s.substr(i, j - i); digits += '|'; out += '#'; i = j;
        } else out += s[i++];
    }
    return out;
}

static std::string unescape(const std::string& v) {
    std::string r;
    for (size_t i = 0; i < v.size(); i++) {
        if (v[i] == '\\' && i + 1 < v.size() && v[i + 1] == 'n') { r += '\n'; i++; } else r += v[i];
    }
    return r;
}

bool loadDict(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    std::string line; int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n' || c == '\r') {
            if (!line.empty() && line[0] != '#') {
                size_t t = line.find('\t');
                if (t != std::string::npos) sDict[line.substr(0, t)] = unescape(line.substr(t + 1));
            }
            line.clear();
        } else line += (char)c;
    }
    if (!line.empty() && line[0] != '#') { size_t t = line.find('\t'); if (t != std::string::npos) sDict[line.substr(0, t)] = unescape(line.substr(t + 1)); }
    fclose(f);
    const char* d = getenv("Z3T_DUMP_TR"); if (d) sDump = fopen(d, "a");
    return !sDict.empty();
}

static bool lookup(const std::string& norm, std::string& out) {
    std::map<std::string, std::string>::iterator it = sDict.find(norm);
    if (it == sDict.end()) return false;
    out = it->second; return true;
}

static std::string fillDigits(const std::string& ar, const std::string& digits) {
    std::string r; size_t p = 0;
    for (size_t i = 0; i < ar.size(); i++) {
        if (ar[i] == '#') { size_t q = digits.find('|', p); if (q == std::string::npos) { r += '#'; continue; } r += digits.substr(p, q - p); p = q + 1; }
        else r += ar[i];
    }
    return r;
}

static bool isAlpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }

std::string translate(const std::string& en) {
    if (en.empty()) return en;
    bool anyAlpha = false; for (size_t i = 0; i < en.size(); i++) if (isAlpha(en[i])) { anyAlpha = true; break; }
    if (!anyAlpha) return en;
    std::string digits, norm = normalize(en, digits), ar;
    if (lookup(norm, ar)) return fillDigits(ar, digits);
    // strip leading / trailing non-letter material and retry
    size_t a = 0, b = norm.size();
    while (a < b && !isAlpha(norm[a])) a++;
    while (b > a && !isAlpha(norm[b - 1]) && norm[b - 1] != '!' && norm[b - 1] != '?' && norm[b - 1] != '.') b--;
    if (a > 0 || b < norm.size()) {
        std::string core = norm.substr(a, b - a);
        if (lookup(core, ar)) {
            std::string pre = norm.substr(0, a), suf = norm.substr(b);
            return fillDigits(pre + ar + suf, digits);
        }
        // try with edge spaces trimmed
        size_t c = 0, d = core.size(); while (c < d && core[c] == ' ') c++; while (d > c && core[d - 1] == ' ') d--;
        if ((c > 0 || d < core.size()) && lookup(core.substr(c, d - c), ar)) return fillDigits(norm.substr(0, a) + core.substr(0, c) + ar + core.substr(d) + norm.substr(b), digits);
    }
    if (sDump) { fprintf(sDump, "%s\n", norm.c_str()); fflush(sDump); }
    return en;
}

// ---------- shaping ----------
static std::vector<int> decode(const std::string& s) {
    std::vector<int> r;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        if (c < 0x80) { r.push_back(c); i++; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) { r.push_back(((c & 0x1F) << 6) | (s[i + 1] & 0x3F)); i += 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) { r.push_back(((c & 0x0F) << 12) | ((s[i + 1] & 0x3F) << 6) | (s[i + 2] & 0x3F)); i += 3; }
        else i++;
    }
    return r;
}

static const Shape* findShape(int a, int b = 0) {
    for (int i = 0; i < kShapeCount; i++) if (kShapes[i].a == a && kShapes[i].b == b) return &kShapes[i];
    return 0;
}
static bool isArabicLetter(int cp) { return cp >= 0x621 && cp <= 0x64A && findShape(cp); }
static bool dualJoin(int cp) { const Shape* s = findShape(cp); return s && s->ini >= 0; }
static bool canJoinPrev(int cp) { const Shape* s = findShape(cp); return s && s->fin >= 0; }

std::string prepare(const std::string& utf8) {
    std::vector<int> cp = decode(utf8);
    bool arab = false; for (size_t i = 0; i < cp.size(); i++) if (cp[i] >= 0x600 && cp[i] <= 0x6FF) arab = true;
    std::string out;
    for (size_t i = 0; i < cp.size(); i++) {
        int c = cp[i];
        if (c < 0x80) {
            if (arab && c == '(') c = ')'; else if (arab && c == ')') c = '(';
            out += (char)c; continue;
        }
        if (c >= 0x660 && c <= 0x669) { out += (char)('0' + c - 0x660); continue; }
        bool prevJ = false;
        if (i > 0 && isArabicLetter(cp[i - 1]) && dualJoin(cp[i - 1])) prevJ = true;
        // lam-alef ligatures
        if (c == 0x644 && i + 1 < cp.size() && (cp[i + 1] == 0x627 || cp[i + 1] == 0x623 || cp[i + 1] == 0x625 || cp[i + 1] == 0x622)) {
            const Shape* L = findShape(0x644, cp[i + 1]);
            if (L) {
                int g = (prevJ && L->fin >= 0) ? L->fin : L->iso;
                if (g >= 0) { out += (char)(0x80 + g); i++; continue; }
            }
        }
        if (isArabicLetter(c)) {
            const Shape* s = findShape(c);
            bool nextJ = false;
            if (i + 1 < cp.size() && isArabicLetter(cp[i + 1]) && canJoinPrev(cp[i + 1]) && s->ini >= 0) nextJ = true;
            if (!canJoinPrev(c)) prevJ = false;
            int g;
            if (prevJ && nextJ) g = s->med; else if (prevJ) g = s->fin; else if (nextJ) g = s->ini; else g = s->iso;
            if (g < 0) g = (prevJ && s->fin >= 0) ? s->fin : s->iso;
            if (g < 0) g = s->iso;
            if (g >= 0) out += (char)(0x80 + g);
            continue;
        }
        bool done = false;
        for (int k = 0; k < 3; k++) if (kPunct[k].cp == c) { out += (char)(0x80 + kPunct[k].g); done = true; }
        (void)done;
    }
    return out;
}

bool hasGlyphs(const std::string& s) { for (size_t i = 0; i < s.size(); i++) if ((unsigned char)s[i] >= 0x80) return true; return false; }
int  advance(unsigned char c) { if (c >= 0x80) { int g = c - 0x80; return g < kGlyphCount ? kGlyphAdv[g] : 0; } return c == '\n' ? 0 : 6; }
int  width(const std::string& s) { int w = 0; for (size_t i = 0; i < s.size(); i++) w += advance((unsigned char)s[i]); return w; }
int  glyphX(unsigned char c) { return kGlyphX[c - 0x80]; }
int  glyphW(unsigned char c) { return kGlyphW[c - 0x80]; }
int  cellH() { return kCell; }

static bool isLtrChar(unsigned char c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '@'; }
static bool isNeutralJoin(unsigned char c) { return c == ' ' || c == '.' || c == ',' || c == ':' || c == '\'' || c == '-' || c == '/' || c == '%' || c == '#'; }

void layoutLine(const std::string& line, int xRight, std::vector<Placed>& out) {
    int n = (int)line.size();
    std::vector<char> ltr(n, 0);
    for (int i = 0; i < n; i++) ltr[i] = isLtrChar((unsigned char)line[i]);
    // neutral between two LTR chars stays LTR
    for (int i = 0; i < n; i++) if (!ltr[i] && isNeutralJoin((unsigned char)line[i])) {
        int a = i - 1; while (a >= 0 && !ltr[a] && isNeutralJoin((unsigned char)line[a])) a--;
        int b = i + 1; while (b < n && !ltr[b] && isNeutralJoin((unsigned char)line[b])) b++;
        if (a >= 0 && b < n && ltr[a] && ltr[b]) ltr[i] = 2;
    }
    out.assign(n, Placed());
    int pen = xRight; int i = 0;
    while (i < n) {
        if (!ltr[i]) {
            int w = advance((unsigned char)line[i]);
            out[i].c = (unsigned char)line[i]; out[i].x = pen - w - ((unsigned char)line[i] >= 0x80 ? 2 : 0);
            pen -= w; i++;
        } else {
            int j = i; while (j < n && ltr[j]) j++;
            int w = 0; for (int k = i; k < j; k++) w += advance((unsigned char)line[k]);
            int x = pen - w;
            for (int k = i; k < j; k++) { out[k].c = (unsigned char)line[k]; out[k].x = x; x += advance((unsigned char)line[k]); }
            pen -= w; i = j;
        }
    }
}

std::vector<std::string> wrap(const std::string& s, int maxW) {
    std::vector<std::string> lines;
    size_t i = 0;
    while (i <= s.size()) {
        size_t j = i; while (j < s.size() && s[j] != '*' && s[j] != '\n') j++;
        std::string para = s.substr(i, j - i);
        if (!para.empty() && para[0] == '~') lines.push_back(para.substr(1));   // literal line (menus / choices)
        else {
            std::string cur, word; int curW = 0, wordW = 0;
            for (size_t k = 0; k <= para.size(); k++) {
                char c = k < para.size() ? para[k] : ' ';
                if (c == ' ') {
                    if (!word.empty()) {
                        if (!cur.empty() && curW + 6 + wordW > maxW) { lines.push_back(cur); cur.clear(); curW = 0; }
                        if (!cur.empty()) { cur += ' '; curW += 6; }
                        cur += word; curW += wordW; word.clear(); wordW = 0;
                    }
                } else { word += c; wordW += advance((unsigned char)c); }
            }
            lines.push_back(cur);
        }
        if (j >= s.size()) break;
        i = j + 1;
    }
    return lines;
}
}
