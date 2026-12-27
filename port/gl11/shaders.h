#pragma once
#include "gl11.h"
struct VKey { uint8_t prog, clip, on, tm, rect, pad; uint16_t arr, gen, genobj; };            // no padding holes: compared as bytes
struct PUnit { uint8_t target, proj, color, alpha, mode, crgb, ca, srgb[3], sa[3], orgb[3], oa[3], scrgb, sca, pad; };   // mode: 0 modulate 1 replace 2 decal 3 add 4 blend 5 combine
struct PKey { PUnit u[UNITS]; uint8_t afunc, fog, fp, pad; };
std::string vsText(const VKey &); std::string psText(const PKey &); bool compileShader(const std::string &text, const char *model, std::vector<uint8_t> &out);
struct BHash { size_t operator()(const std::string &s) const { return std::hash<std::string>()(s); } };
