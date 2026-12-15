// Arabic text support: dictionary translation, joining/shaping, bidi layout (Z3T Android port)
#ifndef Arabic_h
#define Arabic_h
#include <string>
#include <vector>

namespace Arabic {
    bool loadDict(const char* path);
    bool enabled();                       // current language is Arabic and dictionary loaded
    std::string translate(const std::string& english);   // UTF-8 Arabic, or english when unknown
    std::string prepare(const std::string& utf8);        // -> glyph string (0x80+idx = Arabic glyph)
    bool hasGlyphs(const std::string& s);
    int  advance(unsigned char c);
    int  width(const std::string& s);
    struct Placed { int x; unsigned char c; };
    void layoutLine(const std::string& line, int xRight, std::vector<Placed>& out);
    std::vector<std::string> wrap(const std::string& s, int maxW);
    int  glyphX(unsigned char c);
    int  glyphW(unsigned char c);
    int  cellH();
}
#endif
