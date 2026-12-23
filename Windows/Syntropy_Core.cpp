// ============================================================================
// Syntropy Core v1.6 (Windows)
// Copyright (c) 2026 pic (https://github.com/pic-00/Syntropy)
// ============================================================================
//
// Static build (MinGW-w64 / MSYS2):
// g++ -Wall -Wextra -Wunused -Wshadow -O3 Syntropy_Core.cpp resource.res -o Syntropy_Core.exe -std=c++20 -DSFML_STATIC -fno-rtti -fno-math-errno -fno-trapping-math -ftree-vectorize -fomit-frame-pointer -msse4.2 -ffunction-sections -fdata-sections -lsfml-graphics-s -lsfml-window-s -lsfml-system-s -lfreetype -lharfbuzz -lgraphite2 -lpng -lz -lbz2 -lbrotlidec -lbrotlicommon -lgdi32 -luser32 -lshell32 -lshlwapi -lwinmm -lopengl32 -lcomdlg32 -lrpcrt4 -ldwrite -lusp10 -static-libgcc -static-libstdc++ -static -mwindows -s -Wl,--gc-sections -Wl,--exclude-all-symbols
// ============================================================================

#include <SFML/Graphics.hpp>
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <fstream>
#include <vector>
#include <array>
#include <cmath>
#include <random>
#include <algorithm>
#include <deque>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <optional>
#include <thread>
#include <filesystem>
#include <cstring>
#include <mutex>
#include <atomic>
#include <chrono>
#include <ctime>
#include <string_view>
#ifdef _MSC_VER
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comdlg32.lib")
#endif
namespace fs = std::filesystem;
inline std::string GetLogTime() {
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    std::tm bt{};
    localtime_s(&bt, &t);
    char b[32];
    std::strftime(b, sizeof(b), "%Y-%m-%d %H:%M:%S", &bt);
    return std::string(b);
}

inline std::mutex &GetLogMutex() {
    static std::mutex log_mutex;
    return log_mutex;
}

#define LOG_WRITE(level, tag, ...)                                                                                     \
    do {                                                                                                               \
        std::lock_guard<std::mutex> log_lock(GetLogMutex());                                                           \
        sf::err() << "[" << GetLogTime() << "] [" << level << "] [" << tag << "] " << __VA_ARGS__ << std::endl;        \
    } while (0)
#define LOG_INFO(tag, ...) LOG_WRITE("INFO", tag, __VA_ARGS__)
#define LOG_WARN(tag, ...) LOG_WRITE("WARN", tag, __VA_ARGS__)
#define LOG_ERROR(tag, ...) LOG_WRITE("ERROR", tag, __VA_ARGS__)
constexpr std::string_view raysShaderCode = R"(
#version 130
uniform vec4 u_rayParams;
uniform vec3 u_times;
uniform vec3 color;

void main() {
    vec2 uv = gl_FragCoord.xy * u_rayParams.xy;
    float verticalParallax = clamp(uv.y - u_rayParams.w, 0.0, 1.0);
    if (verticalParallax <= 0.001) {
        gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    float z = (uv.x - u_rayParams.z) / (uv.y - 5.0);
    float fz = z / (1.0 + 0.28125 * z * z);

    const float TAU = 6.2831853;
    float a1 = mod(u_times.x - fz * 90.0, TAU);
    float a2 = mod(u_times.y - fz * 73.0, TAU);
    float a3 = mod(u_times.z - fz * 160.0, TAU);

    float s1 = sin(a1) * 0.5 + 0.5;
    float s2 = sin(a2) * 0.5 + 0.5;
    float s3 = sin(a3) * 0.5 + 0.5;

    s1 *= s1; s1 *= s1; s1 *= s1;
    s2 *= s2; s2 *= s2;
    s3 *= s3; s3 *= s3; s3 *= s3;

    float edgeMask = smoothstep(0.0, 0.16, uv.x * (1.0 - uv.x));
    float finalRay = (s1 + s2 * 0.7 + s3 * 0.5) * verticalParallax * edgeMask;

    gl_FragColor = vec4(color * finalRay, 1.0);
}
)";
constexpr std::string_view vignetteShaderCode = R"(
#version 130

uniform vec2 u_invResolution;

void main() {
    vec2 uv = gl_FragCoord.xy * u_invResolution;
    
    vec2 p = uv - vec2(0.5, 1.1);
    p.x *= 2.2;
    float d2 = dot(p, p);
    if (d2 <= 0.64) {
        gl_FragColor = vec4(0.0);
        return;
    }

    float vig = min((d2 - 0.64) * 0.75757576, 1.0);
    vig = vig * vig * (3.0 - 2.0 * vig);
    
    float noise = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    vig += (noise - 0.5) * 0.04;
    
    gl_FragColor = vec4(0.0, 0.0, 0.0, max(0.0, vig * 0.6));
}
)";
constexpr std::string_view downSrc = R"(
#version 130

uniform sampler2D u_tex;
uniform vec2 u_invRes;
void main() {
    vec2 uv = gl_FragCoord.xy * u_invRes;
    vec2 d = u_invRes;
    
    vec4 col = texture2D(u_tex, uv + vec2(-d.x, -d.y));
    col     += texture2D(u_tex, uv + vec2( d.x, -d.y));
    col     += texture2D(u_tex, uv + vec2(-d.x,  d.y));
    col     += texture2D(u_tex, uv + vec2( d.x,  d.y));
    
    gl_FragColor = col * 0.25;
}
)";
constexpr std::string_view upSrc = R"(
#version 130

uniform sampler2D u_tex;
uniform vec2 u_invRes;
uniform float glow;

void main() {
    vec2 uv = gl_FragCoord.xy * u_invRes;
    vec2 d = u_invRes * 2.0;

    vec4 col = texture2D(u_tex, uv) * 0.5;
    float stepFactor = 0.125;
    
    col += texture2D(u_tex, uv + vec2(-d.x, -d.y)) * stepFactor;
    col += texture2D(u_tex, uv + vec2( d.x, -d.y)) * stepFactor;
    col += texture2D(u_tex, uv + vec2(-d.x,  d.y)) * stepFactor;
    col += texture2D(u_tex, uv + vec2( d.x,  d.y)) * stepFactor;
    
    gl_FragColor = vec4(col.rgb * glow, col.a * glow);
}
)";
constexpr std::string_view upSrcChrom = R"(
#version 130
uniform sampler2D u_tex;
uniform vec2 u_invRes;
uniform float glow;
uniform float chromAb; 

void main() {
    vec2 uv = gl_FragCoord.xy * u_invRes;
    vec2 d = u_invRes * 1.75;

    vec4 blurCol = texture2D(u_tex, uv) * 0.5;
    blurCol     += texture2D(u_tex, uv + vec2(-d.x, -d.y)) * 0.125;
    blurCol     += texture2D(u_tex, uv + vec2( d.x, -d.y)) * 0.125;
    blurCol     += texture2D(u_tex, uv + vec2(-d.x,  d.y)) * 0.125;
    blurCol     += texture2D(u_tex, uv + vec2( d.x,  d.y)) * 0.125;

    if (blurCol.a <= 0.001) {
        gl_FragColor = vec4(0.0);
        return;
    }

    vec2 distortDir = uv - vec2(0.5);
    float dist = length(distortDir);
    vec2 finalShift = distortDir * ((0.3 + dist * 0.7) * 0.2 * chromAb) + vec2(0.0003, 0.0002) * chromAb;

    vec3 c0 = texture2D(u_tex, clamp(uv - finalShift * 0.50, 0.001, 0.999)).rgb;
    vec3 c1 = texture2D(u_tex, clamp(uv - finalShift * 0.16, 0.001, 0.999)).rgb;
    vec3 c2 = texture2D(u_tex, clamp(uv + finalShift * 0.16, 0.001, 0.999)).rgb;
    vec3 c3 = texture2D(u_tex, clamp(uv + finalShift * 0.50, 0.001, 0.999)).rgb;

    vec3 chromRGB;
    chromRGB.r = c0.r * 0.67 + c1.r * 0.33;
    chromRGB.g = (c1.g + c2.g) * 0.50;
    chromRGB.b = c2.b * 0.33 + c3.b * 0.67;

    vec3 col = mix(blurCol.rgb, chromRGB, blurCol.a * 0.95);
    gl_FragColor = vec4(col * glow, blurCol.a * glow);
}
)";
constexpr std::string_view lensShaderCode = R"(
#version 130
uniform sampler2D u_sceneTex;
uniform vec2 u_aspectVec;     
uniform vec4 u_lenses[16];    
uniform vec4 u_lensParams[16];
uniform vec3 u_lensColors[16];
uniform int u_lensCount;

void main() {
    vec2 uv = gl_TexCoord[0].xy;
    vec2 totalOffset = vec2(0.0);
    vec3 totalHighlight = vec3(0.0);

    for (int i = 0; i < 16; ++i) {
        if (i >= u_lensCount) break;
        vec2 diff = uv - u_lenses[i].xy;
        diff.x *= u_aspectVec.x;
        float d2 = dot(diff, diff);

        if (d2 < u_lensParams[i].y && d2 > 1e-7) {
            float dist = sqrt(d2);
            float norm = (dist - u_lenses[i].z) * u_lensParams[i].x;

            if (abs(norm) < 1.0) {
                float strength = u_lenses[i].w;
                float isCombat = u_lensParams[i].z;
                float q = 1.0 - norm * norm;
                float env = q * q;
                float env2 = env * env;

                if (isCombat > 0.5) {
                    vec2 dir = diff / (dist + 0.006);
                    vec2 finalDir = dir + vec2(-dir.y, dir.x) * (norm * 0.42);
                    float wave = (0.35 - norm * 1.25) * env2;
                    totalOffset -= finalDir * (wave * strength);
                    totalHighlight += u_lensColors[i] * (env2 * (1.15 - norm * 0.5));
                } else {
                    vec2 dir = diff / dist;
                    float wave = norm * (3.5 - 4.5 * norm * norm) * env;
                    totalOffset -= dir * (wave * strength);
                    totalHighlight += u_lensColors[i] * env2;
                }
            }
        }
    }

    vec3 col;
    if (dot(totalOffset, totalOffset) < 1e-10) {
        col = texture2D(u_sceneTex, uv).rgb;
    } else {
        totalOffset.x *= u_aspectVec.y;
        totalOffset = clamp(totalOffset, vec2(-0.12), vec2(0.12));
        vec2 baseUV = clamp(uv + totalOffset, 0.001, 0.999);
        col = texture2D(u_sceneTex, baseUV).rgb;
    }

    gl_FragColor = vec4(col + totalHighlight, 1.0);
}
)";
constexpr std::string_view glitchShaderCode = R"(
#version 130
uniform float u_time;
uniform float u_resScale;

float hash(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float evalChannel(
    float pCellX, float pUVy, float invPixelRes, float grainScale, float gridFreq,
    vec2 blockSeed, float threshBase, float tick, float fastTick,
    float seed, float scanline, float progress, float impact
) {
    float pUVx = pCellX * invPixelRes;
    if (pUVx < 0.0 || pUVx >= 1.0) return 0.0;

    vec2 pUV = vec2(pUVx, pUVy);
    vec2 blockCoord = floor(pUV * gridFreq);
    float blockLife = hash(blockCoord + blockSeed);
    if (blockLife * 0.86 + 0.14 <= threshBase) return 0.0;

    float grain = hash(floor(pUV * (16.0 * grainScale)) + vec2(tick, seed));
    float diff = (blockLife * 0.86 + grain * 0.14) - threshBase;
    if (diff <= 0.0) return 0.0;

    float edgeZone = 1.0 - smoothstep(0.0, 0.22, diff);
    float strobe = mix(1.0, step(0.30, hash(blockCoord + vec2(fastTick, seed))), edgeZone * 0.80);

    float sparkRnd = hash(floor(pUV * (14.0 * grainScale)) + vec2(fastTick * 1.3, seed * 7.1));
    float microSpark = step(0.90 - progress * 0.07, sparkRnd);

    float val = scanline * (0.58 + 0.30 * grain) * strobe
              + edgeZone * 0.72 * strobe
              + 1.15 * microSpark
              + impact * 0.34;
    return val * max(strobe, microSpark);
}

void main() {
    float seed = floor(gl_TexCoord[0].y * 0.5);
    vec2 rawUV = vec2(gl_TexCoord[0].x, gl_TexCoord[0].y - seed * 2.0 - 0.25);

    float life = gl_Color.a;
    float alphaFade = smoothstep(0.0, 0.45, life);
    if (alphaFade <= 0.01) discard;

    vec3 rnd = fract(seed * vec3(0.1031, 0.1030, 0.0973));
    float progress = 1.0 - life;
    float prog2 = progress * progress;

    float grainScale = mix(0.75, 1.35, rnd.z) * u_resScale;
    float basePix = 8.0 * grainScale;
    vec2 uv = floor(rawUV * basePix) / basePix;

    float localTime = u_time + rnd.x * 10.0;
    float tick = floor(localTime * mix(20.0, 34.0, rnd.y));
    float fastTick = floor(localTime * 58.0);
    float impact = smoothstep(0.82, 1.0, life);

    float rBig = hash(vec2(floor(uv.y * mix(3.0, 6.0, rnd.z)) + seed * 13.0, tick)) * 2.0 - 1.0;
    float rMid = hash(vec2(floor(uv.y * 11.0) + seed * 19.0, tick * 1.7)) * 2.0 - 1.0;
    float wavePhase = mod(uv.y * mix(5.5, 10.0, rnd.y) + localTime * 11.5 + rnd.z * 6.2831853, 6.2831853);
    float elasticWave = sin(wavePhase) * (0.075 + progress * 0.17);

    float shift = rBig * step(0.50, abs(rBig)) * (0.10 + progress * 0.42 + impact * 0.18)
                + rMid * step(0.54, abs(rMid)) * (0.05 + progress * 0.21)
                + elasticWave;

    float vJitter = (hash(vec2(floor(uv.x * 5.0) + seed, tick)) - 0.5) * 0.12 * progress;
    vec2 baseDrift = (rnd.xy - 0.5) * vec2(0.35, 0.40);
    vec2 swirlDrift = vec2(-baseDrift.y, baseDrift.x) * (2.4 * progress * life);

    vec2 rawGUV = vec2(uv.x + shift, uv.y + vJitter) + (baseDrift + swirlDrift) * prog2;
    if (rawGUV.y < 0.0 || rawGUV.y >= 1.0) discard;

    float pixelRes = mix(9.0, 4.0, prog2) * grainScale;
    float invPixelRes = 1.0 / pixelRes;
    float shiftPx = step(0.65, abs(shift) * 2.2 + impact * 0.6 + progress * 0.35);

    float marginX = shiftPx * invPixelRes;
    if (rawGUV.x < -marginX || rawGUV.x >= 1.0 + marginX) discard;

    vec2 pCell = floor(rawGUV * pixelRes);
    float pUVy = pCell.y * invPixelRes;
    float gridFreq = 5.2 * grainScale;
    vec2 blockSeed = vec2(seed * 13.7, seed * 5.3);
    float threshBase = prog2 * 0.35 + progress * 0.65;
    float scanFreq = mix(6.0, 12.0, rnd.x);
    float scanline = mix(0.75, 1.05, step(0.40, fract(pUVy * scanFreq + localTime * 8.0)));

    float mG = evalChannel(pCell.x, pUVy, invPixelRes, grainScale, gridFreq, blockSeed, threshBase, tick, fastTick, seed, scanline, progress, impact);
    float mR = mG;
    float mB = mG;

    if (shiftPx > 0.5) {
        mR = evalChannel(pCell.x - 1.0, pUVy, invPixelRes, grainScale, gridFreq, blockSeed, threshBase, tick, fastTick, seed, scanline, progress, impact);
        mB = evalChannel(pCell.x + 1.0, pUVy, invPixelRes, grainScale, gridFreq, blockSeed, threshBase, tick, fastTick, seed, scanline, progress, impact);
    }

    float maxMask = max(mR, max(mG, mB));
    if (maxMask <= 0.0) discard;

    vec3 teamCol = gl_Color.rgb;
    float overlap = min(mR, min(mG, mB));
    vec3 outCol = teamCol * overlap + (vec3(mR, mG, mB) - overlap) * mix(teamCol, vec3(1.0), 0.42);

    float alpha = clamp(maxMask, 0.0, 1.0) * alphaFade;
    if (alpha <= 0.01) discard;
    gl_FragColor = vec4(outCol, alpha);
}
)";
constexpr std::string_view glowInertiaShaderCode = R"(
#version 130
uniform sampler2D u_prevTex;
uniform sampler2D u_currTex;
uniform vec3 u_params;

void main() {
    vec2 uv = gl_FragCoord.xy * u_params.xy;
    vec4 prevCol = texture2D(u_prevTex, uv);
    vec4 currCol = texture2D(u_currTex, uv);
    if (prevCol.a + currCol.a <= 0.002) {
        gl_FragColor = vec4(0.0);
        return;
    }
    
    vec4 res = mix(prevCol, currCol, u_params.z);
    gl_FragColor = max(vec4(0.0), res - 0.002);
}
)";
constexpr std::string_view fastCellShaderCode = R"(
#version 130
uniform sampler2D u_tex;
uniform float isMask;

void main() {
    vec2 uv = gl_TexCoord[0].xy;

    if (uv.y < 0.001) {
        gl_FragColor = gl_Color;
        return;
    }

    vec4 tex = texture2D(u_tex, uv);
    if (tex.a <= 0.001) discard;

    float finalAlpha = tex.a * gl_Color.a;

    if (isMask > 0.5) {
        gl_FragColor = vec4(gl_Color.rgb, finalAlpha);
        return;
    }

    float dimFactor = max(gl_Color.r, max(gl_Color.g, gl_Color.b));
    vec3 base = tex.rgb * gl_Color.rgb * finalAlpha * 1.8;
    vec3 spec = max(vec3(0.0), tex.rgb - 0.75) * (3.5 * dimFactor * gl_Color.a);

    gl_FragColor = vec4(base + spec, finalAlpha);
}
)";
constexpr std::string_view cellShaderCode = R"(
#version 130
uniform vec2 size;
uniform float round;
uniform float bevel;
uniform float convex_power;

void main() {
    vec2 uv = gl_TexCoord[0].xy;
    vec2 p = (uv - 0.5) * size;
    float t = clamp(round / 100.0, 0.0, 1.0);
    float maxR = size.x * 0.5;
    float d;
    if (t <= 0.5) {
        float r = clamp(t * 2.0 * (maxR - 0.5), 0.0, maxR - 0.5);
        vec2 q = abs(p) - (size * 0.5) + r + 1.0;
        d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
    } else {
        float r = maxR - 0.5;
        vec2 q = abs(p) - (size * 0.5) + r + 1.0;
        float dCircle = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
        float dRhomb = (abs(p.x) + abs(p.y)) - maxR;
        float blend = (t - 0.5) * 2.0;
        d = mix(dCircle, dRhomb, blend);
    }
    d = min(d, maxR - 1.0);
    float alpha = max(0.0, min(1.0, 0.5 - d));
    float stepFactor = (alpha > 0.001) ? 1.0 : 0.0;
    vec3 col = vec3(0.5);
    float pwr = convex_power * 0.01;
    if (pwr > 0.0) {
        float b_width = max(0.001, size.x * bevel);
        float h = max(0.0, min(1.0, -d / b_width));
        float facet = (1.0 - h);
        float facet2 = facet * facet;
        float facet4 = facet2 * facet2;
        vec2 n = p / (length(p) + 10.0);
        float slope = (n.x + n.y) * -0.707;
        col += slope * facet * pwr * 0.8;
        float s2 = slope * 1.5; s2 = max(0.0, s2);
        float s4 = s2 * s2;
        float s8 = s4 * s4;
        col += vec3(s8 * facet4 * 2.5 * pwr);
        col += facet2 * 0.3 * pwr;
    }
    gl_FragColor = vec4(col * alpha * stepFactor, alpha * stepFactor);
}
)";
sf::Color fromHSV(float h, float s, float v) {
    auto f = [&](float n) {
        float k = std::fmod(n + h * 6.0f, 6.0f);
        float min_val = std::min(std::min(k, 4.0f - k), 1.0f);
        float res = v - v * s * std::max(0.0f, min_val);
        return static_cast<uint8_t>(std::clamp(res * 255.0f, 0.0f, 255.0f));
    };
    return sf::Color(f(5.0f), f(3.0f), f(1.0f));
}

std::atomic<bool> showSettings{false};
std::atomic<bool> needRestart{false};
std::atomic<bool> isPaused{false};
std::atomic<bool> keepColorsOnRestart{false};
std::atomic<bool> isRussian{true};
std::atomic<bool> isPickingWallpaper{false};
std::atomic<bool> needWallpaperReload{false};
std::atomic<uint64_t> g_wallpaperRequestGen{0};
std::mutex win_mutex;
std::wstring g_pendingWallpaperPath;
std::optional<sf::Image> g_pendingWallpaperImage;
bool wasP = false;
sf::Font globalFont;
const wchar_t *L(const wchar_t *ru, const wchar_t *en) { return isRussian.load() ? ru : en; }
struct PrecalculatedUV {
    float tx0, tx1;
    float ty0, ty1;
};

fs::path get_cfg_path(std::string_view name) {
    wchar_t *localAppData = nullptr;
    size_t len = 0;
    if (_wdupenv_s(&localAppData, &len, L"LOCALAPPDATA") == 0 && localAppData != nullptr) {
        fs::path p = fs::path(localAppData) / "SyntropyCore";
        free(localAppData);
        std::error_code ec;
        if (!fs::exists(p, ec)) {
            fs::create_directories(p, ec);
        }
        return p / name;
    }
    return fs::path(name);
}

void setIcon(sf::RenderWindow &w) {
    HICON hI = (HICON)LoadImageA(GetModuleHandle(nullptr), "MAINICON", IMAGE_ICON, 32, 32, 0);
    if (!hI)
        return;
    ICONINFO ii{};
    if (GetIconInfo(hI, &ii)) {
        BITMAP bm{};
        if (GetObject(ii.hbmColor, sizeof(bm), &bm)) {
            std::vector<uint8_t> pixels(bm.bmWidth * bm.bmHeight * 4);
            GetBitmapBits(ii.hbmColor, (LONG)pixels.size(), pixels.data());
            for (size_t i = 0; i < pixels.size(); i += 4) {
                std::swap(pixels[i], pixels[i + 2]);
            }
            w.setIcon({(unsigned int)bm.bmWidth, (unsigned int)bm.bmHeight}, pixels.data());
        }
        if (ii.hbmColor)
            DeleteObject(ii.hbmColor);
        if (ii.hbmMask)
            DeleteObject(ii.hbmMask);
    }
    DestroyIcon(hI);
}

std::string wideToUtf8(const std::wstring &w) {
    if (w.empty())
        return "";
    int sz = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (sz <= 0)
        return "";
    std::string res(sz, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), res.data(), sz, nullptr, nullptr);
    return res;
}

std::wstring utf8ToWide(const std::string &s) {
    if (s.empty())
        return {};
    int sz = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (sz <= 0)
        return {};
    std::wstring res(sz, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), res.data(), sz);
    return res;
}

std::wstring cleanClippedFilePathW(std::wstring raw) {
    while (!raw.empty() && (raw.back() == L'\n' || raw.back() == L'\r' || raw.back() == L' ' || raw.back() == L'\'' ||
                            raw.back() == L'"'))
        raw.pop_back();
    size_t start = 0;
    while (start < raw.size() && (raw[start] == L' ' || raw[start] == L'\'' || raw[start] == L'"'))
        start++;
    return raw.substr(start);
}

std::wstring getClipboardFilePathWin() {
    if (IsClipboardFormatAvailable(CF_HDROP) && OpenClipboard(nullptr)) {
        std::wstring result;
        HANDLE hDrop = GetClipboardData(CF_HDROP);
        if (hDrop) {
            HDROP drop = static_cast<HDROP>(GlobalLock(hDrop));
            if (drop) {
                UINT len = DragQueryFileW(drop, 0, nullptr, 0);
                if (len > 0) {
                    result.resize(len);
                    DragQueryFileW(drop, 0, result.data(), len + 1);
                }
                GlobalUnlock(hDrop);
            }
        }
        CloseClipboard();
        if (!result.empty()) {
            return cleanClippedFilePathW(result);
        }
    }
    return cleanClippedFilePathW(sf::Clipboard::getString().toWideString());
}

std::wstring openImageFileDialogWin(bool ru, HWND owner = nullptr) {
    wchar_t fileBuf[MAX_PATH * 4]{};
    wchar_t initDir[MAX_PATH]{};
    const wchar_t *userProf = _wgetenv(L"USERPROFILE");
    if (userProf) {
        fs::path picDir = fs::path(userProf) / L"Pictures";
        std::error_code ec;
        if (fs::exists(picDir, ec)) {
            wcsncpy_s(initDir, picDir.c_str(), _TRUNCATE);
        } else {
            wcsncpy_s(initDir, userProf, _TRUNCATE);
        }
    }
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = static_cast<DWORD>(std::size(fileBuf));
    ofn.lpstrFilter =
        ru ? L"Изображения (*.png;*.jpg;*.jpeg;*.bmp;*.tga)\0*.png;*.jpg;*.jpeg;*.bmp;*.tga\0Все файлы (*.*)\0*.*\0"
           : L"Images (*.png;*.jpg;*.jpeg;*.bmp;*.tga)\0*.png;*.jpg;*.jpeg;*.bmp;*.tga\0All files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrInitialDir = initDir[0] ? initDir : nullptr;
    ofn.lpstrTitle = ru ? L"Выберите подложку" : L"Select backdrop";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
    if (GetOpenFileNameW(&ofn)) {
        return std::wstring(fileBuf);
    }
    return {};
}

struct Config {
    int speed = 250;
    int aggression = 4;
    float mutation_chance = 25.0f;
    int max_teams = 3;
    int fps = 60;
    bool vsync = false;
    int res = 20;
    int gap = 2;
    int round = 15;
    float bevel_ratio = 0.15f;
    int convex_power = 50;
    float glow_sigma = 30.0f;
    bool only_glow = false;
    bool chromatic_aberration = true;
    int fade_ms = 500;
    bool dust = true;
    bool lenses = true;
    bool glitch = true;
    bool bg_effects = true;
    float bgValue = 20.0f;
    float bgSaturation = 70.0f;
    std::wstring bg_image_path;
    float bg_image_alpha = 35.0f;
    bool parallax_enabled = true;
    bool mouse_enabled = true;
    bool save_world = true;
};

class SyncedLifeEngine {
  private:
    std::vector<int> teamVotes;
    std::vector<uint32_t> teamVotesGen;
    std::vector<uint8_t> garbageFreeBuf;
    std::vector<int> aL_buf;
    std::vector<int> teamPops;
    std::vector<int> teamLocs;
    struct CellChange {
        int idx;
        int8_t alive;
        int team;
    };
    std::vector<CellChange> changes;
    std::vector<int> ext;
    std::vector<int> teamsToRespawn;
    std::vector<int> activeIDs;
    struct ItemInfo {
        int x, y, id, idx;
    };
    std::vector<ItemInfo> localAnim;
    struct AlignmentDust {
        std::vector<float> posX;
        std::vector<float> posY;
        std::vector<float> velX;
        std::vector<float> velY;
        std::vector<float> phase;
        std::vector<float> life;
        std::vector<uint32_t> color;
        std::vector<uint8_t> type;
        void clear() {
            posX.clear();
            posY.clear();
            velX.clear();
            velY.clear();
            phase.clear();
            life.clear();
            color.clear();
            type.clear();
        }
        void pop_back() {
            posX.pop_back();
            posY.pop_back();
            velX.pop_back();
            velY.pop_back();
            phase.pop_back();
            life.pop_back();
            color.pop_back();
            type.pop_back();
        }
        size_t size() const { return posX.size(); }
        bool empty() const { return posX.empty(); }
    };
    AlignmentDust simdParticles;
  public:
    struct SpawnLens {
        float x, y;
        sf::Color color;
        sf::Color loseColor;
        int64_t startTimeMs;
        bool isNewTeam;
        bool isCombat;
    };
    std::vector<SpawnLens> spawnLenses;
    struct GlitchCell {
        float x, y;
        sf::Color color;
        int64_t startTimeMs;
        float seed;
    };
    std::vector<GlitchCell> glitchCells;
    std::vector<sf::Vertex> glitchVerts;
    int glitchSeedCounter = 1;
    float nextGlitchSeed() {
        glitchSeedCounter = (glitchSeedCounter + 173) % 255;
        return static_cast<float>(glitchSeedCounter);
    }
    int64_t getCellFadeDelayMs(int cellIdx) const {
        if (cfg.fade_ms <= 5)
            return 0;
        float randFactor = static_cast<float>((static_cast<uint32_t>(cellIdx) * 1337u) % 100u) / 100.f;
        return static_cast<int64_t>(randFactor * (static_cast<float>(cfg.fade_ms) * 0.7f));
    }
    void triggerCombatEffect(int cx, int cy, int winTeam, int loseTeam, int64_t now, int64_t delayMs = 0) {
        if (cx < 0 || cx >= cols || cy < 0 || cy >= rows)
            return;
        if (loseTeam <= 0 || static_cast<size_t>(loseTeam) >= teamColors.size())
            return;
        float px = preX[cx] + cfg.res * 0.5f;
        float py = preY[cy] + cfg.res * 0.5f;
        sf::Color lCol = teamColors[loseTeam];
        size_t maxGlitches = std::clamp(static_cast<size_t>(25000 / std::max(4, cfg.res)), size_t(300), size_t(1500));
        if (!cfg.only_glow && cfg.glitch && glitchCells.size() < maxGlitches) {
            glitchCells.push_back({px, py, lCol, now + delayMs, nextGlitchSeed()});
        }
        if (cfg.dust && MAX_PARTICLES > 0) {
            constexpr int combatShards = 5;
            uint32_t losePacked = lCol.toInteger();
            uint32_t winPacked = (winTeam > 0 && static_cast<size_t>(winTeam) < teamColors.size())
                                     ? teamColors[winTeam].toInteger()
                                     : losePacked;
            float waveDistPx = cfg.res * 3.2f;
            float waveDurSec = 0.45f;
            float waveSpd = (waveDistPx / waveDurSec) / 5.0f;
            std::uniform_real_distribution<float> distAngle(0.0f, 6.2831853f);
            std::uniform_real_distribution<float> distSpeed(waveSpd * 0.45f, waveSpd * 1.45f);
            std::uniform_real_distribution<float> distLife(0.35f, 0.95f);
            for (int s = 0; s < combatShards; ++s) {
                float angle = distAngle(gen);
                float spd = distSpeed(gen);
                uint8_t pType = (s == 0) ? 1 : 0;
                uint32_t pColor = (s == 0) ? winPacked : losePacked;
                float vx = fastCos(angle) * spd;
                float vy = fastSin(angle) * spd;
                float lf = distLife(gen);
                if (simdParticles.size() < MAX_PARTICLES) {
                    simdParticles.posX.push_back(px);
                    simdParticles.posY.push_back(py);
                    simdParticles.velX.push_back(vx);
                    simdParticles.velY.push_back(vy);
                    simdParticles.phase.push_back(angle);
                    simdParticles.life.push_back(lf);
                    simdParticles.color.push_back(pColor);
                    simdParticles.type.push_back(pType);
                } else {
                    size_t slot = gen() % simdParticles.size();
                    if (simdParticles.life[slot] < 0.65f) {
                        simdParticles.posX[slot] = px;
                        simdParticles.posY[slot] = py;
                        simdParticles.velX[slot] = vx;
                        simdParticles.velY[slot] = vy;
                        simdParticles.phase[slot] = angle;
                        simdParticles.life[slot] = lf;
                        simdParticles.color[slot] = pColor;
                        simdParticles.type[slot] = pType;
                    }
                }
            }
        }
        if (!cfg.lenses || spawnLenses.size() >= 12)
            return;
        if (winTeam <= 0 || static_cast<size_t>(winTeam) >= teamColors.size())
            return;
        float minDist = cfg.res * 2.2f;
        float minDistSq = minDist * minDist;
        for (const auto &l : spawnLenses) {
            if (l.isCombat && (now - l.startTimeMs) < 350) {
                float dx = l.x - px, dy = l.y - py;
                if (dx * dx + dy * dy < minDistSq)
                    return;
            }
        }
        spawnLenses.push_back({px, py, teamColors[winTeam], lCol, now, false, true});
    }
    void triggerFadeOutEffect(int cx, int cy, int loseTeam, int64_t now, int64_t delayMs = 0) {
        if (cfg.only_glow || !cfg.glitch)
            return;
        if (cx < 0 || cx >= cols || cy < 0 || cy >= rows)
            return;
        if (loseTeam <= 0 || static_cast<size_t>(loseTeam) >= teamColors.size())
            return;
        size_t maxGlitches = std::clamp(static_cast<size_t>(25000 / std::max(4, cfg.res)), size_t(300), size_t(1500));
        if (glitchCells.size() >= maxGlitches)
            return;
        float px = preX[cx] + cfg.res * 0.5f;
        float py = preY[cy] + cfg.res * 0.5f;
        glitchCells.push_back({px, py, teamColors[loseTeam], now + delayMs, nextGlitchSeed()});
    }
    std::vector<sf::Vertex> particlesCPU;
    sf::VertexBuffer particlesVB;
    size_t MAX_PARTICLES;
    sf::Vector2f bloomOffset;
    Config cfg;
    sf::Clock colorUpdateClock, globalClock, logicClock;
    sf::VertexBuffer mainVB;
    sf::VertexBuffer staticVB;
    std::vector<sf::Vertex> staticVertexCPU;
    std::vector<sf::Vertex> vertexCPU;
    sf::RenderTexture cellAtlasRT;
    sf::Shader fastCellShader;
    std::vector<float> preX, preY;
    float sinTable[1024];
    static constexpr float RAD_TO_INDEX = 1023.0f / 6.2831853f;
    inline float fastSin(float x) const {
        if (!std::isfinite(x))
            return 0.0f;
        int32_t idx = static_cast<int32_t>(std::floor(x * RAD_TO_INDEX)) & 1023;
        return sinTable[idx];
    }
    inline float fastCos(float x) const { return fastSin(x + 1.570796f); }
    float currentPadF = 0.0f;
    const float K_PARA = 18.0f;
    enum SliderID {
        ID_NONE,
        ID_SPD,
        ID_AGGR,
        ID_MUT,
        ID_TEAMS,
        ID_FPS,
        ID_RES,
        ID_GAP,
        ID_ROUND,
        ID_BEVEL,
        ID_CONVEX,
        ID_GLOW,
        ID_FADE,
        ID_BGV,
        ID_BGS,
        ID_BGIMG_ALPHA
    };
    SliderID activeSliderId = ID_NONE;
    size_t activeAnimations = 0;
    int cols = 0, rows = 0, totalW = 0, totalH = 0, tidCounter = 1;
    bool glowWeightsNeedUpdate = true;
    bool needsResort = true;
    bool worldChanged = true;
    bool staticBufferNeedsUpdate = true;
    std::vector<int8_t> aliveMap;
    std::vector<int32_t> teamMap;
    std::vector<int64_t> birthMap;
    std::vector<int8_t> &getAliveMap() { return aliveMap; }
    std::vector<int32_t> &getTeamMap() { return teamMap; }
    std::vector<int64_t> &getBirthMap() { return birthMap; }
    struct ColorCache {
        sf::Color main;
        uint32_t packed;
        sf::Color high, low;
    };
    struct CellEffect {
        int teamId = 0;
        int64_t startTimeMs = -1;
    };
    float cachedPadX = 0, cachedPadY = 0;
    std::vector<ColorCache> colorCache;
    std::vector<sf::Color> teamColors;
    std::vector<CellEffect> fadeStates, spawnStates;
    std::vector<int> activeCells, nextActiveCells;
    std::vector<uint32_t> cellGenList, extGenList, teamActiveGen;
    std::vector<int> freeTeamIDs;
    uint32_t currentGen = 1;
    uint32_t extGen = 1;
    std::vector<std::deque<int>> teamHistory;
    std::vector<int> teamStasisCount;
    std::mt19937 gen{std::random_device{}()};
    sf::Shader cellShader;
    sf::Shader raysShader;
    sf::Shader shDown;
    sf::Shader shUp;
    sf::Shader shUpChrom;
    sf::Shader glowInertiaShader, lensShader, glitchShader;
    bool glitchLoaded = false;
    sf::VertexBuffer raysVB{sf::PrimitiveType::Triangles, sf::VertexBuffer::Usage::Static};
    sf::VertexBuffer vigVB{sf::PrimitiveType::Triangles, sf::VertexBuffer::Usage::Static};
    sf::VertexBuffer glitchVB{sf::PrimitiveType::Triangles, sf::VertexBuffer::Usage::Dynamic};
    sf::VertexBuffer bloomQuadVB{sf::PrimitiveType::Triangles, sf::VertexBuffer::Usage::Static};
    sf::VertexBuffer sceneQuadVB{sf::PrimitiveType::Triangles, sf::VertexBuffer::Usage::Static};
    sf::VertexBuffer screenQuadVB{sf::PrimitiveType::Triangles, sf::VertexBuffer::Usage::Static};
    sf::VertexBuffer lensBoxVB{sf::PrimitiveType::Triangles, sf::VertexBuffer::Usage::Dynamic};
    sf::Shader vignetteShader;
    bool vLoaded = false;
    std::vector<sf::RenderTexture> mips;
    sf::RenderTexture rt2;
    sf::RenderTexture prevGlowRT, prevGlowRT2, postProcessRT;
    bool glowCleared = true;
    sf::Texture userWallpaperTex;
    sf::Sprite userWallpaperSp{userWallpaperTex};
    bool hasUserWallpaper = false;
    void clearUserWallpaper() {
        hasUserWallpaper = false;
        userWallpaperTex = sf::Texture();
        userWallpaperSp = sf::Sprite(userWallpaperTex);
    }
    bool loadUserWallpaperFromImage(const sf::Image &srcImg) {
        if (srcImg.getSize().x == 0 || srcImg.getSize().y == 0) {
            clearUserWallpaper();
            return false;
        }
        constexpr float bgParallaxFactor = 0.60f;
        float maxShiftX = cfg.parallax_enabled ? (std::ceil((totalW / 2.0f) / K_PARA) + 4.0f) : 0.0f;
        float maxShiftY = cfg.parallax_enabled ? (std::ceil((totalH / 2.0f) / K_PARA) + 4.0f) : 0.0f;
        unsigned int targetW = static_cast<unsigned int>(totalW + maxShiftX * 2.0f * bgParallaxFactor);
        unsigned int targetH = static_cast<unsigned int>(totalH + maxShiftY * 2.0f * bgParallaxFactor);
        sf::Texture tempTex;
        if (!tempTex.loadFromImage(srcImg))
            return false;
        tempTex.setSmooth(true);
        sf::RenderTexture baker;
        if (!baker.resize({targetW, targetH}))
            return false;
        baker.clear(sf::Color::Transparent);
        sf::Sprite tempSp(tempTex);
        sf::Vector2u imgSz = tempTex.getSize();
        float scaleX = static_cast<float>(targetW) / static_cast<float>(imgSz.x);
        float scaleY = static_cast<float>(targetH) / static_cast<float>(imgSz.y);
        float scale = std::max(scaleX, scaleY);
        tempSp.setScale({scale, scale});
        tempSp.setOrigin({imgSz.x * 0.5f, imgSz.y * 0.5f});
        tempSp.setPosition({targetW * 0.5f, targetH * 0.5f});
        baker.draw(tempSp, sf::BlendNone);
        baker.display();
        userWallpaperTex = baker.getTexture();
        userWallpaperTex.setSmooth(true);
        userWallpaperSp.setTexture(userWallpaperTex, true);
        userWallpaperSp.setOrigin({targetW * 0.5f, targetH * 0.5f});
        hasUserWallpaper = true;
        return true;
    }
    bool loadUserWallpaper(const fs::path &path) {
        sf::Image srcImg;
        if (path.empty() || !srcImg.loadFromFile(path)) {
            clearUserWallpaper();
            return false;
        }
        return loadUserWallpaperFromImage(srcImg);
    }
    sf::Vector2f parallaxOffset{0.f, 0.f};
    sf::Vector2f targetParallax{0.f, 0.f};
    sf::Vector2f smoothTargetParallax{0.f, 0.f};
    sf::Vector2f parallaxVel{0.f, 0.f};
    float lastHue = 0.0f;
    float currentBgHue = 0.f, internalTime = 0.f;
    sf::Color currentRuntimeBgColor;
    float targetBgHue = 0.0f;
    void generateCellAtlas() {
        int safeRes = std::max(4, cfg.res);
        unsigned int aS = static_cast<unsigned int>(safeRes) + 4;
        if (cellAtlasRT.getTexture().getSize().x != aS * 2) {
            if (!cellAtlasRT.resize({aS * 2, aS}))
                return;
            cellAtlasRT.setSmooth(true);
        }
        sf::VertexArray canvas(sf::PrimitiveType::TriangleStrip, 4);
        cellShader.setUniform("size", sf::Vector2f((float)aS, (float)aS));
        cellShader.setUniform("round", (float)cfg.round);
        cellShader.setUniform("bevel", (float)cfg.bevel_ratio);
        cellShader.setUniform("convex_power", (float)cfg.convex_power);
        cellAtlasRT.clear(sf::Color::Transparent);
        sf::RenderStates states;
        states.shader = &cellShader;
        states.blendMode = sf::BlendNone;
        canvas[0].position = {0.f, 0.f};
        canvas[0].texCoords = {0.f, 0.f};
        canvas[1].position = {(float)aS, 0.f};
        canvas[1].texCoords = {1.f, 0.f};
        canvas[2].position = {0.f, (float)aS};
        canvas[2].texCoords = {0.f, 1.f};
        canvas[3].position = {(float)aS, (float)aS};
        canvas[3].texCoords = {1.f, 1.f};
        cellAtlasRT.draw(canvas, states);
        cellShader.setUniform("bevel", 0.0f);
        cellShader.setUniform("convex_power", 0.0f);
        for (size_t i = 0; i < 4; i++)
            canvas[i].position.x += (float)aS;
        cellAtlasRT.draw(canvas, states);
        cellShader.setUniform("bevel", (float)cfg.bevel_ratio);
        cellShader.setUniform("convex_power", (float)cfg.convex_power);
        cellAtlasRT.display();
    }
    sf::Color adj(sf::Color c, int a) {
        return sf::Color(static_cast<uint8_t>(std::clamp(static_cast<int>(c.r) + a, 0, 255)),
                         static_cast<uint8_t>(std::clamp(static_cast<int>(c.g) + a, 0, 255)),
                         static_cast<uint8_t>(std::clamp(static_cast<int>(c.b) + a, 0, 255)), c.a);
    }
    sf::Vector2f getCameraOffset() const {
        float t = internalTime;
        if (!std::isfinite(t))
            return parallaxOffset;
        return {fastSin(t * 0.4f) * 6.f + parallaxOffset.x, fastCos(t * 0.3f) * 4.f + parallaxOffset.y};
    }
    void saveWorldState() {
        if (!cfg.save_world)
            return;
        std::ofstream f(get_cfg_path("world.dat"), std::ios::binary);
        if (!f.is_open())
            return;
        f.write(reinterpret_cast<const char *>(&cols), sizeof(cols));
        f.write(reinterpret_cast<const char *>(&rows), sizeof(rows));
        uint32_t aliveCount = 0;
        for (int8_t a : aliveMap)
            if (a)
                aliveCount++;
        f.write(reinterpret_cast<const char *>(&aliveCount), sizeof(aliveCount));
        uint8_t pFlag = cfg.parallax_enabled ? 1 : 0;
        f.write(reinterpret_cast<const char *>(&pFlag), sizeof(pFlag));
        f.write(reinterpret_cast<const char *>(&tidCounter), sizeof(tidCounter));
        uint32_t safeLimit = static_cast<uint32_t>(std::min(static_cast<size_t>(tidCounter), teamColors.size()));
        f.write(reinterpret_cast<const char *>(&safeLimit), sizeof(safeLimit));
        for (size_t i = 0; i < safeLimit; i++) {
            sf::Color c = teamColors[i];
            f.write(reinterpret_cast<const char *>(&c.r), 1);
            f.write(reinterpret_cast<const char *>(&c.g), 1);
            f.write(reinterpret_cast<const char *>(&c.b), 1);
            f.write(reinterpret_cast<const char *>(&c.a), 1);
        }
        size_t mapsSize = std::min({aliveMap.size(), teamMap.size(), birthMap.size()});
        for (size_t i = 0; i < mapsSize; i++) {
            if (aliveMap[i]) {
                uint32_t safeIdx = static_cast<uint32_t>(i);
                f.write(reinterpret_cast<const char *>(&safeIdx), sizeof(safeIdx));
                f.write(reinterpret_cast<const char *>(&teamMap[i]), sizeof(teamMap[i]));
                f.write(reinterpret_cast<const char *>(&birthMap[i]), sizeof(birthMap[i]));
            }
        }
        LOG_INFO("Engine", "Saved world state (" << aliveCount << " alive cells, " << tidCounter - 1 << " teams).");
    }
    bool loadWorldState() {
        if (!cfg.save_world)
            return false;
        std::ifstream f(get_cfg_path("world.dat"), std::ios::binary);
        if (!f.is_open())
            return false;
        int savedCols = 0, savedRows = 0;
        if (!f.read(reinterpret_cast<char *>(&savedCols), sizeof(savedCols)) ||
            !f.read(reinterpret_cast<char *>(&savedRows), sizeof(savedRows))) {
            f.close();
            return false;
        }
        if (savedCols != cols || savedRows != rows) {
            f.close();
            return false;
        }
        uint32_t aliveCount = 0;
        if (!f.read(reinterpret_cast<char *>(&aliveCount), sizeof(aliveCount))) {
            f.close();
            return false;
        }
        if (aliveCount == 0 || aliveCount > aliveMap.size()) {
            f.close();
            return false;
        }
        uint8_t pFlag = 0;
        if (!f.read(reinterpret_cast<char *>(&pFlag), sizeof(pFlag))) {
            f.close();
            return false;
        }
        cfg.parallax_enabled = (pFlag == 1);
        if (!f.read(reinterpret_cast<char *>(&tidCounter), sizeof(tidCounter))) {
            f.close();
            return false;
        }
        if (tidCounter <= 0 || tidCounter > 100000) {
            f.close();
            return false;
        }
        ensureTeamCapacity(tidCounter);
        if (teamColors.size() < static_cast<size_t>(tidCounter)) {
            f.close();
            return false;
        }
        uint32_t savedColorsCount32 = 0;
        if (!f.read(reinterpret_cast<char *>(&savedColorsCount32), sizeof(savedColorsCount32))) {
            f.close();
            return false;
        }
        size_t savedColorsCount = static_cast<size_t>(savedColorsCount32);
        if (savedColorsCount > teamColors.size()) {
            savedColorsCount = teamColors.size();
        }
        for (size_t i = 0; i < savedColorsCount; i++) {
            uint8_t r, g, b, a;
            if (!f.read(reinterpret_cast<char *>(&r), 1) || !f.read(reinterpret_cast<char *>(&g), 1) ||
                !f.read(reinterpret_cast<char *>(&b), 1) || !f.read(reinterpret_cast<char *>(&a), 1)) {
                f.close();
                return false;
            }
            if (i < teamColors.size()) {
                teamColors[i] = sf::Color(r, g, b, a);
            }
        }
        aliveMap.assign(aliveMap.size(), 0);
        teamMap.assign(teamMap.size(), 0);
        birthMap.assign(birthMap.size(), 0);
        nextActiveCells.clear();
        std::vector<int> counts(teamColors.size(), 0);
        for (uint32_t i = 0; i < aliveCount; i++) {
            int idx_l;
            int32_t team;
            int64_t birth;
            if (!f.read(reinterpret_cast<char *>(&idx_l), sizeof(idx_l)) ||
                !f.read(reinterpret_cast<char *>(&team), sizeof(team)) ||
                !f.read(reinterpret_cast<char *>(&birth), sizeof(birth))) {
                f.close();
                return false;
            }
            if (idx_l >= 0 && static_cast<size_t>(idx_l) < aliveMap.size() &&
                static_cast<size_t>(idx_l) < teamMap.size() && static_cast<size_t>(idx_l) < birthMap.size() &&
                team >= 0 && static_cast<size_t>(team) < teamColors.size()) {
                aliveMap[idx_l] = 1;
                teamMap[idx_l] = team;
                birthMap[idx_l] = birth;
                if (team > 0)
                    counts[team]++;
                markActive(idx_l);
            }
        }
        f.close();
        int maxP = 0, domT = -1;
        for (int i = 1; i < tidCounter; i++) {
            if (counts[i] > maxP) {
                maxP = counts[i];
                domT = i;
            }
        }
        if (domT != -1 && static_cast<size_t>(domT) < teamColors.size()) {
            currentBgHue = getH(teamColors[domT]);
        }
        currentRuntimeBgColor = fromHSV(currentBgHue, cfg.bgSaturation / 100.f, cfg.bgValue / 100.f);
        updateColorCache();
        LOG_INFO("Engine",
                 "Restored saved world state (" << aliveCount << " alive cells, " << tidCounter - 1 << " teams).");
        return aliveCount > 0;
    }
    void initRenderBuffers(int w, int h) {
        totalW = std::max(1, w);
        totalH = std::max(1, h);
        auto initPosQuadVB = [](sf::VertexBuffer &vb, float qw, float qh) {
            sf::Vertex q[6];
            q[0].position = {0.f, 0.f};
            q[1].position = {qw, 0.f};
            q[2].position = {qw, qh};
            q[3].position = {0.f, 0.f};
            q[4].position = {qw, qh};
            q[5].position = {0.f, qh};
            if (vb.getVertexCount() == 6 || vb.create(6)) {
                static_cast<void>(vb.update(q));
            }
        };
        initPosQuadVB(vigVB, static_cast<float>(totalW), static_cast<float>(totalH));
        initPosQuadVB(raysVB, static_cast<float>(totalW), static_cast<float>(totalH));
        if (vLoaded) {
            vignetteShader.setUniform("u_invResolution", sf::Glsl::Vec2(1.0f / static_cast<float>(totalW),
                                                                        1.0f / static_cast<float>(totalH)));
        }
        unsigned int rt2W = std::max(1u, static_cast<unsigned int>(totalW / 4u));
        unsigned int rt2H = std::max(1u, static_cast<unsigned int>(totalH / 4u));
        if (!rt2.resize({rt2W, rt2H})) {
            LOG_ERROR("Render", "Failed to resize rt2 RenderTexture target.");
        }
        rt2.setSmooth(true);
        rt2.display();
        if (cfg.lenses) {
            if (!postProcessRT.resize({static_cast<unsigned int>(totalW), static_cast<unsigned int>(totalH)})) {
                LOG_ERROR("Render", "Failed to resize postProcessRT target.");
            }
            postProcessRT.setSmooth(true);
            postProcessRT.clear(sf::Color::Transparent);
            postProcessRT.display();
        }
        auto initTexQuadVB = [](sf::VertexBuffer &vb, float qw, float qh, float tw, float th) {
            sf::Vertex q[6];
            q[0].position = {0.f, 0.f};
            q[0].texCoords = {0.f, 0.f};
            q[1].position = {qw, 0.f};
            q[1].texCoords = {tw, 0.f};
            q[2].position = {qw, qh};
            q[2].texCoords = {tw, th};
            q[3].position = {0.f, 0.f};
            q[3].texCoords = {0.f, 0.f};
            q[4].position = {qw, qh};
            q[4].texCoords = {tw, th};
            q[5].position = {0.f, qh};
            q[5].texCoords = {0.f, th};
            if (vb.getVertexCount() == 6 || vb.create(6)) {
                static_cast<void>(vb.update(q));
            }
        };
        initTexQuadVB(sceneQuadVB, static_cast<float>(totalW), static_cast<float>(totalH),
                      static_cast<float>(rt2.getSize().x), static_cast<float>(rt2.getSize().y));
        initTexQuadVB(screenQuadVB, static_cast<float>(totalW), static_cast<float>(totalH), static_cast<float>(totalW),
                      static_cast<float>(totalH));
        size_t calculatedLimit = static_cast<size_t>((totalW * totalH) / 500);
        MAX_PARTICLES = std::clamp(calculatedLimit, static_cast<size_t>(500), static_cast<size_t>(25000));
        if (particlesCPU.size() != MAX_PARTICLES * 6) {
            particlesCPU.assign(MAX_PARTICLES * 6, sf::Vertex{});
            for (auto &v : particlesCPU) {
                v.texCoords = {0.0f, 0.0f};
            }
            if (particlesVB.create(MAX_PARTICLES * 6)) {
                particlesVB.setPrimitiveType(sf::PrimitiveType::Triangles);
                particlesVB.setUsage(sf::VertexBuffer::Usage::Dynamic);
            }
        }
    }
    void resizeCanvas(int newW, int newH) {
        initRenderBuffers(newW, newH);
        if (hasUserWallpaper && !cfg.bg_image_path.empty()) {
            loadUserWallpaper(fs::path(cfg.bg_image_path));
        }
        restart(true, false);
    }
    SyncedLifeEngine(int w, int h) : totalW(w), totalH(h) {
        tidCounter = 1;
        ensureTeamCapacity(4100);
        for (int i = 0; i < 1024; i++) {
            sinTable[i] = std::sin(i * 6.2831853f / 1024.f);
        }
        if (sf::Shader::isAvailable()) {
            bool allLoaded = true;
            if (!cellShader.loadFromMemory(std::string(cellShaderCode), sf::Shader::Type::Fragment)) {
                LOG_ERROR("Shader", "Failed to compile cellShader fragment source.");
                allLoaded = false;
            }
            if (!fastCellShader.loadFromMemory(std::string(fastCellShaderCode), sf::Shader::Type::Fragment)) {
                LOG_ERROR("Shader", "Failed to compile fastCellShader fragment source.");
                allLoaded = false;
            }
            if (!raysShader.loadFromMemory(std::string(raysShaderCode), sf::Shader::Type::Fragment)) {
                LOG_ERROR("Shader", "Failed to compile raysShader fragment source.");
                allLoaded = false;
            }
            if (!shDown.loadFromMemory(std::string(downSrc), sf::Shader::Type::Fragment)) {
                LOG_ERROR("Shader", "Failed to compile shDown (Bloom Downsample) fragment source.");
                allLoaded = false;
            }
            if (!shUp.loadFromMemory(std::string(upSrc), sf::Shader::Type::Fragment)) {
                LOG_ERROR("Shader", "Failed to compile shUp (Bloom Upsample) fragment source.");
                allLoaded = false;
            }
            if (!shUpChrom.loadFromMemory(std::string(upSrcChrom), sf::Shader::Type::Fragment)) {
                LOG_ERROR("Shader", "Failed to compile shUpChrom (Chromatic Upsample) fragment source.");
                allLoaded = false;
            }
            if (vignetteShader.loadFromMemory(std::string(vignetteShaderCode), sf::Shader::Type::Fragment)) {
                vLoaded = true;
            } else {
                LOG_WARN("Shader", "Failed to compile vignetteShader fragment source.");
            }
            if (!glowInertiaShader.loadFromMemory(std::string(glowInertiaShaderCode), sf::Shader::Type::Fragment)) {
                LOG_ERROR("Shader", "Failed to compile glowInertiaShader fragment source.");
                allLoaded = false;
            }
            if (!lensShader.loadFromMemory(std::string(lensShaderCode), sf::Shader::Type::Fragment)) {
                LOG_ERROR("Shader", "Failed to compile lensShader fragment source.");
            }
            if (glitchShader.loadFromMemory(std::string(glitchShaderCode), sf::Shader::Type::Fragment)) {
                glitchLoaded = true;
            } else {
                LOG_WARN("Shader", "Failed to compile glitchShader fragment source.");
            }
            glitchCells.reserve(2500);
            glitchVerts.reserve(2500 * 6);
            if (!allLoaded) {
                LOG_ERROR("Shader", "Critical shader compilation failure. Exiting...");
                sf::err().flush();
                ExitProcess(1);
            }
        }
        if (glitchVB.create(2500 * 6)) {
            glitchVB.setPrimitiveType(sf::PrimitiveType::Triangles);
            glitchVB.setUsage(sf::VertexBuffer::Usage::Dynamic);
        }
        loadConfig();
        initRenderBuffers(w, h);
        size_t initialV = 1000000;
        if (!mainVB.create(initialV)) {
            LOG_ERROR("Render", "Failed to allocate GPU memory for main dynamic VertexBuffer.");
        }
        mainVB.setPrimitiveType(sf::PrimitiveType::Triangles);
        mainVB.setUsage(sf::VertexBuffer::Usage::Dynamic);
        vertexCPU.resize(initialV);
        size_t initialStaticV = 200000;
        if (!staticVB.create(initialStaticV)) {
            LOG_ERROR("Render", "Failed to allocate GPU memory for static VertexBuffer layer.");
        }
        staticVB.setPrimitiveType(sf::PrimitiveType::Triangles);
        staticVB.setUsage(sf::VertexBuffer::Usage::Dynamic);
        staticVertexCPU.resize(initialStaticV);
        teamVotes.resize(4100, 0);
        teamVotesGen.resize(4100, 0);
        teamPops.resize(4100, 0);
        teamLocs.resize(4100, -1);
        aL_buf.reserve(64);
        changes.reserve(10000);
        ext.reserve(60000);
        localAnim.reserve(5000);
        simdParticles.clear();
        simdParticles.posX.reserve(MAX_PARTICLES);
        simdParticles.posY.reserve(MAX_PARTICLES);
        simdParticles.velX.reserve(MAX_PARTICLES);
        simdParticles.velY.reserve(MAX_PARTICLES);
        simdParticles.phase.reserve(MAX_PARTICLES);
        simdParticles.life.reserve(MAX_PARTICLES);
        simdParticles.color.reserve(MAX_PARTICLES);
        simdParticles.type.reserve(MAX_PARTICLES);
        if (lensBoxVB.create(6)) {
            lensBoxVB.setPrimitiveType(sf::PrimitiveType::Triangles);
            lensBoxVB.setUsage(sf::VertexBuffer::Usage::Dynamic);
        }
        glowWeightsNeedUpdate = true;
        restart(true, false);
    }
    void ensureTeamCapacity(int id) {
        if (id < 0)
            return;
        if (static_cast<size_t>(id) >= teamColors.size()) {
            size_t n = static_cast<size_t>(id) + 500;
            teamColors.resize(n, sf::Color::Black);
            colorCache.resize(n);
            teamActiveGen.resize(n, 0);
            teamHistory.resize(n);
            teamStasisCount.resize(n, 0);
            teamVotes.resize(n, 0);
            teamVotesGen.resize(n, 0);
            teamPops.resize(n, 0);
            teamLocs.resize(n, -1);
        }
    }
    float getH(sf::Color c) {
        float r = c.r / 255.f, g = c.g / 255.f, b = c.b / 255.f;
        float mx = std::max({r, g, b}), mn = std::min({r, g, b}), d = mx - mn;
        if (d < 0.001f)
            return 0.f;
        float h = (mx == r) ? (g - b) / d + (g < b ? 6.f : 0.f) : (mx == g) ? (b - r) / d + 2.f : (r - g) / d + 4.f;
        return h / 6.f;
    }
    float getBestUniqueHue(const std::vector<int> &active) {
        std::vector<float> usedHues;
        usedHues.reserve(active.size() + 1);
        for (int id : active) {
            if (id > 0 && static_cast<size_t>(id) < teamColors.size()) {
                usedHues.push_back(getH(teamColors[id]));
            }
        }
        usedHues.push_back(currentBgHue);
        float bestH = std::fmod(lastHue + 0.618033f, 1.0f);
        float maxMinDist = -1.0f;
        std::uniform_real_distribution<float> d(0.f, 1.f);
        for (int i = 0; i < 50; i++) {
            float candidate = (i == 0) ? bestH : d(gen);
            float minDist = 2.0f;
            for (float h : usedHues) {
                float diff = std::abs(candidate - h);
                if (diff > 0.5f)
                    diff = 1.0f - diff;
                if (diff < minDist)
                    minDist = diff;
            }
            if (minDist > maxMinDist) {
                maxMinDist = minDist;
                bestH = candidate;
            }
            if (maxMinDist > 0.12f)
                break;
        }
        return lastHue = bestH;
    }
    void collectGarbageTeams() {
        if (tidCounter <= 2 || currentGen <= 100)
            return;
        if (garbageFreeBuf.size() < static_cast<size_t>(tidCounter))
            garbageFreeBuf.resize(tidCounter, 0);
        std::fill(garbageFreeBuf.begin(), garbageFreeBuf.begin() + tidCounter, 0);
        for (int id : freeTeamIDs) {
            if (id >= 0 && id < tidCounter)
                garbageFreeBuf[id] = 1;
        }
        uint32_t staleThreshold = currentGen - 100;
        for (int t = 2; t < tidCounter; ++t) {
            if (static_cast<size_t>(t) < teamActiveGen.size() && teamActiveGen[t] < staleThreshold) {
                if (!garbageFreeBuf[t]) {
                    freeTeamIDs.push_back(t);
                    if (static_cast<size_t>(t) < teamHistory.size())
                        teamHistory[t].clear();
                    if (static_cast<size_t>(t) < teamStasisCount.size())
                        teamStasisCount[t] = 0;
                    garbageFreeBuf[t] = 1;
                }
            }
        }
    }
    void markActive(int idx_l) {
        if (idx_l < 0 || static_cast<size_t>(idx_l) >= aliveMap.size())
            return;
        if (cellGenList[idx_l] != currentGen) {
            cellGenList[idx_l] = currentGen;
            nextActiveCells.push_back(idx_l);
        }
        int cx = idx_l % cols;
        int cy = idx_l / cols;
        int y_u = (cy == 0 ? rows - 1 : cy - 1) * cols;
        int y_s = cy * cols;
        int y_d = (cy == rows - 1 ? 0 : cy + 1) * cols;
        int x_l = (cx == 0 ? cols - 1 : cx - 1);
        int x_r = (cx == cols - 1 ? 0 : cx + 1);
        const size_t nb[8] = {static_cast<size_t>(y_u + x_l), static_cast<size_t>(y_u + cx),
                              static_cast<size_t>(y_u + x_r), static_cast<size_t>(y_s + x_l),
                              static_cast<size_t>(y_s + x_r), static_cast<size_t>(y_d + x_l),
                              static_cast<size_t>(y_d + cx),  static_cast<size_t>(y_d + x_r)};
        for (int k = 0; k < 8; k++) {
            size_t nI = nb[k];
            if (nI < cellGenList.size() && cellGenList[nI] != currentGen) {
                cellGenList[nI] = currentGen;
                nextActiveCells.push_back(static_cast<int>(nI));
            }
        }
    }
    void updateColorCache() {
        ensureTeamCapacity(tidCounter);
        int safeLimit = std::min(tidCounter, static_cast<int>(teamColors.size()));
        for (int i = 0; i < safeLimit; i++) {
            sf::Color c = teamColors[i];
            if (c == sf::Color::Black && i > 0) {
                colorCache[i] = {sf::Color::Black, 0, sf::Color::Black, sf::Color::Black};
                continue;
            }
            c.a = 255;
            colorCache[i] = {c, c.toInteger(), adj(c, cfg.convex_power), adj(c, -cfg.convex_power)};
        }
    }
    void restart(bool keepColors = false, bool forceReset = false) {
        int oldCols = cols;
        int oldRows = rows;
        int oldRes = std::max(1, cfg.res);
        struct TempCell {
            int x, y, team;
            int64_t birth;
        };
        std::vector<TempCell> oldCells;
        if (keepColors && !aliveMap.empty() && oldCols > 0 && oldRows > 0) {
            for (int y = 0; y < oldRows; ++y) {
                size_t rowOff = (size_t)y * oldCols;
                for (int x = 0; x < oldCols; ++x) {
                    size_t idx_l = rowOff + x;
                    if (idx_l < aliveMap.size() && aliveMap[idx_l]) {
                        oldCells.push_back({x, y, teamMap[idx_l], birthMap[idx_l]});
                    }
                }
            }
        }
        int r = std::max(1, cfg.res);
        int padX = 2;
        int padY = 2;
        if (cfg.parallax_enabled) {
            float maxShiftX = (totalW / 2.0f) / K_PARA;
            float maxShiftY = (totalH / 2.0f) / K_PARA;
            padX = static_cast<int>(std::ceil(maxShiftX / r)) + 2;
            padY = static_cast<int>(std::ceil(maxShiftY / r)) + 2;
        }
        cachedPadX = static_cast<float>(padX);
        cachedPadY = static_cast<float>(padY);
        currentPadF = cachedPadX * static_cast<float>(r);
        int newCols = (totalW / r) + (static_cast<int>(cachedPadX) * 2);
        int newRows = (totalH / r) + (static_cast<int>(cachedPadY) * 2);
        size_t sz = static_cast<size_t>(newCols) * newRows;
        cols = newCols;
        rows = newRows;
        if (aliveMap.size() == sz) {
            std::fill(aliveMap.begin(), aliveMap.end(), 0);
            std::fill(teamMap.begin(), teamMap.end(), 0);
            std::fill(birthMap.begin(), birthMap.end(), 0);
            std::fill(cellGenList.begin(), cellGenList.end(), 0);
            std::fill(extGenList.begin(), extGenList.end(), 0);
        } else {
            aliveMap.assign(sz, 0);
            teamMap.assign(sz, 0);
            birthMap.assign(sz, 0);
            cellGenList.assign(sz, 0);
            extGenList.assign(sz, 0);
        }
        fadeStates.assign(sz, {0, -1});
        spawnStates.assign(sz, {0, -1});
        activeCells.clear();
        nextActiveCells.clear();
        localAnim.clear();
        activeCells.reserve(sz);
        nextActiveCells.reserve(sz);
        for (int i = 0; i < static_cast<int>(sz); i++)
            activeCells.push_back(i);
        ensureTeamCapacity(4100);
        size_t cap = teamColors.size();
        teamVotes.resize(cap, 0);
        teamVotesGen.resize(cap, 0);
        teamPops.resize(cap, 0);
        teamLocs.resize(cap, -1);
        std::fill(teamActiveGen.begin(), teamActiveGen.end(), 0);
        for (auto &h : teamHistory)
            h.clear();
        std::fill(teamStasisCount.begin(), teamStasisCount.end(), 0);
        preX.assign(cols, 0.f);
        preY.assign(rows, 0.f);
        float rF = static_cast<float>(r);
        for (int x = 0; x < cols; x++)
            preX[x] = (static_cast<float>(x) - cachedPadX) * rF;
        for (int y = 0; y < rows; y++)
            preY[y] = (static_cast<float>(y) - cachedPadY) * rF;
        if (!keepColors) {
            tidCounter = 1;
            freeTeamIDs.clear();
            lastHue = std::uniform_real_distribution<float>(0.f, 1.f)(gen);
            currentBgHue = lastHue;
            targetBgHue = lastHue;
            currentRuntimeBgColor = fromHSV(currentBgHue, cfg.bgSaturation / 100.f, cfg.bgValue / 100.f);
            std::fill(teamColors.begin(), teamColors.end(), sf::Color::Black);
            ensureTeamCapacity(1);
        }
        currentGen = 1;
        if (keepColors && !oldCells.empty()) {
            int64_t now = globalClock.getElapsedTime().asMilliseconds();
            float ratio = static_cast<float>(oldRes) / static_cast<float>(r);
            nextActiveCells.clear();
            float oldCenterX = static_cast<float>(oldCols) * 0.5f;
            float oldCenterY = static_cast<float>(oldRows) * 0.5f;
            float newCenterX = static_cast<float>(cols) * 0.5f;
            float newCenterY = static_cast<float>(rows) * 0.5f;
            for (const auto &cell : oldCells) {
                float deltaX = static_cast<float>(cell.x) - oldCenterX;
                float deltaY = static_cast<float>(cell.y) - oldCenterY;
                int nx = static_cast<int>(std::round(newCenterX + deltaX * ratio));
                int ny = static_cast<int>(std::round(newCenterY + deltaY * ratio));
                int fillSize = (ratio > 1.0f) ? static_cast<int>(std::ceil(ratio)) : 1;
                for (int dy = 0; dy < fillSize; ++dy) {
                    for (int dx = 0; dx < fillSize; ++dx) {
                        int tx = nx + dx;
                        int ty = ny + dy;
                        if (tx >= 0 && tx < cols && ty >= 0 && ty < rows) {
                            size_t nIdx = (size_t)ty * cols + tx;
                            if (nIdx < aliveMap.size()) {
                                aliveMap[nIdx] = 1;
                                teamMap[nIdx] = cell.team;
                                birthMap[nIdx] = (cell.birth > 0) ? cell.birth : now;
                                markActive(static_cast<int>(nIdx));
                            }
                        }
                    }
                }
            }
            activeCells = nextActiveCells;
        } else if (!forceReset && cfg.save_world && loadWorldState()) {
            activeCells = nextActiveCells;
        } else {
            int mX = cols / 5, mY = rows / 5;
            int safeX = std::clamp(mX + static_cast<int>(gen() % std::max(1, cols - 2 * mX)), 0, cols - 1);
            int safeY = std::clamp(mY + static_cast<int>(gen() % std::max(1, rows - 2 * mY)), 0, rows - 1);
            spawnCluster(safeX, safeY, 0);
            LOG_INFO("Engine", "Initialized fresh simulation cluster at grid (" << safeX << ", " << safeY << ").");
            activeCells = nextActiveCells;
            if (tidCounter > 1 && !teamColors.empty()) {
                targetBgHue = getH(teamColors[1]);
                currentBgHue = targetBgHue;
                currentRuntimeBgColor = fromHSV(currentBgHue, cfg.bgSaturation / 100.f, cfg.bgValue / 100.f);
            }
        }
        unsigned int tW = static_cast<unsigned int>(totalW) + static_cast<unsigned int>(currentPadF * 2.f);
        unsigned int tH = static_cast<unsigned int>(totalH) + static_cast<unsigned int>(currentPadF * 2.f);
        if (mips.size() < 4) {
            mips.resize(4);
        }
        for (int i = 0; i < 4; i++) {
            unsigned int resW = (i == 0) ? tW : (i == 1) ? tW / 4 : tW / (4 * (1 << (i - 1)));
            unsigned int resH = (i == 0) ? tH : (i == 1) ? tH / 4 : tH / (4 * (1 << (i - 1)));
            (void)mips[i].resize({std::max(1u, resW), std::max(1u, resH)});
            mips[i].setSmooth(true);
            mips[i].display();
        }
        unsigned int glowW = std::max(1u, tW / 4);
        unsigned int glowH = std::max(1u, tH / 4);
        (void)prevGlowRT.resize({glowW, glowH});
        prevGlowRT.setSmooth(true);
        prevGlowRT.clear(sf::Color::Transparent);
        prevGlowRT.display();
        (void)prevGlowRT2.resize({glowW, glowH});
        prevGlowRT2.setSmooth(true);
        prevGlowRT2.clear(sf::Color::Transparent);
        prevGlowRT2.display();
        if (mips.size() > 1) {
            sf::Vector2f m1Sz = static_cast<sf::Vector2f>(mips[1].getSize());
            sf::Vertex q[6];
            q[0].position = {0.f, 0.f};
            q[0].texCoords = {0.f, 0.f};
            q[1].position = {m1Sz.x, 0.f};
            q[1].texCoords = {m1Sz.x, 0.f};
            q[2].position = {m1Sz.x, m1Sz.y};
            q[2].texCoords = {m1Sz.x, m1Sz.y};
            q[3].position = {0.f, 0.f};
            q[3].texCoords = {0.f, 0.f};
            q[4].position = {m1Sz.x, m1Sz.y};
            q[4].texCoords = {m1Sz.x, m1Sz.y};
            q[5].position = {0.f, m1Sz.y};
            q[5].texCoords = {0.f, m1Sz.y};
            if (bloomQuadVB.getVertexCount() == 6 || bloomQuadVB.create(6)) {
                static_cast<void>(bloomQuadVB.update(q));
            }
        }
        generateCellAtlas();
        if (!keepColors) {
            simdParticles.clear();
            spawnLenses.clear();
            glitchCells.clear();
        }
        activeAnimations = 100;
        needsResort = true;
        glowWeightsNeedUpdate = true;
        worldChanged = true;
        staticBufferNeedsUpdate = true;
    }
    void spawnCluster(int tx, int ty, int prnt) {
        std::uniform_real_distribution<float> d(0.f, 1.f);
        int64_t now = globalClock.getElapsedTime().asMilliseconds();
        int activeTeamsCount = 0;
        size_t limit = std::min(static_cast<size_t>(tidCounter), teamActiveGen.size());
        for (size_t t = 1; t < limit; t++) {
            if (teamActiveGen[t] >= currentGen - 1) {
                activeTeamsCount++;
            }
        }
        bool limitAllowsNewTeam = (cfg.max_teams == 0) || (activeTeamsCount < cfg.max_teams);
        float roll = d(gen);
        int divisor = std::max(1, activeTeamsCount);
        float chance = (cfg.mutation_chance / 100.f) / static_cast<float>(divisor);
        bool forceNew = (tidCounter == 1) || (limitAllowsNewTeam && (roll < chance));
        int id;
        if (forceNew) {
            if (!freeTeamIDs.empty()) {
                id = freeTeamIDs.back();
                freeTeamIDs.pop_back();
            } else {
                id = tidCounter++;
            }
            ensureTeamCapacity(id);
            for (int dy = -2; dy <= 2; dy++) {
                int ny = ty + dy;
                if (ny >= rows)
                    ny -= rows;
                else if (ny < 0)
                    ny += rows;
                size_t rowOffset = static_cast<size_t>(ny) * cols;
                for (int dx = -2; dx <= 2; dx++) {
                    if (std::abs(dx) == 2 && std::abs(dy) == 2)
                        continue;
                    int nx = tx + dx;
                    if (nx >= cols)
                        nx -= cols;
                    else if (nx < 0)
                        nx += cols;
                    size_t ix = rowOffset + nx;
                    if (ix < aliveMap.size()) {
                        if (aliveMap[ix]) {
                            aliveMap[ix] = 0;
                            teamMap[ix] = 0;
                            markActive(static_cast<int>(ix));
                        }
                        if (ix < spawnStates.size())
                            spawnStates[ix].startTimeMs = -1;
                    }
                }
            }
            activeIDs.clear();
            for (int t = 1; t < id; t++) {
                if (static_cast<size_t>(t) < teamActiveGen.size() && teamActiveGen[t] >= currentGen - 1) {
                    activeIDs.push_back(t);
                }
            }
            if (id == 1)
                lastHue = std::fmod(lastHue + std::uniform_real_distribution<float>(-0.2f, 0.2f)(gen) + 1.0f, 1.0f);
            else
                lastHue = getBestUniqueHue(activeIDs);
            teamColors[id] = fromHSV(lastHue, std::uniform_real_distribution<float>(0.7f, 1.0f)(gen),
                                     std::uniform_real_distribution<float>(0.7f, 1.0f)(gen));
            sf::Color c = teamColors[id];
            colorCache[id] = {c, c.toInteger(), adj(c, cfg.convex_power), adj(c, -cfg.convex_power)};
        } else {
            id = (prnt > 0) ? prnt : (tidCounter - 1);
            if (id <= 0)
                id = 1;
            ensureTeamCapacity(id);
        }
        uint32_t randomBits = gen();
        int bitIndex = 0;
        for (int y = -2; y <= 2; y++) {
            int ny = ty + y;
            if (ny >= rows)
                ny -= rows;
            else if (ny < 0)
                ny += rows;
            size_t rowOffset = static_cast<size_t>(ny) * cols;
            for (int x = -2; x <= 2; x++) {
                if (std::abs(x) == 2 && std::abs(y) == 2)
                    continue;
                if ((randomBits >> bitIndex) & 1) {
                    int nx = tx + x;
                    if (nx >= cols)
                        nx -= cols;
                    else if (nx < 0)
                        nx += cols;
                    size_t ix = rowOffset + nx;
                    if (ix < aliveMap.size()) {
                        aliveMap[ix] = 1;
                        teamMap[ix] = id;
                        birthMap[ix] = now;
                        spawnStates[ix].teamId = id;
                        spawnStates[ix].startTimeMs = now;
                        markActive(static_cast<int>(ix));
                    }
                }
                bitIndex++;
            }
        }
        if (tx >= 0 && tx < cols && ty >= 0 && ty < rows && id > 0 && static_cast<size_t>(id) < teamColors.size()) {
            float cx = preX[tx] + cfg.res * 0.5f;
            float cy = preY[ty] + cfg.res * 0.5f;
            if (cfg.lenses) {
                if (spawnLenses.size() >= 16)
                    spawnLenses.erase(spawnLenses.begin());
                spawnLenses.push_back({cx, cy, teamColors[id], teamColors[id], now, forceNew, false});
            }
            if (cfg.lenses && cfg.dust && MAX_PARTICLES > 0) {
                int shardCount = forceNew ? 48 : 26;
                uint32_t pColorPacked = teamColors[id].toInteger();
                float waveDistPx = cfg.res * (forceNew ? 12.0f : 7.0f);
                float waveDurSec = forceNew ? 1.0f : 0.6f;
                float waveSpd = (waveDistPx / waveDurSec) / 5.0f;
                std::uniform_real_distribution<float> distAngle(0.0f, 6.2831853f);
                std::uniform_real_distribution<float> distSpeed(waveSpd * 0.5f, waveSpd * 1.5f);
                std::uniform_real_distribution<float> distLife(0.5f, 1.5f);
                for (int s = 0; s < shardCount; ++s) {
                    float angle = distAngle(gen);
                    float spd = distSpeed(gen);
                    uint8_t pType = (s % 3 == 0) ? 1 : 0;
                    float vx = fastCos(angle) * spd;
                    float vy = fastSin(angle) * spd;
                    float lf = distLife(gen);
                    if (simdParticles.size() < MAX_PARTICLES) {
                        simdParticles.posX.push_back(cx);
                        simdParticles.posY.push_back(cy);
                        simdParticles.velX.push_back(vx);
                        simdParticles.velY.push_back(vy);
                        simdParticles.phase.push_back(angle);
                        simdParticles.life.push_back(lf);
                        simdParticles.color.push_back(pColorPacked);
                        simdParticles.type.push_back(pType);
                    } else {
                        size_t slot = gen() % simdParticles.size();
                        simdParticles.posX[slot] = cx;
                        simdParticles.posY[slot] = cy;
                        simdParticles.velX[slot] = vx;
                        simdParticles.velY[slot] = vy;
                        simdParticles.phase[slot] = angle;
                        simdParticles.life[slot] = lf;
                        simdParticles.color[slot] = pColorPacked;
                        simdParticles.type[slot] = pType;
                    }
                }
            }
        }
    }
    void update() {
        if (aliveMap.empty())
            return;
        if (cfg.speed > 0 && logicClock.getElapsedTime().asMilliseconds() < cfg.speed)
            return;
        logicClock.restart();
        currentGen++;
        if (currentGen == 0) {
            std::fill(cellGenList.begin(), cellGenList.end(), 0);
            currentGen = 1;
        }
        if (teamHistory.size() < static_cast<size_t>(tidCounter)) {
            ensureTeamCapacity(tidCounter);
        }
        aL_buf.clear();
        changes.clear();
        ext.clear();
        size_t mapSize = aliveMap.size();
        changes.reserve(activeCells.size());
        aL_buf.reserve(32);
        int64_t now = globalClock.getElapsedTime().asMilliseconds();
        std::swap(ext, nextActiveCells);
        nextActiveCells.clear();
        nextActiveCells.reserve(ext.size() * 2);
        for (int i : ext) {
            if (i < 0 || static_cast<size_t>(i) >= mapSize)
                continue;
            int cy = i / cols;
            int cx = i - (cy * cols);
            int y_u = (cy == 0 ? rows - 1 : cy - 1);
            int y_d = (cy == rows - 1 ? 0 : cy + 1);
            int x_l = (cx == 0 ? cols - 1 : cx - 1);
            int x_r = (cx == cols - 1 ? 0 : cx + 1);
            size_t rU = static_cast<size_t>(y_u) * cols;
            size_t rS = static_cast<size_t>(cy) * cols;
            size_t rD = static_cast<size_t>(y_d) * cols;
            if ((aliveMap[i] || aliveMap[rU + x_l] || aliveMap[rU + cx] || aliveMap[rU + x_r] || aliveMap[rS + x_l] ||
                 aliveMap[rS + x_r] || aliveMap[rD + x_l] || aliveMap[rD + cx] || aliveMap[rD + x_r]) &&
                cellGenList[i] != currentGen) {
                cellGenList[i] = currentGen;
                nextActiveCells.push_back(i);
            }
        }
        size_t currentCapacity = teamColors.size();
        size_t activeTeamLimit = std::min(static_cast<size_t>(tidCounter), currentCapacity);
        std::memset(teamVotes.data(), 0, activeTeamLimit * sizeof(int));
        std::memset(teamVotesGen.data(), 0, activeTeamLimit * sizeof(uint32_t));
        int f = std::clamp(cfg.aggression, 1, 8), bT = (f < 3) ? 3 : 2, cT = 9 - f;
        int protection = (f < 4) ? 2 : (f < 7) ? 1 : 0;
        int aliveCount = 0, animCount = 0;
        for (int i : activeCells) {
            if (i < 0 || static_cast<size_t>(i) >= mapSize)
                continue;
            int cy = i / cols;
            int cx = i - (cy * cols);
            int y_u = (cy == 0 ? rows - 1 : cy - 1);
            int y_d = (cy == rows - 1 ? 0 : cy + 1);
            int x_l = (cx == 0 ? cols - 1 : cx - 1);
            int x_r = (cx == cols - 1 ? 0 : cx + 1);
            size_t rU = static_cast<size_t>(y_u) * cols;
            size_t rS = static_cast<size_t>(cy) * cols;
            size_t rD = static_cast<size_t>(y_d) * cols;
            const size_t nb[8] = {rU + x_l, rU + cx, rU + x_r, rS + x_l, rS + x_r, rD + x_l, rD + cx, rD + x_r};
            int n = 0, localT[8], localTCount = 0;
            const uint32_t currentVoteMarker = static_cast<uint32_t>(i) + 1;
            int8_t wasA = aliveMap[i];
            int32_t myTeam = teamMap[i];
            bool allSame = true;
            for (int k = 0; k < 8; k++) {
                size_t nI = nb[k];
                if (nI < mapSize && aliveMap[nI]) {
                    n++;
                    int tID = teamMap[nI];
                    if (tID != myTeam)
                        allSame = false;
                    if (tID > 0 && static_cast<size_t>(tID) < teamVotes.size()) {
                        if (teamVotesGen[tID] != currentVoteMarker) {
                            teamVotesGen[tID] = currentVoteMarker;
                            teamVotes[tID] = 0;
                            if (localTCount < 8) {
                                localT[localTCount++] = tID;
                            }
                        }
                        teamVotes[tID]++;
                    }
                } else {
                    allSame = false;
                }
            }
            bool shouldL = wasA ? (n == 2 || n == 3) : (n == 3);
            int nextT = wasA ? myTeam : 0;
            if (wasA && n == 8 && allSame) {
                shouldL = true;
                nextT = myTeam;
            } else if (shouldL) {
                int dT = 0, mV = 0;
                for (int k = 0; k < localTCount; k++) {
                    int tID = localT[k];
                    if (teamVotes[tID] > mV) {
                        mV = teamVotes[tID];
                        dT = tID;
                    }
                }
                if (!wasA) {
                    nextT = (mV >= bT) ? dT : (localTCount == 0 ? 0 : localT[0]);
                    spawnStates[i] = {nextT, now};
                } else if (dT != myTeam && dT != 0 && mV >= cT && mV > (teamVotes[myTeam] + protection)) {
                    nextT = dT;
                    if (spawnStates[i].startTimeMs != -1) {
                        spawnStates[i].teamId = nextT;
                    }
                }
            }
            if (shouldL) {
                aliveCount++;
                if (nextT > 0 && static_cast<size_t>(nextT) < teamActiveGen.size() &&
                    teamActiveGen[nextT] != currentGen) {
                    teamActiveGen[nextT] = currentGen;
                    aL_buf.push_back(nextT);
                }
            } else if (wasA) {
                fadeStates[i] = {myTeam, now};
            }
            if (shouldL || (shouldL != wasA)) {
                markActive(i);
            }
            if (shouldL != wasA || (shouldL && nextT != myTeam)) {
                changes.push_back({i, static_cast<int8_t>(shouldL), nextT});
            }
        }
        for (int i : activeCells) {
            if (i >= 0 && static_cast<size_t>(i) < mapSize) {
                bool isS = (spawnStates[i].startTimeMs != -1 && (now - spawnStates[i].startTimeMs) < (cfg.speed + 100));
                bool isF = (fadeStates[i].startTimeMs != -1 && (now - fadeStates[i].startTimeMs) < (cfg.fade_ms + 100));
                if (!isS)
                    spawnStates[i].startTimeMs = -1;
                if (!isF)
                    fadeStates[i].startTimeMs = -1;
                if (aliveMap[i] || isS || isF)
                    animCount++;
            }
        }
        activeAnimations = animCount;
        static std::vector<std::pair<int, int>> lostCells;
        lostCells.clear();
        size_t totalChanges = changes.size();
        uint32_t passThreshold = (totalChanges > 512) ? static_cast<uint32_t>((512ULL * 256ULL) / totalChanges) : 256u;
        for (const auto &ch : changes) {
            if (ch.idx >= 0 && static_cast<size_t>(ch.idx) < mapSize) {
                int cy = ch.idx / cols;
                int cx = ch.idx - (cy * cols);
                if (aliveMap[ch.idx] && ch.alive && teamMap[ch.idx] != ch.team && teamMap[ch.idx] > 0) {
                    int oldTeam = teamMap[ch.idx];
                    triggerCombatEffect(cx, cy, ch.team, oldTeam, now);
                }
                if (aliveMap[ch.idx] && !ch.alive) {
                    int oldTeam = teamMap[ch.idx];
                    if (oldTeam > 0) {
                        int yu = (cy == 0 ? rows - 1 : cy - 1) * cols;
                        int ys = cy * cols;
                        int yd = (cy == rows - 1 ? 0 : cy + 1) * cols;
                        int xl = (cx == 0 ? cols - 1 : cx - 1);
                        int xr = (cx == cols - 1 ? 0 : cx + 1);
                        const size_t nb[8] = {static_cast<size_t>(yu + xl), static_cast<size_t>(yu + cx),
                                              static_cast<size_t>(yu + xr), static_cast<size_t>(ys + xl),
                                              static_cast<size_t>(ys + xr), static_cast<size_t>(yd + xl),
                                              static_cast<size_t>(yd + cx), static_cast<size_t>(yd + xr)};
                        int enemyTeam = 0, enemyCount = 0;
                        for (size_t nI : nb) {
                            if (nI < mapSize && aliveMap[nI] && teamMap[nI] != oldTeam && teamMap[nI] > 0) {
                                if (enemyTeam == 0)
                                    enemyTeam = teamMap[nI];
                                if (teamMap[nI] == enemyTeam)
                                    enemyCount++;
                            }
                        }
                        bool hadCombat = false;
                        if (enemyTeam > 0 && enemyCount >= 2) {
                            triggerCombatEffect(cx, cy, enemyTeam, oldTeam, now, getCellFadeDelayMs(ch.idx));
                            hadCombat = true;
                        }
                        if (!hadCombat && lostCells.size() < 256) {
                            uint32_t h = (static_cast<uint32_t>(ch.idx) ^ (currentGen * 2654435761u)) >> 24;
                            if (h < passThreshold) {
                                lostCells.push_back({ch.idx, oldTeam});
                            }
                        }
                    }
                    if (cfg.dust && simdParticles.size() < MAX_PARTICLES) {
                        uint32_t cellHash =
                            (static_cast<uint32_t>(ch.idx) ^ (currentGen * 1103515245u)) * 1664525u + 1013904223u;
                        if (((uint64_t)cellHash * 200 >> 32) == 0) {
                            if (simdParticles.size() < MAX_PARTICLES) {
                                sf::Vector2f startPos = {preX[cx] + cfg.res / 2.f, preY[cy] + cfg.res / 2.f};
                                uint32_t pColorPacked = colorCache[teamMap[ch.idx]].packed;
                                float phaseF = static_cast<float>((cellHash >> 24) & 0xFF) / 255.f * 6.283185f;
                                float driftX = (static_cast<float>(cellHash & 0xFF) / 255.f) * 2.f - 1.f;
                                float driftY = (static_cast<float>((cellHash >> 8) & 0xFF) / 255.f) * 2.f - 1.f;
                                uint8_t pType = 0;
                                uint32_t r = cellHash % 100u;
                                if (r < 70)
                                    pType = 0;
                                else if (r < 90)
                                    pType = 1;
                                else
                                    pType = 2;
                                simdParticles.posX.push_back(startPos.x);
                                simdParticles.posY.push_back(startPos.y);
                                simdParticles.velX.push_back(driftX);
                                simdParticles.velY.push_back(driftY);
                                simdParticles.phase.push_back(phaseF);
                                simdParticles.life.push_back(1.0f);
                                simdParticles.color.push_back(pColorPacked);
                                simdParticles.type.push_back(pType);
                            }
                        }
                    }
                }
                if (ch.alive && !aliveMap[ch.idx])
                    birthMap[ch.idx] = now;
                aliveMap[ch.idx] = ch.alive;
                teamMap[ch.idx] = ch.team;
            }
        }
        for (const auto &[lostIdx, oldTeam] : lostCells) {
            int cy = lostIdx / cols;
            int cx = lostIdx - (cy * cols);
            bool survived = false;
            int startX = cx - 3;
            if (startX < 0)
                startX += cols;
            for (int dy = -3; dy <= 3 && !survived; ++dy) {
                int ny = cy + dy;
                if (ny < 0)
                    ny += rows;
                else if (ny >= rows)
                    ny -= rows;
                size_t rOff = static_cast<size_t>(ny) * cols;
                int nx = startX;
                for (int dx = 0; dx < 7; ++dx) {
                    size_t nIdx = rOff + nx;
                    if (nIdx < mapSize && aliveMap[nIdx] && teamMap[nIdx] == oldTeam) {
                        survived = true;
                        break;
                    }
                    if (++nx >= cols)
                        nx = 0;
                }
            }
            if (!survived) {
                triggerFadeOutEffect(cx, cy, oldTeam, now, getCellFadeDelayMs(lostIdx));
            }
        }
        if (!changes.empty()) {
            staticBufferNeedsUpdate = true;
        }
        if (aliveCount == 0 && nextActiveCells.empty() && animCount == 0) {
            std::error_code ec;
            fs::remove(get_cfg_path("world.dat"), ec);
            activeCells.clear();
            nextActiveCells.clear();
            aliveMap.clear();
            needRestart = true;
            return;
        }
        std::memset(teamPops.data(), 0, activeTeamLimit * sizeof(int));
        std::fill(teamLocs.begin(), teamLocs.begin() + activeTeamLimit, -1);
        for (int i : nextActiveCells) {
            if (i >= 0 && static_cast<size_t>(i) < mapSize && aliveMap[i]) {
                int id = teamMap[i];
                if (id >= 0 && static_cast<size_t>(id) < teamPops.size()) {
                    teamPops[id]++;
                    if (teamLocs[id] == -1 || (gen() % 10 == 0))
                        teamLocs[id] = i;
                }
            }
        }
        int maxP = 0, domT = -1;
        teamsToRespawn.clear();
        for (int id : aL_buf) {
            if (id <= 0 || static_cast<size_t>(id) >= teamPops.size() || static_cast<size_t>(id) >= teamHistory.size())
                continue;
            int pop = teamPops[id];
            if (pop > maxP) {
                maxP = pop;
                domT = id;
            }
            auto &h = teamHistory[id];
            bool isRepeating = false;
            for (int pastPop : h) {
                if (pastPop == pop && pop > 0) {
                    isRepeating = true;
                    break;
                }
            }
            if (pop > 0 && isRepeating) {
                if (static_cast<size_t>(id) < teamStasisCount.size())
                    teamStasisCount[id]++;
            } else {
                if (static_cast<size_t>(id) < teamStasisCount.size())
                    teamStasisCount[id] = 0;
            }
            h.push_back(pop);
            if (h.size() > 10)
                h.pop_front();
            if (static_cast<size_t>(id) < teamStasisCount.size() && teamStasisCount[id] >= 25 && teamLocs[id] != -1) {
                teamsToRespawn.push_back(id);
            }
        }
        bool spawnedAny = false;
        for (int id : teamsToRespawn) {
            int cellIdx = teamLocs[id];
            if (cellIdx != -1) {
                int s_cy = cellIdx / cols;
                int s_cx = cellIdx - (s_cy * cols);
                spawnCluster(s_cx, s_cy, id);
                spawnedAny = true;
            }
        }
        if (spawnedAny) {
            if (teamHistory.size() < static_cast<size_t>(tidCounter)) {
                ensureTeamCapacity(tidCounter);
            }
            size_t updatedLimit = std::min(static_cast<size_t>(tidCounter), teamColors.size());
            std::memset(teamPops.data(), 0, updatedLimit * sizeof(int));
            std::fill(teamLocs.begin(), teamLocs.begin() + updatedLimit, -1);
            for (int id : teamsToRespawn) {
                teamStasisCount[id] = 0;
                teamHistory[id].clear();
            }
        }
        if (domT != -1 && maxP > 20 && static_cast<size_t>(domT) < teamColors.size()) {
            targetBgHue = getH(teamColors[domT]);
        }
        if (currentGen % 512 == 0)
            collectGarbageTeams();
        std::swap(activeCells, nextActiveCells);
        nextActiveCells.clear();
        needsResort = true;
        worldChanged = true;
        extGen++;
        if (extGen == 0) {
            std::fill(extGenList.begin(), extGenList.end(), 0);
            extGen = 1;
        }
        ext.clear();
        for (const auto &ch : changes) {
            if (ch.idx >= 0 && static_cast<size_t>(ch.idx) < extGenList.size() && extGenList[ch.idx] != extGen) {
                extGenList[ch.idx] = extGen;
                ext.push_back(ch.idx);
            }
        }
        for (const auto &item : localAnim) {
            if (item.idx >= 0 && static_cast<size_t>(item.idx) < extGenList.size() && extGenList[item.idx] != extGen) {
                extGenList[item.idx] = extGen;
                ext.push_back(item.idx);
            }
        }
        if (cfg.gap < 0) {
            std::sort(ext.begin(), ext.end(), [this](int a, int b) { return birthMap[a] < birthMap[b]; });
        }
        size_t prevAnimCount = localAnim.size();
        localAnim.clear();
        for (int index : ext) {
            if (index < 0 || static_cast<size_t>(index) >= mapSize)
                continue;
            bool isS =
                (spawnStates[index].startTimeMs != -1 && (now - spawnStates[index].startTimeMs) < (cfg.speed + 100));
            bool isF =
                (fadeStates[index].startTimeMs != -1 && (now - fadeStates[index].startTimeMs) < (cfg.fade_ms + 100));
            if (isS || isF) {
                int cy = index / cols;
                int cx = index - (cy * cols);
                localAnim.push_back({cx, cy, teamMap[index], index});
            }
        }
        if (localAnim.size() < prevAnimCount) {
            needsResort = true;
        }
        staticBufferNeedsUpdate = true;
    }
    void appendBox(std::vector<sf::Vertex> &va, size_t &vPtr, int x, int y, float sc, float fBSize,
                   const PrecalculatedUV &uv, sf::Color c) {
        static constexpr size_t VERTICES_PER_BOX = 6;
        if (vPtr + VERTICES_PER_BOX > va.size())
            return;
        if (x < 0 || x >= cols || y < 0 || y >= rows)
            return;
        float baseRes = static_cast<float>(cfg.res);
        float finalSize = (fBSize + 2.0f) * sc;
        if (finalSize < 1.0f)
            finalSize = 1.0f;
        float offsetCenter = (baseRes - finalSize) * 0.5f;
        float vx = preX[x] + offsetCenter + 2.0f;
        float vy = preY[y] + offsetCenter + 2.0f;
        sf::Vertex *v = &va[vPtr];
        v[0].position = {vx, vy};
        v[0].texCoords = {uv.tx0, uv.ty0};
        v[0].color = c;
        v[1].position = {vx + finalSize, vy};
        v[1].texCoords = {uv.tx1, uv.ty0};
        v[1].color = c;
        v[2].position = {vx + finalSize, vy + finalSize};
        v[2].texCoords = {uv.tx1, uv.ty1};
        v[2].color = c;
        v[3].position = {vx, vy};
        v[3].texCoords = {uv.tx0, uv.ty0};
        v[3].color = c;
        v[4].position = {vx + finalSize, vy + finalSize};
        v[4].texCoords = {uv.tx1, uv.ty1};
        v[4].color = c;
        v[5].position = {vx, vy + finalSize};
        v[5].texCoords = {uv.tx0, uv.ty1};
        v[5].color = c;
        vPtr += VERTICES_PER_BOX;
    }
    void appendStaticBox(std::vector<sf::Vertex> &va, size_t &vPtr, int x, int y, const PrecalculatedUV &uv,
                         sf::Color c, float finalSize, float offsetCenter) {
        if (vPtr + 6 > va.size())
            return;
        float vx = preX[x] + offsetCenter;
        float vy = preY[y] + offsetCenter;
        sf::Vertex *v = &va[vPtr];
        v[0].position = {vx, vy};
        v[0].texCoords = {uv.tx0, uv.ty0};
        v[0].color = c;
        v[1].position = {vx + finalSize, vy};
        v[1].texCoords = {uv.tx1, uv.ty0};
        v[1].color = c;
        v[2].position = {vx + finalSize, vy + finalSize};
        v[2].texCoords = {uv.tx1, uv.ty1};
        v[2].color = c;
        v[3].position = {vx, vy};
        v[3].texCoords = {uv.tx0, uv.ty0};
        v[3].color = c;
        v[4].position = {vx + finalSize, vy + finalSize};
        v[4].texCoords = {uv.tx1, uv.ty1};
        v[4].color = c;
        v[5].position = {vx, vy + finalSize};
        v[5].texCoords = {uv.tx0, uv.ty1};
        v[5].color = c;
        vPtr += 6;
    }
    void render(sf::RenderTarget &window, sf::RenderWindow &nativeWindow) {
        if (cellAtlasRT.getTexture().getSize().x == 0) {
            generateCellAtlas();
        }
        static sf::Clock pClock;
        static int bloomTick = 0;
        if (worldChanged) {
            activeAnimations = 0;
        }
        float pF = currentPadF;
        float rawDt = pClock.restart().asSeconds();
        float dt = std::min(rawDt, 0.05f);
        float ts = static_cast<float>(cfg.res) + 4.0f;
        float ty0 = 0.5f;
        float ty1 = ts - 0.5f;
        PrecalculatedUV uvMask;
        uvMask.tx0 = 0.5f * (ts * 2.0f) + 0.5f;
        uvMask.tx1 = uvMask.tx0 + ts - 0.5f;
        uvMask.ty0 = ty0;
        uvMask.ty1 = ty1;
        PrecalculatedUV uvCells;
        uvCells.tx0 = 0.0f * (ts * 2.0f) + 0.5f;
        uvCells.tx1 = uvCells.tx0 + ts - 0.5f;
        uvCells.ty0 = ty0;
        uvCells.ty1 = ty1;
        if (!isPaused.load()) {
            if (cfg.parallax_enabled) {
                sf::Vector2i m = sf::Mouse::getPosition(nativeWindow);
                targetParallax = {(static_cast<float>(m.x) - totalW / 2.f) / K_PARA,
                                  (static_cast<float>(m.y) - totalH / 2.f) / K_PARA};
            } else {
                targetParallax = {0.f, 0.f};
            }
            if (rawDt > 0.25f) {
                smoothTargetParallax = targetParallax;
                parallaxOffset = targetParallax;
                parallaxVel = {0.f, 0.f};
            } else if (std::abs(parallaxOffset.x - targetParallax.x) > 0.01f ||
                       std::abs(parallaxOffset.y - targetParallax.y) > 0.01f || std::abs(parallaxVel.x) > 0.01f ||
                       std::abs(parallaxVel.y) > 0.01f) {
                float stiffness = 49.0f;
                float damping = 14.0f;
                float remainingDt = std::min(rawDt, 0.05f);
                while (remainingDt > 0.0001f) {
                    float stepDt = std::min(remainingDt, 0.016f);
                    smoothTargetParallax += (targetParallax - smoothTargetParallax) * std::min(1.0f, stepDt * 35.0f);
                    sf::Vector2f force = (smoothTargetParallax - parallaxOffset) * stiffness - parallaxVel * damping;
                    parallaxVel += force * stepDt;
                    parallaxOffset += parallaxVel * stepDt;
                    remainingDt -= stepDt;
                }
            } else {
                bool wasMoving = (parallaxOffset.x != 0.f || parallaxOffset.y != 0.f);
                parallaxOffset = targetParallax;
                smoothTargetParallax = targetParallax;
                parallaxVel = {0.f, 0.f};
                if (wasMoving && !cfg.parallax_enabled && hasUserWallpaper && !cfg.bg_image_path.empty()) {
                    loadUserWallpaper(fs::path(cfg.bg_image_path));
                }
            }
        } else {
            parallaxVel = {0.f, 0.f};
        }
        sf::Vector2f snappedOffset = parallaxOffset;
        if (!isPaused.load()) {
            float hueDiff = targetBgHue - currentBgHue;
            if (hueDiff > 0.5f)
                hueDiff -= 1.0f;
            else if (hueDiff < -0.5f)
                hueDiff += 1.0f;
            if (std::abs(hueDiff) > 0.001f) {
                currentBgHue += hueDiff * (1.0f - std::exp(-0.05f * dt));
                if (currentBgHue < 0.f)
                    currentBgHue += 1.f;
                else if (currentBgHue >= 1.f)
                    currentBgHue -= 1.f;
                currentRuntimeBgColor = fromHSV(currentBgHue, cfg.bgSaturation / 100.f, cfg.bgValue / 100.f);
            }
        }
        if (!isPaused.load()) {
            internalTime += dt;
            if (internalTime >= 628.3185307f) {
                internalTime = std::fmod(internalTime, 628.3185307f);
            }
        }
        float sT = internalTime;
        static sf::Clock raysUpdateClock;
        bool needRaysRedraw = (raysUpdateClock.getElapsedTime().asMicroseconds() >= 16000) || worldChanged;
        if (cfg.bgValue > 0.1f && cfg.bg_effects && needRaysRedraw) {
            raysUpdateClock.restart();
            sf::View bgView;
            bgView.setCenter({totalW / 2.f, totalH / 2.f});
            bgView.setSize({static_cast<float>(totalW), static_cast<float>(totalH)});
            rt2.setView(bgView);
            sf::Vector2f rt2Res = static_cast<sf::Vector2f>(rt2.getTexture().getSize());
            constexpr float halfPiNeg = -1.5707963f;
            constexpr float TAU = 6.2831853f;
            auto wrapTau = [](float v) {
                float r = std::fmod(v, TAU);
                return (r < 0.0f) ? (r + TAU) : r;
            };
            raysShader.setUniform(
                "u_rayParams",
                sf::Glsl::Vec4(1.0f / rt2Res.x, 1.0f / rt2Res.y,
                               (snappedOffset.x / static_cast<float>(totalW)) + (std::sin(sT * 0.01f) - 0.6f),
                               (snappedOffset.y / static_cast<float>(totalH)) * 10.0f));
            raysShader.setUniform("u_times", sf::Glsl::Vec3(wrapTau(halfPiNeg * 90.0f - sT * 0.3f),
                                                            wrapTau(halfPiNeg * 73.0f + sT * 0.5f),
                                                            wrapTau(halfPiNeg * 160.0f - sT * 0.8f)));
            raysShader.setUniform("color",
                                  sf::Glsl::Vec3({currentRuntimeBgColor.r / 255.f, currentRuntimeBgColor.g / 255.f,
                                                  currentRuntimeBgColor.b / 255.f}));
            if (raysVB.getVertexCount() == 6) {
                rt2.draw(raysVB, &raysShader);
            }
            rt2.display();
        }
        if (colorUpdateClock.getElapsedTime().asSeconds() > 2.0f) {
            updateColorCache();
            colorUpdateClock.restart();
        }
        float baseRes = static_cast<float>(cfg.res);
        float fBSize = std::max(1.0f, baseRes - static_cast<float>(cfg.gap));
        float staticFinalSize = fBSize + 2.0f;
        if (staticFinalSize < 1.0f)
            staticFinalSize = 1.0f;
        float staticOffsetCenter = ((baseRes - staticFinalSize) * 0.5f) + 2.0f;
        static size_t staticTotalVertices = 0;
        static sf::Clock staticVbClock;
        bool canRebuildStatic =
            (staticVbClock.getElapsedTime().asMilliseconds() >= 24) || needsResort || isPaused.load();
        if (staticBufferNeedsUpdate && canRebuildStatic) {
            staticVbClock.restart();
            int padX = static_cast<int>(cachedPadX);
            int padY = static_cast<int>(cachedPadY);
            int x0 = std::max(0, padX - static_cast<int>(std::ceil(pF / baseRes)) - 1);
            int x1 = std::min(cols, cols - padX + static_cast<int>(std::ceil(pF / baseRes)) + 1);
            int y0 = std::max(0, padY - static_cast<int>(std::ceil(pF / baseRes)) - 1);
            int y1 = std::min(rows, rows - padY + static_cast<int>(std::ceil(pF / baseRes)) + 1);
            static std::vector<int> visibleIndices;
            visibleIndices.clear();
            for (int y = y0; y < y1; y++) {
                size_t rOff = static_cast<size_t>(y) * cols;
                for (int x = x0; x < x1; x++) {
                    size_t i = rOff + x;
                    if (i < aliveMap.size() && spawnStates[i].startTimeMs == -1 && fadeStates[i].startTimeMs == -1 &&
                        aliveMap[i]) {
                        visibleIndices.push_back(static_cast<int>(i));
                    }
                }
            }
            size_t visibleStaticCount = visibleIndices.size();
            if (cfg.gap < 0) {
                std::sort(visibleIndices.begin(), visibleIndices.end(),
                          [this](int a, int b) { return birthMap[a] < birthMap[b]; });
            }
            size_t staticTotal = visibleStaticCount * 12;
            if (staticVB.getVertexCount() < staticTotal) {
                size_t safeMaxStatic = static_cast<size_t>(cols * rows * 12);
                if (staticVB.getVertexCount() < safeMaxStatic) {
                    if (staticVB.create(safeMaxStatic)) {
                        staticVB.setPrimitiveType(sf::PrimitiveType::Triangles);
                        staticVB.setUsage(sf::VertexBuffer::Usage::Dynamic);
                    }
                    staticVertexCPU.resize(safeMaxStatic);
                }
            }
            size_t sPtrMask = 0;
            size_t sPtrCells = visibleStaticCount * 6;
            for (int i : visibleIndices) {
                int cx = i % cols;
                int cy = i / cols;
                int tid = teamMap[i];
                if (tid > 0 && static_cast<size_t>(tid) < colorCache.size()) {
                    sf::Color c = colorCache[tid].main;
                    sf::Color cCells = c;
                    cCells.a = 255;
                    sf::Color cMask = c;
                    cMask.a = static_cast<uint8_t>(0.7f * 255.f);
                    appendStaticBox(staticVertexCPU, sPtrMask, cx, cy, uvMask, cMask, staticFinalSize,
                                    staticOffsetCenter);
                    appendStaticBox(staticVertexCPU, sPtrCells, cx, cy, uvCells, cCells, staticFinalSize,
                                    staticOffsetCenter);
                }
            }
            staticTotalVertices = sPtrCells;
            if (staticTotalVertices > 0) {
                if (!staticVB.update(staticVertexCPU.data(), static_cast<unsigned int>(staticTotalVertices), 0)) {
                    LOG_WARN("Render", "Failed to stream CPU geometry to static GPU VertexBuffer.");
                }
            }
            staticBufferNeedsUpdate = false;
            needsResort = false;
        }
        size_t dynTotal = localAnim.size() * 12;
        if (mainVB.getVertexCount() < dynTotal) {
            size_t safeMaxDynamic = static_cast<size_t>(cols * rows * 12);
            if (mainVB.getVertexCount() < safeMaxDynamic) {
                if (mainVB.create(safeMaxDynamic)) {
                    mainVB.setPrimitiveType(sf::PrimitiveType::Triangles);
                    mainVB.setUsage(sf::VertexBuffer::Usage::Dynamic);
                }
                vertexCPU.resize(safeMaxDynamic);
            }
        }
        size_t vPtrMask = 0;
        size_t vP_cells_start = localAnim.size() * 6;
        size_t vPtrCells = vP_cells_start;
        int64_t now = globalClock.getElapsedTime().asMilliseconds();
        for (const auto &item : localAnim) {
            if (item.id <= 0 || static_cast<size_t>(item.id) >= colorCache.size())
                continue;
            if (item.idx < 0 || static_cast<size_t>(item.idx) >= fadeStates.size() ||
                static_cast<size_t>(item.idx) >= spawnStates.size())
                continue;
            float current_fade_ms = static_cast<float>(cfg.fade_ms);
            float randFactor = static_cast<float>((static_cast<uint32_t>(item.idx) * 1337u) % 100u) / 100.f;
            float sc = 1.0f;
            float alphaScale = 1.0f;
            int tid = item.id;
            if (fadeStates[item.idx].startTimeMs != -1) {
                if (current_fade_ms <= 5.f) {
                    sc = 0.0f;
                    alphaScale = 0.0f;
                } else {
                    float fadeDelay = (current_fade_ms > 1.f) ? randFactor * (current_fade_ms * 0.7f) : 0.f;
                    float el = static_cast<float>(now - fadeStates[item.idx].startTimeMs) - fadeDelay;
                    float t = (el < 0.f) ? 0.0f : std::clamp(el / current_fade_ms, 0.f, 1.f);
                    sc = 1.0f - (t * t * (3.0f - 2.0f * t));
                    alphaScale = sc;
                }
                tid = fadeStates[item.idx].teamId;
            } else if (spawnStates[item.idx].startTimeMs != -1) {
                float spawnDuration = static_cast<float>(cfg.speed) * 0.95f;
                float spawnDelay = randFactor * (static_cast<float>(cfg.speed) * 0.25f);
                float activeGrowTime = std::max(1.0f, spawnDuration - spawnDelay);
                float el = static_cast<float>(now - spawnStates[item.idx].startTimeMs) - spawnDelay;
                float t = (el < 0.f) ? 0.0f : std::clamp(el / activeGrowTime, 0.f, 1.f);
                float invT = 1.0f - t;
                sc = 1.0f - (invT * invT * invT);
                alphaScale = t * t * (3.0f - 2.0f * t);
                tid = spawnStates[item.idx].teamId;
            }
            if (sc > 0.01f && alphaScale > 0.01f) {
                if (tid > 0 && static_cast<size_t>(tid) < colorCache.size()) {
                    sf::Color c = colorCache[tid].main;
                    sf::Color cCells = c;
                    cCells.a = static_cast<uint8_t>(alphaScale * 255.f);
                    sf::Color cMask = c;
                    cMask.a = static_cast<uint8_t>(alphaScale * 0.7f * 255.f);
                    appendBox(vertexCPU, vPtrMask, item.x, item.y, sc, fBSize, uvMask, cMask);
                    appendBox(vertexCPU, vPtrCells, item.x, item.y, sc, fBSize, uvCells, cCells);
                }
            }
        }
        if (vPtrCells > 0 && vPtrCells <= vertexCPU.size()) {
            if (!mainVB.update(vertexCPU.data(), static_cast<unsigned int>(vPtrCells), 0)) {
                LOG_WARN("Render", "Failed to stream CPU geometry to main dynamic GPU VertexBuffer.");
            }
        }
        sf::View staticView;
        staticView.setSize({static_cast<float>(totalW) + (pF * 2.f), static_cast<float>(totalH) + (pF * 2.f)});
        staticView.setCenter({(totalW / 2.f), (totalH / 2.f)});
        mips[0].clear(sf::Color::Transparent);
        mips[0].setView(staticView);
        if (cfg.glow_sigma >= 0.5f) {
            fastCellShader.setUniform("isMask", 1.0f);
            sf::RenderStates rsGlow;
            rsGlow.shader = &fastCellShader;
            rsGlow.texture = &cellAtlasRT.getTexture();
            rsGlow.blendMode = sf::BlendAdd;
            if (vPtrMask > 0) {
                mips[0].draw(mainVB, 0, static_cast<unsigned int>(vPtrMask), rsGlow);
            }
            if (staticTotalVertices > 0) {
                mips[0].draw(staticVB, 0, static_cast<unsigned int>(staticTotalVertices / 2), rsGlow);
            }
        }
        if (!cfg.only_glow) {
            fastCellShader.setUniform("isMask", 0.0f);
            sf::RenderStates rsMain;
            rsMain.shader = &fastCellShader;
            rsMain.texture = &cellAtlasRT.getTexture();
            rsMain.blendMode = sf::BlendMode(sf::BlendMode::Factor::One, sf::BlendMode::Factor::OneMinusSrcAlpha);
            if (vPtrCells > vP_cells_start) {
                mips[0].draw(mainVB, static_cast<unsigned int>(vP_cells_start),
                             static_cast<unsigned int>(vPtrCells - vP_cells_start), rsMain);
            }
            if (staticTotalVertices > 0) {
                size_t sCellsStart = staticTotalVertices / 2;
                mips[0].draw(staticVB, static_cast<unsigned int>(sCellsStart),
                             static_cast<unsigned int>(staticTotalVertices / 2), rsMain);
            }
        }
        if (!mips.empty()) {
            mips[0].display();
        }
        bool pausedNow = isPaused.load();
        bool runBloomPass = ((!pausedNow) && (++bloomTick % 2 == 1)) || worldChanged || glowWeightsNeedUpdate;
        if (cfg.glow_sigma >= 0.5f && runBloomPass) {
            bloomOffset = snappedOffset;
            float finalGlowValue = (cfg.glow_sigma * 0.1f) / 2.0f;
            shUp.setUniform("glow", finalGlowValue);
            shUpChrom.setUniform("glow", finalGlowValue);
            shUpChrom.setUniform("chromAb", 1.0f);
            const size_t mipsCount = mips.size();
            for (size_t i = 0; i < 3; i++) {
                if (i + 1 >= mipsCount)
                    break;
                sf::Vector2f sizeF = static_cast<sf::Vector2f>(mips[i + 1].getSize());
                mips[i + 1].setView(sf::View(sf::FloatRect({0.f, 0.f}, sizeF)));
                shDown.setUniform("u_invRes", sf::Glsl::Vec2(1.0f / sizeF.x, 1.0f / sizeF.y));
                sf::Sprite spDown(mips[i].getTexture());
                sf::Vector2f currentSize = static_cast<sf::Vector2f>(mips[i].getTexture().getSize());
                spDown.setScale({sizeF.x / currentSize.x, sizeF.y / currentSize.y});
                sf::RenderStates states;
                states.blendMode = sf::BlendNone;
                states.shader = &shDown;
                mips[i + 1].draw(spDown, states);
                mips[i + 1].display();
            }
            for (size_t i = mipsCount - 1; i > 1; i--) {
                if (i >= mipsCount)
                    continue;
                sf::Vector2f sizeF = static_cast<sf::Vector2f>(mips[i - 1].getSize());
                mips[i - 1].setView(sf::View(sf::FloatRect({0.f, 0.f}, sizeF)));
                sf::Shader *activeUpShader = (cfg.chromatic_aberration && i == 2) ? &shUpChrom : &shUp;
                activeUpShader->setUniform("u_invRes", sf::Glsl::Vec2(1.0f / sizeF.x, 1.0f / sizeF.y));
                sf::Sprite spUp(mips[i].getTexture());
                spUp.setScale({4.0f, 4.0f});
                sf::RenderStates states;
                states.blendMode = sf::BlendNone;
                states.shader = activeUpShader;
                mips[i - 1].draw(spUp, states);
                mips[i - 1].display();
            }
        }
        sf::View dustView;
        dustView.setSize({static_cast<float>(totalW) + (pF * 2.f), static_cast<float>(totalH) + (pF * 2.f)});
        dustView.setCenter({(totalW / 2.f), (totalH / 2.f)});
        bool useLensPass = cfg.lenses && !spawnLenses.empty() && postProcessRT.getSize().x > 0;
        sf::RenderTarget &sceneTarget = useLensPass ? static_cast<sf::RenderTarget &>(postProcessRT) : window;
        sceneTarget.clear(currentRuntimeBgColor);
        sceneTarget.setView(sceneTarget.getDefaultView());
        float wpAlphaNorm = cfg.bg_image_alpha / 100.0f;
        if (hasUserWallpaper && wpAlphaNorm > 0.005f) {
            constexpr float bgParallaxFactor = 0.60f;
            userWallpaperSp.setPosition({(totalW * 0.5f) - (snappedOffset.x * bgParallaxFactor),
                                         (totalH * 0.5f) - (snappedOffset.y * bgParallaxFactor)});
            uint8_t finalAlpha = static_cast<uint8_t>(std::clamp(wpAlphaNorm * 255.0f, 0.0f, 255.0f));
            userWallpaperSp.setColor(sf::Color(255, 255, 255, finalAlpha));
            sceneTarget.draw(userWallpaperSp, sf::BlendAlpha);
        }
        if (cfg.bgValue > 0.1f && cfg.bg_effects && sceneQuadVB.getVertexCount() == 6) {
            sf::RenderStates raysSt;
            raysSt.texture = &rt2.getTexture();
            raysSt.blendMode = sf::BlendAdd;
            sceneTarget.draw(sceneQuadVB, raysSt);
        }
        static sf::Clock bloomClock;
        if (cfg.glow_sigma >= 0.5f && mips.size() > 1) {
            glowCleared = false;
            if (runBloomPass) {
                float bloomDt = std::min(bloomClock.restart().asSeconds(), 0.25f);
                float blendFactor = std::clamp(1.0f - std::exp(-20.0f * bloomDt), 0.12f, 0.92f);
                sf::Vector2u gSize = prevGlowRT2.getSize();
                glowInertiaShader.setUniform("u_prevTex", prevGlowRT.getTexture());
                glowInertiaShader.setUniform("u_currTex", sf::Shader::CurrentTexture);
                glowInertiaShader.setUniform("u_params",
                                             sf::Glsl::Vec3(1.0f / static_cast<float>(gSize.x),
                                                            1.0f / static_cast<float>(gSize.y), blendFactor));
                sf::RenderStates st;
                st.texture = &mips[1].getTexture();
                st.shader = &glowInertiaShader;
                st.blendMode = sf::BlendNone;
                if (bloomQuadVB.getVertexCount() == 6) {
                    prevGlowRT2.draw(bloomQuadVB, st);
                }
                prevGlowRT2.display();
                std::swap(prevGlowRT, prevGlowRT2);
            }
            sf::Sprite glowSp(prevGlowRT.getTexture());
            glowSp.setScale({4.f, 4.f});
            sf::Vector2f correction = snappedOffset - bloomOffset;
            glowSp.setPosition({-pF - snappedOffset.x + correction.x, -pF - snappedOffset.y + correction.y});
            sceneTarget.draw(glowSp, sf::BlendAdd);
        } else if (!glowCleared) {
            prevGlowRT.clear(sf::Color::Transparent);
            prevGlowRT.display();
            prevGlowRT2.clear(sf::Color::Transparent);
            prevGlowRT2.display();
            glowCleared = true;
        }
        if (cfg.only_glow) {
            mips[0].clear(sf::Color::Transparent);
        }
        if (cfg.dust && !simdParticles.empty()) {
            size_t vPtr = 0;
            float dynamicMargin = currentPadF;
            float boundW = static_cast<float>(totalW);
            float boundH = static_cast<float>(totalH);
            static const float LUT_pShift[] = {-0.2f, 0.2f, 0.8f};
            static const float LUT_sizeVal[] = {1.0f, 2.0f, 3.0f};
            static const float LUT_baseAlpha[] = {250.f, 190.f, 110.f};
            float lifeInSeconds = std::max(30.0f, static_cast<float>(cfg.speed)) * 2.0f;
            float lifeStep = dt / lifeInSeconds;
            float dtMult5 = dt * 5.0f;
            bool updatePhysics = !isPaused.load();
            size_t pSize = simdParticles.size();
            float dragFactor = std::exp(-dt);
            if (updatePhysics && pSize >= 4) {
                __m128 mDt = _mm_set1_ps(dt);
                __m128 mDtMult5 = _mm_set1_ps(dtMult5);
                __m128 mLifeStep = _mm_set1_ps(lifeStep);
                __m128 mDrag = _mm_set1_ps(dragFactor);
                __m128 mSpeedThresh = _mm_set1_ps(1.2f);
                __m128 mMaxW = _mm_set1_ps(boundW + dynamicMargin);
                __m128 mMinW = _mm_set1_ps(-dynamicMargin);
                __m128 mMaxH = _mm_set1_ps(boundH + dynamicMargin);
                __m128 mMinH = _mm_set1_ps(-dynamicMargin);
                size_t simdLimit = pSize - (pSize % 4);
                for (size_t i = 0; i < simdLimit; i += 4) {
                    __m128 pX = _mm_loadu_ps(&simdParticles.posX[i]);
                    __m128 pY = _mm_loadu_ps(&simdParticles.posY[i]);
                    __m128 vX = _mm_loadu_ps(&simdParticles.velX[i]);
                    __m128 vY = _mm_loadu_ps(&simdParticles.velY[i]);
                    __m128 ph = _mm_loadu_ps(&simdParticles.phase[i]);
                    __m128 lf = _mm_loadu_ps(&simdParticles.life[i]);
                    ph = _mm_add_ps(ph, mDt);
                    pX = _mm_add_ps(pX, _mm_mul_ps(vX, mDtMult5));
                    pY = _mm_add_ps(pY, _mm_mul_ps(vY, mDtMult5));
                    lf = _mm_sub_ps(lf, mLifeStep);
                    __m128 speedSq = _mm_add_ps(_mm_mul_ps(vX, vX), _mm_mul_ps(vY, vY));
                    __m128 isFast = _mm_cmpgt_ps(speedSq, mSpeedThresh);
                    vX = _mm_or_ps(_mm_and_ps(isFast, _mm_mul_ps(vX, mDrag)), _mm_andnot_ps(isFast, vX));
                    vY = _mm_or_ps(_mm_and_ps(isFast, _mm_mul_ps(vY, mDrag)), _mm_andnot_ps(isFast, vY));
                    __m128 maskMaxX = _mm_cmpgt_ps(pX, mMaxW);
                    __m128 maskMinX = _mm_cmplt_ps(pX, mMinW);
                    pX = _mm_or_ps(_mm_andnot_ps(maskMaxX, pX), _mm_and_ps(maskMaxX, mMinW));
                    pX = _mm_or_ps(_mm_andnot_ps(maskMinX, pX), _mm_and_ps(maskMinX, mMaxW));
                    __m128 maskMaxY = _mm_cmpgt_ps(pY, mMaxH);
                    __m128 maskMinY = _mm_cmplt_ps(pY, mMinH);
                    pY = _mm_or_ps(_mm_andnot_ps(maskMaxY, pY), _mm_and_ps(maskMaxY, mMinH));
                    pY = _mm_or_ps(_mm_andnot_ps(maskMinY, pY), _mm_and_ps(maskMinY, mMaxH));
                    _mm_storeu_ps(&simdParticles.posX[i], pX);
                    _mm_storeu_ps(&simdParticles.posY[i], pY);
                    _mm_storeu_ps(&simdParticles.velX[i], vX);
                    _mm_storeu_ps(&simdParticles.velY[i], vY);
                    _mm_storeu_ps(&simdParticles.phase[i], ph);
                    _mm_storeu_ps(&simdParticles.life[i], lf);
                }
            }
            for (size_t i = 0; i < pSize;) {
                if (updatePhysics && i >= (pSize - (pSize % 4))) {
                    simdParticles.phase[i] += dt;
                    simdParticles.posX[i] += simdParticles.velX[i] * dtMult5;
                    simdParticles.posY[i] += simdParticles.velY[i] * dtMult5;
                    simdParticles.life[i] -= lifeStep;
                    float vSq =
                        simdParticles.velX[i] * simdParticles.velX[i] + simdParticles.velY[i] * simdParticles.velY[i];
                    if (vSq > 1.2f) {
                        simdParticles.velX[i] *= dragFactor;
                        simdParticles.velY[i] *= dragFactor;
                    }
                    if (simdParticles.posX[i] > boundW + dynamicMargin)
                        simdParticles.posX[i] = -dynamicMargin;
                    else if (simdParticles.posX[i] < -dynamicMargin)
                        simdParticles.posX[i] = boundW + dynamicMargin;
                    if (simdParticles.posY[i] > boundH + dynamicMargin)
                        simdParticles.posY[i] = -dynamicMargin;
                    else if (simdParticles.posY[i] < -dynamicMargin)
                        simdParticles.posY[i] = boundH + dynamicMargin;
                }
                if (simdParticles.life[i] <= 0.f) {
                    if (i < pSize - 1) {
                        simdParticles.posX[i] = simdParticles.posX.back();
                        simdParticles.posY[i] = simdParticles.posY.back();
                        simdParticles.velX[i] = simdParticles.velX.back();
                        simdParticles.velY[i] = simdParticles.velY.back();
                        simdParticles.phase[i] = simdParticles.phase.back();
                        simdParticles.life[i] = simdParticles.life.back();
                        simdParticles.color[i] = simdParticles.color.back();
                        simdParticles.type[i] = simdParticles.type.back();
                    }
                    simdParticles.pop_back();
                    pSize--;
                    continue;
                }
                i++;
            }
            size_t maxVertices = particlesCPU.size();
            size_t maxFillCount = std::min(pSize, maxVertices / 6);
            sf::Vertex *rawVerticesPtr = particlesCPU.data();
            for (size_t i = 0; i < maxFillCount; ++i) {
                int safeType = static_cast<int>(simdParticles.type[i]);
                if (safeType < 0 || safeType > 2)
                    safeType = 0;
                float currentShift = LUT_pShift[safeType];
                float sVal = LUT_sizeVal[safeType];
                float baseAlpha = LUT_baseAlpha[safeType];
                float pX = simdParticles.posX[i] + fastSin(simdParticles.phase[i]) * (15.0f * currentShift);
                float pY = simdParticles.posY[i] + fastCos(simdParticles.phase[i] * 0.7f) * (10.0f * currentShift);
                sf::Color c;
                uint32_t packedColor = simdParticles.color[i];
                c.r = static_cast<uint8_t>((packedColor >> 24) & 0xFF);
                c.g = static_cast<uint8_t>((packedColor >> 16) & 0xFF);
                c.b = static_cast<uint8_t>((packedColor >> 8) & 0xFF);
                c.a = static_cast<uint8_t>(baseAlpha * std::min(1.0f, simdParticles.life[i]));
                float px = pX - (parallaxOffset.x * currentShift);
                float py = pY - (parallaxOffset.y * currentShift);
                sf::Vertex *v = &rawVerticesPtr[vPtr];
                v[0].position = {px, py};
                v[0].color = c;
                v[1].position = {px + sVal, py};
                v[1].color = c;
                v[2].position = {px + sVal, py + sVal};
                v[2].color = c;
                v[3].position = {px, py};
                v[3].color = c;
                v[4].position = {px + sVal, py + sVal};
                v[4].color = c;
                v[5].position = {px, py + sVal};
                v[5].color = c;
                vPtr += 6;
            }
            if (vPtr > 0 && !mips.empty()) {
                mips[0].setView(dustView);
                sf::RenderStates pStates;
                pStates.blendMode = sf::BlendAdd;
                fastCellShader.setUniform("isMask", 0.0f);
                pStates.shader = &fastCellShader;
                pStates.texture = nullptr;
                if (particlesVB.getVertexCount() >= vPtr &&
                    particlesVB.update(rawVerticesPtr, static_cast<unsigned int>(vPtr), 0)) {
                    mips[0].draw(particlesVB, 0, static_cast<unsigned int>(vPtr), pStates);
                } else {
                    mips[0].draw(rawVerticesPtr, vPtr, sf::PrimitiveType::Triangles, pStates);
                }
                mips[0].display();
            }
        } else if (!cfg.dust && !simdParticles.empty()) {
            simdParticles.clear();
            if (!mips.empty())
                mips[0].display();
        }
        if (!mips.empty()) {
            sf::Sprite cellsSp(mips[0].getTexture());
            cellsSp.setPosition({-pF - snappedOffset.x, -pF - snappedOffset.y});
            sceneTarget.draw(cellsSp,
                             sf::BlendMode(sf::BlendMode::Factor::One, sf::BlendMode::Factor::OneMinusSrcAlpha));
        }
        if (!cfg.only_glow && !glitchCells.empty()) {
            glitchVerts.clear();
            float half = fBSize * 0.92f;
            float padX = half * 1.0f;
            float glitchDurMs = std::max(60.0f, static_cast<float>(cfg.fade_ms));
            for (size_t i = 0; i < glitchCells.size();) {
                float elapsed = static_cast<float>(now - glitchCells[i].startTimeMs);
                if (elapsed < 0.0f) {
                    ++i;
                    continue;
                }
                float life = 1.0f - (elapsed / glitchDurMs);
                if (life <= 0.0f) {
                    glitchCells[i] = glitchCells.back();
                    glitchCells.pop_back();
                    continue;
                }
                float cx = glitchCells[i].x - snappedOffset.x;
                float cy = glitchCells[i].y - snappedOffset.y;
                float v0 = glitchCells[i].seed * 2.0f + 0.25f;
                float v1 = v0 + 1.0f;
                sf::Color c = glitchCells[i].color;
                c.a = static_cast<uint8_t>(std::clamp(life * 255.0f, 0.0f, 255.0f));
                float x0 = cx - half - padX, x1 = cx + half + padX;
                float y0 = cy - half, y1 = cy + half;
                glitchVerts.push_back({{x0, y0}, c, {-0.5f, v0}});
                glitchVerts.push_back({{x1, y0}, c, {1.5f, v0}});
                glitchVerts.push_back({{x1, y1}, c, {1.5f, v1}});
                glitchVerts.push_back({{x0, y0}, c, {-0.5f, v0}});
                glitchVerts.push_back({{x1, y1}, c, {1.5f, v1}});
                glitchVerts.push_back({{x0, y1}, c, {-0.5f, v1}});
                ++i;
            }
            if (!glitchVerts.empty()) {
                sf::RenderStates st;
                if (glitchLoaded) {
                    glitchShader.setUniform("u_time", sT);
                    glitchShader.setUniform("u_resScale", std::clamp(baseRes * 0.05f, 0.4f, 2.5f));
                    st.shader = &glitchShader;
                    st.blendMode = sf::BlendAdd;
                }
                if (glitchVB.getVertexCount() < glitchVerts.size()) {
                    static_cast<void>(glitchVB.create(glitchVerts.size()));
                }
                if (glitchVB.getVertexCount() >= glitchVerts.size() &&
                    glitchVB.update(glitchVerts.data(), static_cast<unsigned int>(glitchVerts.size()), 0)) {
                    sceneTarget.draw(glitchVB, 0, static_cast<unsigned int>(glitchVerts.size()), st);
                } else {
                    sceneTarget.draw(glitchVerts.data(), glitchVerts.size(), sf::PrimitiveType::Triangles, st);
                }
            }
        }
        if (vLoaded && cfg.bgValue > 0.1f && cfg.bg_effects && vigVB.getVertexCount() == 6) {
            sf::Vector2f winRes = static_cast<sf::Vector2f>(sceneTarget.getSize());
            vignetteShader.setUniform("u_invResolution",
                                      sf::Glsl::Vec2(1.0f / std::max(1.0f, winRes.x), 1.0f / std::max(1.0f, winRes.y)));
            sceneTarget.draw(vigVB, sf::RenderStates(&vignetteShader));
        }
        if (useLensPass) {
            postProcessRT.display();
            sf::Glsl::Vec4 lensUniforms[16]{};
            sf::Glsl::Vec4 lensParams[16]{};
            sf::Glsl::Vec3 lensColors[16]{};
            int activeLensCount = 0;
            sf::Vector2f winSz = static_cast<sf::Vector2f>(window.getSize());
            float invTotalW = 1.0f / std::max(1.0f, static_cast<float>(totalW));
            float invTotalH = 1.0f / std::max(1.0f, static_cast<float>(totalH));
            float scaleH = std::max(static_cast<float>(totalH), winSz.y);
            float physScale = std::clamp(baseRes * 0.05f, 0.25f, 2.5f);
            float glowScale = std::clamp(baseRes * 0.05f, 0.65f, 1.35f);
            float spawnScale = std::clamp(baseRes * 0.05f, 0.30f, 1.80f);
            float combatBandW = (2.6f * baseRes) * invTotalH;
            float minX = winSz.x, minY = winSz.y;
            float maxX = 0.0f, maxY = 0.0f;
            for (size_t i = 0; i < spawnLenses.size();) {
                float duration = spawnLenses[i].isCombat ? 850.0f : (spawnLenses[i].isNewTeam ? 1050.0f : 700.0f);
                float elapsed = static_cast<float>(now - spawnLenses[i].startTimeMs);
                if (elapsed >= duration) {
                    spawnLenses[i] = spawnLenses.back();
                    spawnLenses.pop_back();
                    continue;
                }
                if (activeLensCount < 16) {
                    float t = std::clamp(elapsed / duration, 0.0f, 1.0f);
                    float screenX = spawnLenses[i].x - snappedOffset.x;
                    float screenY = spawnLenses[i].y - snappedOffset.y;
                    float uvX = screenX * invTotalW;
                    float uvY = 1.0f - (screenY * invTotalH);
                    float maxDist = 0.0f;
                    if (!spawnLenses[i].isCombat) {
                        float maxRadPx = baseRes * (spawnLenses[i].isNewTeam ? 10.5f : 7.0f);
                        constexpr float splitT = 0.25f;
                        float uvRadius = 0.0f;
                        if (t < splitT) {
                            float p = t / splitT;
                            uvRadius = ((1.0f - p * p) * (maxRadPx * 0.65f)) * invTotalH;
                            float baseStr = -(spawnLenses[i].isNewTeam ? 0.042f : 0.032f) * std::sin(p * 2.6f);
                            float dark = baseStr * 1.2f * glowScale;
                            lensUniforms[activeLensCount] = sf::Glsl::Vec4(uvX, uvY, uvRadius, baseStr * physScale);
                            lensColors[activeLensCount] = sf::Glsl::Vec3(dark, dark, dark);
                        } else {
                            float p = (t - splitT) / (1.0f - splitT);
                            float invP = 1.0f - p;
                            uvRadius = ((1.0f - invP * invP) * maxRadPx) * invTotalH;
                            float baseStr = (spawnLenses[i].isNewTeam ? 0.052f : 0.040f) * (invP * invP);
                            float whiteMix = std::max(0.0f, 0.45f - p * 2.2f);
                            float gain = baseStr * 9.5f * glowScale;
                            sf::Color c = spawnLenses[i].color;
                            lensUniforms[activeLensCount] = sf::Glsl::Vec4(uvX, uvY, uvRadius, baseStr * physScale);
                            lensColors[activeLensCount] =
                                sf::Glsl::Vec3(((c.r / 255.f) * (1.0f - whiteMix) + whiteMix) * gain,
                                               ((c.g / 255.f) * (1.0f - whiteMix) + whiteMix) * gain,
                                               ((c.b / 255.f) * (1.0f - whiteMix) + whiteMix) * gain);
                        }
                        float bandWidth = (0.065f + uvRadius * 0.10f) * spawnScale;
                        maxDist = uvRadius + bandWidth;
                        lensParams[activeLensCount] =
                            sf::Glsl::Vec4(1.0f / std::max(1e-5f, bandWidth), maxDist * maxDist, 0.0f, 0.0f);
                    } else {
                        float maxRadPx = baseRes * 2.8f;
                        float invT = 1.0f - t;
                        float uvRadius = ((1.0f - invT * invT) * maxRadPx) * invTotalH;
                        float punch = t * invT * invT * 6.75f;
                        float baseStr = 0.0145f * punch;
                        float gain = baseStr * 5.2f * glowScale;
                        sf::Color w = spawnLenses[i].color;
                        sf::Color l = spawnLenses[i].loseColor;
                        lensUniforms[activeLensCount] = sf::Glsl::Vec4(uvX, uvY, uvRadius, baseStr * physScale);
                        lensColors[activeLensCount] = sf::Glsl::Vec3((l.r + (w.r - l.r) * t) / 255.f * gain,
                                                                     (l.g + (w.g - l.g) * t) / 255.f * gain,
                                                                     (l.b + (w.b - l.b) * t) / 255.f * gain);
                        maxDist = uvRadius + combatBandW;
                        lensParams[activeLensCount] =
                            sf::Glsl::Vec4(1.0f / std::max(1e-5f, combatBandW), maxDist * maxDist, 1.0f, 0.0f);
                    }
                    float radiusPx = maxDist * scaleH + 4.0f;
                    minX = std::min(minX, screenX - radiusPx);
                    maxX = std::max(maxX, screenX + radiusPx);
                    minY = std::min(minY, screenY - radiusPx);
                    maxY = std::max(maxY, screenY + radiusPx);
                    activeLensCount++;
                }
                ++i;
            }
            window.setView(window.getDefaultView());
            minX = std::clamp(std::floor(minX), 0.0f, winSz.x);
            minY = std::clamp(std::floor(minY), 0.0f, winSz.y);
            maxX = std::clamp(std::ceil(maxX), 0.0f, winSz.x);
            maxY = std::clamp(std::ceil(maxY), 0.0f, winSz.y);
            if (activeLensCount > 0 && maxX > minX && maxY > minY) {
                float aspect = winSz.x / std::max(1.0f, winSz.y);
                lensShader.setUniform("u_sceneTex", sf::Shader::CurrentTexture);
                lensShader.setUniform("u_aspectVec", sf::Glsl::Vec2(aspect, 1.0f / aspect));
                lensShader.setUniform("u_lensCount", activeLensCount);
                lensShader.setUniformArray("u_lenses", lensUniforms, 16);
                lensShader.setUniformArray("u_lensParams", lensParams, 16);
                lensShader.setUniformArray("u_lensColors", lensColors, 16);
                sf::RenderStates lensStates(&lensShader);
                lensStates.texture = &postProcessRT.getTexture();
                lensStates.blendMode = sf::BlendNone;
                float boxArea = (maxX - minX) * (maxY - minY);
                float fullArea = winSz.x * winSz.y;
                if (boxArea < fullArea * 0.55f && lensBoxVB.getVertexCount() == 6) {
                    sf::RenderStates copyStates;
                    copyStates.texture = &postProcessRT.getTexture();
                    copyStates.blendMode = sf::BlendNone;
                    window.draw(screenQuadVB, copyStates);
                    sf::Vertex box[6];
                    box[0].position = {minX, minY};
                    box[0].texCoords = {minX, minY};
                    box[1].position = {maxX, minY};
                    box[1].texCoords = {maxX, minY};
                    box[2].position = {maxX, maxY};
                    box[2].texCoords = {maxX, maxY};
                    box[3].position = {minX, minY};
                    box[3].texCoords = {minX, minY};
                    box[4].position = {maxX, maxY};
                    box[4].texCoords = {maxX, maxY};
                    box[5].position = {minX, maxY};
                    box[5].texCoords = {minX, maxY};
                    if (lensBoxVB.update(box)) {
                        window.draw(lensBoxVB, lensStates);
                    } else {
                        window.draw(screenQuadVB, lensStates);
                    }
                } else {
                    window.draw(screenQuadVB, lensStates);
                }
            } else {
                sf::RenderStates copyStates;
                copyStates.texture = &postProcessRT.getTexture();
                copyStates.blendMode = sf::BlendNone;
                window.draw(screenQuadVB, copyStates);
            }
        }
    }
    void loadConfig() {
        std::ifstream f(get_cfg_path("settings.cfg"));
        std::locale classicLoc = std::locale::classic();
        if (f.is_open()) {
            std::string line, k, v;
            while (std::getline(f, line)) {
                std::stringstream ss(line);
                ss.imbue(classicLoc);
                if (ss >> k) {
                    std::getline(ss, v);
                    if (!v.empty() && v[0] == ' ')
                        v.erase(0, 1);
                    while (!v.empty() && (v.back() == '\r' || v.back() == '\n'))
                        v.pop_back();
                    if (!v.empty()) {
                        if (k == "LANG")
                            isRussian.store(v == "1");
                        else if (k == "RES")
                            cfg.res = std::atoi(v.c_str());
                        else if (k == "GAP")
                            cfg.gap = std::atoi(v.c_str());
                        else if (k == "ROUND")
                            cfg.round = std::atoi(v.c_str());
                        else if (k == "SPEED")
                            cfg.speed = std::atoi(v.c_str());
                        else if (k == "CONVEX")
                            cfg.convex_power = std::atoi(v.c_str());
                        else if (k == "BEVEL")
                            cfg.bevel_ratio = static_cast<float>(std::atof(v.c_str()));
                        else if (k == "FADE")
                            cfg.fade_ms = std::atoi(v.c_str());
                        else if (k == "MUTATION")
                            cfg.mutation_chance = static_cast<float>(std::atof(v.c_str()));
                        else if (k == "MAXTEAMS")
                            cfg.max_teams = std::atoi(v.c_str());
                        else if (k == "AGGRESSION")
                            cfg.aggression = std::atoi(v.c_str());
                        else if (k == "FPS")
                            cfg.fps = std::atoi(v.c_str());
                        else if (k == "VSYNC")
                            cfg.vsync = (v == "1");
                        else if (k == "GLOW")
                            cfg.glow_sigma = static_cast<float>(std::atof(v.c_str()));
                        else if (k == "DUST")
                            cfg.dust = (v == "1");
                        else if (k == "LENSES")
                            cfg.lenses = (v == "1");
                        else if (k == "GLITCH")
                            cfg.glitch = (v == "1");
                        else if (k == "BG_EFFECTS")
                            cfg.bg_effects = (v == "1");
                        else if (k == "MOUSE")
                            cfg.mouse_enabled = (v == "1");
                        else if (k == "ONLY_GLOW")
                            cfg.only_glow = (v == "1");
                        else if (k == "CHROM_AB")
                            cfg.chromatic_aberration = (v == "1");
                        else if (k == "SAVE_WORLD")
                            cfg.save_world = (v == "1");
                        else if (k == "PARALLAX")
                            cfg.parallax_enabled = (v == "1");
                        else if (k == "BG_SAT")
                            cfg.bgSaturation = static_cast<float>(std::atof(v.c_str()));
                        else if (k == "BG_VAL")
                            cfg.bgValue = static_cast<float>(std::atof(v.c_str()));
                        else if (k == "BG_IMAGE_ALPHA")
                            cfg.bg_image_alpha = static_cast<float>(std::atof(v.c_str()));
                        else if (k == "BG_IMAGE")
                            cfg.bg_image_path = utf8ToWide(v);
                    }
                }
            }
            f.close();
        }
        cfg.res = std::clamp(cfg.res, 4, 100);
        cfg.gap = std::clamp(cfg.gap, -50, 50);
        cfg.round = std::clamp(cfg.round, 0, 100);
        cfg.speed = std::clamp(cfg.speed, 0, 500);
        cfg.convex_power = std::clamp(cfg.convex_power, 0, 150);
        cfg.bevel_ratio = std::clamp(cfg.bevel_ratio, 0.0f, 1.0f);
        cfg.fade_ms = std::clamp(cfg.fade_ms, 0, 5000);
        cfg.mutation_chance = std::clamp(cfg.mutation_chance, 0.0f, 50.0f);
        cfg.max_teams = std::clamp(cfg.max_teams, 0, 20);
        cfg.aggression = std::clamp(cfg.aggression, 1, 8);
        cfg.fps = (cfg.fps <= 0) ? 60 : std::clamp(cfg.fps, 15, 144);
        cfg.glow_sigma = std::clamp(cfg.glow_sigma, 0.0f, 100.0f);
        cfg.bgSaturation = std::clamp(cfg.bgSaturation, 0.0f, 100.0f);
        cfg.bgValue = std::clamp(cfg.bgValue, 0.0f, 100.0f);
        cfg.bg_image_alpha = std::clamp(cfg.bg_image_alpha, 0.0f, 100.0f);
        glowWeightsNeedUpdate = true;
        updateColorCache();
        generateCellAtlas();
        LOG_INFO("Engine", "Configuration loaded (Res: " << cfg.res << "px, FPS: " << cfg.fps << ").");
    }
    void saveCurrentConfig() {
        fs::path finalPath = get_cfg_path("settings.cfg");
        fs::path tmpPath = finalPath;
        tmpPath += ".tmp";
        std::ofstream o(tmpPath);
        if (!o.is_open())
            return;
        o.imbue(std::locale::classic());
        o << std::fixed << std::setprecision(4) << "LANG " << (isRussian.load() ? 1 : 0) << "\nRES " << cfg.res
          << "\nGAP " << cfg.gap << "\nROUND " << cfg.round << "\nSPEED " << cfg.speed << "\nCONVEX "
          << cfg.convex_power << "\nBEVEL " << cfg.bevel_ratio << "\nFADE " << cfg.fade_ms << "\nMUTATION "
          << cfg.mutation_chance << "\nMAXTEAMS " << cfg.max_teams << "\nAGGRESSION " << cfg.aggression << "\nFPS "
          << cfg.fps << "\nVSYNC " << (cfg.vsync ? 1 : 0) << "\nGLOW " << cfg.glow_sigma << "\nCHROM_AB "
          << (cfg.chromatic_aberration ? 1 : 0) << "\nDUST " << (cfg.dust ? 1 : 0) << "\nLENSES "
          << (cfg.lenses ? 1 : 0) << "\nGLITCH " << (cfg.glitch ? 1 : 0) << "\nBG_EFFECTS " << (cfg.bg_effects ? 1 : 0)
          << "\nMOUSE " << (cfg.mouse_enabled ? 1 : 0) << "\nONLY_GLOW " << (cfg.only_glow ? 1 : 0) << "\nSAVE_WORLD "
          << (cfg.save_world ? 1 : 0) << "\nPARALLAX " << (cfg.parallax_enabled ? 1 : 0) << "\nBG_SAT "
          << cfg.bgSaturation << "\nBG_VAL " << cfg.bgValue << "\nBG_IMAGE_ALPHA " << cfg.bg_image_alpha << "\n";
        if (!cfg.bg_image_path.empty()) {
            o << "BG_IMAGE " << wideToUtf8(cfg.bg_image_path) << "\n";
        }
        o.close();
        std::error_code ec;
        std::filesystem::rename(tmpPath, finalPath, ec);
    }
    Config &getCfg() { return cfg; }
    int getCols() { return cols; }
    int getRows() { return rows; }
};

void renderSettingsWindow(sf::RenderWindow &sWin, SyncedLifeEngine &eng, int &rAP, sf::RectangleShape &sb,
                          sf::RectangleShape &chk, sf::CircleShape &sk, sf::Text &txt) {
    while (const std::optional<sf::Event> sev = sWin.pollEvent()) {
        if (sev->is<sf::Event::Closed>()) {
            eng.saveCurrentConfig();
            sWin.close();
            showSettings.store(false);
            return;
        } else if (const auto *kp = sev->getIf<sf::Event::KeyPressed>()) {
            if (kp->control && kp->code == sf::Keyboard::Key::V) {
                std::wstring path = getClipboardFilePathWin();
                std::error_code ec;
                if (!path.empty() && fs::is_regular_file(fs::path(path), ec)) {
                    std::lock_guard<std::mutex> lock(win_mutex);
                    g_wallpaperRequestGen.fetch_add(1, std::memory_order_relaxed);
                    g_pendingWallpaperPath = path;
                    g_pendingWallpaperImage.reset();
                    needWallpaperReload.store(true);
                }
            }
        }
    }
    bool pr = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    if (!pr) {
        eng.activeSliderId = SyncedLifeEngine::ID_NONE;
    }
    static sf::Clock uiRC;
    if (uiRC.getElapsedTime().asMilliseconds() > 16) {
        uiRC.restart();
        sWin.clear({28, 23, 59});
        sf::Vector2i m = sf::Mouse::getPosition(sWin);
        bool canI = sWin.hasFocus();
        int oY = 10;
        Config &cRef = eng.getCfg();
        bool localIsRussian = isRussian.load();
        float fR = static_cast<float>(cRef.res), fG = static_cast<float>(cRef.gap),
              fRn = static_cast<float>(cRef.round), fS = static_cast<float>(500 - cRef.speed),
              fA = static_cast<float>(cRef.aggression), fMT = static_cast<float>(cRef.max_teams),
              fFps = static_cast<float>(cRef.fps), fC = static_cast<float>(cRef.convex_power),
              fF = static_cast<float>(cRef.fade_ms);
        auto drawH = [&](int y, const wchar_t *ru, const wchar_t *en) {
            txt.setCharacterSize(10);
            txt.setStyle(sf::Text::Bold);
            txt.setFillColor({60, 204, 232, 200});
            txt.setString(localIsRussian ? ru : en);
            txt.setPosition({25.f, static_cast<float>(y + oY)});
            sWin.draw(txt);
        };
        auto drawS = [&](int y, float v, float minV, float maxV, const wchar_t *ru, const wchar_t *en, const wchar_t *u,
                         SyncedLifeEngine::SliderID slider_id, float st = 1.0f,
                         bool is_d = false) -> std::pair<bool, float> {
            bool changed = false;
            float sW = 330.f, sX = 25.f, cY = static_cast<float>(y + oY);
            sf::FloatRect sA({sX - 10.f, cY + 10.f}, {sW + 20.f, 20.f});
            if (!is_d && canI && pr) {
                if (eng.activeSliderId == SyncedLifeEngine::ID_NONE && sA.contains(static_cast<sf::Vector2f>(m)))
                    eng.activeSliderId = slider_id;
                if (eng.activeSliderId == slider_id) {
                    float candidateV = std::clamp(
                        std::round(
                            (minV + (std::clamp((static_cast<float>(m.x) - sX) / sW, 0.f, 1.f)) * (maxV - minV)) / st) *
                            st,
                        minV, maxV);
                    if (candidateV != v) {
                        v = candidateV;
                        changed = true;
                    }
                }
            }
            float lineOffset = (slider_id == SyncedLifeEngine::ID_FPS) ? 26.f : 22.f;
            sb.setSize({sW, 1.f});
            sb.setPosition({sX, cY + lineOffset});
            sb.setFillColor(is_d ? sf::Color(50, 50, 50) : sf::Color(68, 57, 130));
            sk.setPosition({sX + ((v - minV) / (maxV - minV)) * sW, cY + lineOffset});
            sk.setFillColor(is_d ? sf::Color(65, 65, 65) : sf::Color(60, 204, 232));
            float disp = (slider_id == SyncedLifeEngine::ID_BEVEL) ? v * 100.f : v;
            txt.setCharacterSize(13);
            txt.setStyle(sf::Text::Regular);
            std::wstring valStr =
                std::to_wstring(static_cast<int>(disp)) + (u[0] != L'\0' ? (std::wstring(L" ") + u) : L"");
            std::wstring labelStr = std::wstring(localIsRussian ? ru : en) + L": " + valStr;
            txt.setString(labelStr);
            txt.setPosition({sX, cY});
            txt.setFillColor(is_d ? sf::Color(95, 82, 165) : sf::Color(230, 230, 230));
            sWin.draw(txt);
            sWin.draw(sb);
            sWin.draw(sk);
            return {changed, v};
        };
        auto drawC = [&](float x, int y, bool v, const wchar_t *ru, const wchar_t *en,
                         bool is_d = false) -> std::pair<bool, bool> {
            bool changed = false;
            float cY = static_cast<float>(y + oY);
            chk.setSize({18.f, 18.f});
            chk.setPosition({x, cY + 2.f});
            chk.setOutlineThickness(1);
            chk.setOutlineColor(is_d ? sf::Color(60, 60, 60) : sf::Color(95, 82, 165));
            chk.setFillColor(v ? (is_d ? sf::Color(38, 31, 78) : sf::Color(60, 204, 232)) : sf::Color::Transparent);
            sf::FloatRect boxHitbox({x, cY + 2.f}, {18.f, 18.f});
            if (!is_d && canI && pr && !wasP &&
                boxHitbox.contains(sf::Vector2f{static_cast<float>(m.x), static_cast<float>(m.y)})) {
                v = !v;
                changed = true;
            }
            txt.setString(localIsRussian ? ru : en);
            txt.setCharacterSize(12);
            txt.setPosition({x + 26.f, cY + 2.f});
            txt.setFillColor(is_d ? sf::Color(68, 57, 130) : sf::Color::White);
            sWin.draw(chk);
            sWin.draw(txt);
            return {changed, v};
        };
        drawH(10, L"ПАРАМЕТРЫ МИРА:", L"WORLD SETTINGS:");
        if (auto [ch, val] =
                drawS(35, fS, 0, 500, L"Скорость симуляции", L"Simulation speed", L"", SyncedLifeEngine::ID_SPD);
            ch) {
            cRef.speed = 500 - static_cast<int>(val);
        }
        if (auto [ch, val] =
                drawS(70, fA, 1, 8, L"Агрессия команд", L"Team aggression", L"", SyncedLifeEngine::ID_AGGR);
            ch) {
            cRef.aggression = static_cast<int>(val);
        }
        if (auto [ch, val] = drawS(105, cRef.mutation_chance, 0.f, 50.f, L"Вероятность мутации", L"Mutation chance",
                                   L"%", SyncedLifeEngine::ID_MUT, 1.0f);
            ch) {
            cRef.mutation_chance = val;
        }
        if (auto [ch, val] = drawS(140, fMT, 0, 20, L"Лимит команд", L"Team limit", L"", SyncedLifeEngine::ID_TEAMS);
            ch) {
            cRef.max_teams = static_cast<int>(val);
        }
        if (auto [ch, val] = drawS(175, fFps, 15, 144, L"Максимальный FPS", L"Max FPS", L"", SyncedLifeEngine::ID_FPS,
                                   1.0f, cRef.vsync);
            ch) {
            cRef.fps = static_cast<int>(val);
        }
        std::wstring vsyncLabel = L"VSync";
        txt.setCharacterSize(12);
        txt.setStyle(sf::Text::Regular);
        txt.setString(vsyncLabel);
        float vsyncX = 355.f - (26.f + txt.getLocalBounds().size.x + txt.getLocalBounds().position.x);
        if (auto [ch, val] = drawC(vsyncX, 171, cRef.vsync, vsyncLabel.c_str(), vsyncLabel.c_str()); ch) {
            cRef.vsync = val;
        }
        drawH(220, L"ВИЗУАЛИЗАЦИЯ КЛЕТОК:", L"CELL VISUALS:");
        if (auto [ch, val] = drawS(245, fR, 4, 100, L"Размер клетки", L"Cell size", L"px", SyncedLifeEngine::ID_RES);
            ch) {
            cRef.res = static_cast<int>(val);
            int maxGapForNewRes = cRef.res - 2;
            if (cRef.gap > maxGapForNewRes) {
                cRef.gap = maxGapForNewRes;
            }
            eng.glowWeightsNeedUpdate = true;
        }
        int currentResValid = std::max(4, cRef.res);
        int maxGap = currentResValid - 2;
        if (auto [ch, val] =
                drawS(280, fG, -50.f, 50.f, L"Зазор между клетками", L"Cell gap", L"px", SyncedLifeEngine::ID_GAP);
            ch) {
            cRef.gap = std::clamp(static_cast<int>(val), -50, maxGap);
            eng.staticBufferNeedsUpdate = true;
            eng.worldChanged = true;
        }
        bool needLiveAtlasUpdate = false;
        if (auto [ch, val] =
                drawS(315, fRn, 0.f, 100.f, L"Скругление клеток", L"Cell rounding", L"px", SyncedLifeEngine::ID_ROUND);
            ch) {
            cRef.round = static_cast<int>(val);
            eng.glowWeightsNeedUpdate = true;
            needLiveAtlasUpdate = true;
        }
        if (auto [ch, val] = drawS(350, cRef.bevel_ratio, 0.f, 1.f, L"Ширина фаски", L"Bevel width", L"%",
                                   SyncedLifeEngine::ID_BEVEL, 1.f / 330.f);
            ch) {
            cRef.bevel_ratio = std::clamp(val, 0.f, 1.f);
            eng.glowWeightsNeedUpdate = true;
            needLiveAtlasUpdate = true;
        }
        if (auto [ch, val] = drawS(385, fC, 0.f, 150.f, L"Объем фаски", L"Bevel extrusion", L"",
                                   SyncedLifeEngine::ID_CONVEX, 1.f, (cRef.bevel_ratio == 0.f));
            ch) {
            cRef.convex_power = static_cast<int>(val);
            eng.glowWeightsNeedUpdate = true;
            needLiveAtlasUpdate = true;
        }
        if (needLiveAtlasUpdate) {
            eng.generateCellAtlas();
            eng.updateColorCache();
            eng.worldChanged = true;
            eng.needsResort = true;
        }
        drawH(430, L"ЭФФЕКТЫ:", L"VISUAL EFFECTS:");
        if (auto [ch, val] = drawS(455, cRef.glow_sigma, 0.f, 100.f, L"Свечение клеток", L"Cell glow", L"",
                                   SyncedLifeEngine::ID_GLOW);
            ch) {
            cRef.glow_sigma = val;
            eng.glowWeightsNeedUpdate = true;
        }
        bool gA = (cRef.glow_sigma >= 0.5f);
        if (!gA && cRef.only_glow) {
            cRef.only_glow = false;
        }
        if (auto [ch, val] = drawC(25, 490, cRef.only_glow, L"Только свечение", L"Only glow", !gA); ch) {
            cRef.only_glow = val;
            if (val)
                eng.glitchCells.clear();
        }
        if (auto [ch, val] =
                drawC(175, 490, cRef.chromatic_aberration, L"Хроматическая аберрация", L"Glow aberration", !gA);
            ch) {
            cRef.chromatic_aberration = val;
            eng.glowWeightsNeedUpdate = true;
        }
        if (auto [ch, val] = drawS(525, fF, 0, 5000, L"Плавное угасание клеток", L"Cell fade out", L"ms",
                                   SyncedLifeEngine::ID_FADE, 10.f);
            ch) {
            cRef.fade_ms = static_cast<int>(val);
        }
        if (auto [ch, val] =
                drawC(25, 560, cRef.bg_effects, L"Лучи и виньетка", L"Rays & vignette", (cRef.bgValue <= 0.1f));
            ch) {
            cRef.bg_effects = val;
        }
        if (auto [ch, val] = drawC(175, 560, cRef.dust, L"Частицы пыли", L"Dust particles"); ch) {
            cRef.dust = val;
        }
        if (auto [ch, val] = drawC(25, 590, cRef.lenses, L"Ударные волны", L"Shockwave lenses"); ch) {
            cRef.lenses = val;
            if (!val) {
                eng.spawnLenses.clear();
                eng.postProcessRT = sf::RenderTexture();
            } else if (eng.postProcessRT.getSize().x == 0) {
                if (eng.postProcessRT.resize({std::max(1u, static_cast<unsigned int>(eng.totalW)),
                                              std::max(1u, static_cast<unsigned int>(eng.totalH))})) {
                    eng.postProcessRT.setSmooth(true);
                    eng.postProcessRT.clear(sf::Color::Transparent);
                    eng.postProcessRT.display();
                }
            }
        }
        if (auto [ch, val] = drawC(175, 590, cRef.glitch, L"Цифровой шум", L"Digital glitch", cRef.only_glow); ch) {
            cRef.glitch = val;
            if (!val)
                eng.glitchCells.clear();
        }
        drawH(630, L"ДИНАМИЧЕСКИЙ ФОН И УПРАВЛЕНИЕ:", L"BACKGROUND & CONTROLS:");
        if (auto [ch, val] = drawS(655, cRef.bgValue, 0.f, 100.f, L"Яркость фона", L"Background brightness", L"%",
                                   SyncedLifeEngine::ID_BGV);
            ch) {
            cRef.bgValue = val;
            eng.currentRuntimeBgColor = fromHSV(eng.currentBgHue, cRef.bgSaturation / 100.f, cRef.bgValue / 100.f);
        }
        if (auto [ch, val] = drawS(690, cRef.bgSaturation, 0.f, 100.f, L"Насыщенность фона", L"Background saturation",
                                   L"%", SyncedLifeEngine::ID_BGS, 1.f, (cRef.bgValue == 0.f));
            ch) {
            cRef.bgSaturation = val;
            eng.currentRuntimeBgColor = fromHSV(eng.currentBgHue, cRef.bgSaturation / 100.f, cRef.bgValue / 100.f);
        }
        {
            float btnY = static_cast<float>(730 + oY);
            bool picking = isPickingWallpaper.load();
            bool hasImg = !cRef.bg_image_path.empty();
            float mainBtnW = hasImg ? 296.f : 330.f;
            sf::RectangleShape btnImg({mainBtnW, 24.f});
            btnImg.setPosition({25.f, btnY});
            bool hImg = canI && !picking && btnImg.getGlobalBounds().contains(static_cast<sf::Vector2f>(m));
            btnImg.setFillColor(picking ? sf::Color(38, 31, 78)
                                        : (hImg ? sf::Color(78, 65, 148) : sf::Color(59, 49, 115)));
            btnImg.setOutlineThickness(1.f);
            btnImg.setOutlineColor(hImg ? sf::Color(95, 82, 165) : sf::Color(78, 65, 148));
            sWin.draw(btnImg);
            sf::String btnLabel;
            if (picking) {
                btnLabel = localIsRussian ? L"Выбор файла..." : L"Selecting file...";
            } else if (hasImg) {
                std::wstring fname = fs::path(cRef.bg_image_path).filename().wstring();
                if (fname.size() > 28) {
                    fname.resize(25);
                    fname += L"...";
                }
                btnLabel = fname;
            } else {
                btnLabel = localIsRussian ? L"Загрузить подложку... [Ctrl+V]" : L"Load backdrop... [Ctrl+V]";
            }
            sf::Text btnTxt(globalFont, btnLabel, 12);
            btnTxt.setStyle(sf::Text::Regular);
            btnTxt.setFillColor(picking ? sf::Color(95, 82, 165) : sf::Color(230, 230, 230));
            sf::FloatRect tb = btnTxt.getLocalBounds();
            btnTxt.setPosition({std::round(25.f + (mainBtnW - tb.size.x) * 0.5f - tb.position.x),
                                std::round(btnY + (24.f - tb.size.y) * 0.5f - tb.position.y)});
            sWin.draw(btnTxt);
            if (hImg && pr && !wasP) {
                bool ruCopy = localIsRussian;
                HWND hOwner = static_cast<HWND>(sWin.getNativeHandle());
                uint64_t reqGen = g_wallpaperRequestGen.fetch_add(1, std::memory_order_relaxed) + 1;
                isPickingWallpaper.store(true);
                std::thread([ruCopy, hOwner, reqGen]() {
                    std::wstring chosen = openImageFileDialogWin(ruCopy, hOwner);
                    if (chosen.empty()) {
                        std::wstring fromClip = getClipboardFilePathWin();
                        std::error_code ec;
                        if (!fromClip.empty() && fs::is_regular_file(fs::path(fromClip), ec)) {
                            chosen = fromClip;
                        }
                    }
                    if (!chosen.empty()) {
                        sf::Image decoded;
                        if (decoded.loadFromFile(fs::path(chosen))) {
                            std::lock_guard<std::mutex> lock(win_mutex);
                            if (g_wallpaperRequestGen.load(std::memory_order_relaxed) == reqGen) {
                                g_pendingWallpaperPath = chosen;
                                g_pendingWallpaperImage = std::move(decoded);
                                needWallpaperReload.store(true);
                            }
                        }
                    }
                    isPickingWallpaper.store(false);
                }).detach();
            }
            if (hasImg) {
                sf::RectangleShape btnClear({28.f, 24.f});
                btnClear.setPosition({327.f, btnY});
                bool hClr = canI && !picking && btnClear.getGlobalBounds().contains(static_cast<sf::Vector2f>(m));
                btnClear.setFillColor(hClr ? sf::Color(150, 50, 60) : sf::Color(95, 40, 55));
                btnClear.setOutlineThickness(1.f);
                btnClear.setOutlineColor(sf::Color(130, 55, 70));
                sWin.draw(btnClear);
                sf::Text clrTxt(globalFont, L"X", 11);
                clrTxt.setStyle(sf::Text::Bold);
                clrTxt.setFillColor(sf::Color::White);
                sf::FloatRect cb = clrTxt.getLocalBounds();
                clrTxt.setPosition({std::round(327.f + (28.f - cb.size.x) * 0.5f - cb.position.x),
                                    std::round(btnY + (24.f - cb.size.y) * 0.5f - cb.position.y)});
                sWin.draw(clrTxt);
                if (hClr && pr && !wasP) {
                    std::lock_guard<std::mutex> lock(win_mutex);
                    g_wallpaperRequestGen.fetch_add(1, std::memory_order_relaxed);
                    g_pendingWallpaperPath.clear();
                    g_pendingWallpaperImage.reset();
                    needWallpaperReload.store(true);
                }
            }
        }
        if (auto [ch, val] = drawS(762, cRef.bg_image_alpha, 0.f, 100.f, L"Прозрачность подложки", L"Backdrop opacity",
                                   L"%", SyncedLifeEngine::ID_BGIMG_ALPHA, 1.f, cRef.bg_image_path.empty());
            ch) {
            cRef.bg_image_alpha = val;
            eng.worldChanged = true;
        }
        if (auto [ch, val] = drawC(25, 800, cRef.parallax_enabled, L"Параллакс", L"Parallax"); ch) {
            cRef.parallax_enabled = val;
            if (val && eng.hasUserWallpaper && !cRef.bg_image_path.empty()) {
                std::lock_guard<std::mutex> lock(win_mutex);
                g_wallpaperRequestGen.fetch_add(1, std::memory_order_relaxed);
                g_pendingWallpaperPath = cRef.bg_image_path;
                g_pendingWallpaperImage.reset();
                needWallpaperReload.store(true);
            }
            eng.worldChanged = true;
        }
        if (auto [ch, val] = drawC(145, 800, cRef.mouse_enabled, L"Клик мыши", L"Mouse spawn"); ch) {
            cRef.mouse_enabled = val;
        }
        if (auto [ch, val] = drawC(265, 800, cRef.save_world, L"Автосохр.", L"Save world"); ch) {
            cRef.save_world = val;
        }
        if (!pr && wasP) {
            bool needFullRestart = false;
            eng.generateCellAtlas();
            eng.needsResort = true;
            if (cRef.res != rAP) {
                needFullRestart = true;
            } else {
                eng.saveWorldState();
            }
            if (needFullRestart) {
                keepColorsOnRestart.store(true);
                needRestart.store(true);
                rAP = cRef.res;
            }
            eng.activeSliderId = SyncedLifeEngine::ID_NONE;
        }
        wasP = pr;
        sWin.display();
    }
}

struct ResolutionPreset {
    const wchar_t *label;
    unsigned int width;
    unsigned int height;
    bool fullscreen;
};

int APIENTRY WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    LANGID sysLangId = GetUserDefaultUILanguage();
    isRussian.store(PRIMARYLANGID(sysLangId) == LANG_RUSSIAN);
    unsigned int curW = 1280;
    unsigned int curH = 720;
    bool isFullscreen = false;
    int activePresetIdx = 1;
    const std::vector<ResolutionPreset> presets = {{L"800x600", 800, 600, false},
                                                   {L"1280x720", 1280, 720, false},
                                                   {L"1600x900", 1600, 900, false},
                                                   {L"1920x1080", 1920, 1080, false},
                                                   {L"Fullscreen", 0, 0, true}};
    sf::RenderWindow win(sf::VideoMode({curW, curH}), L"Syntropy Core", sf::Style::Default);
    setIcon(win);
    HRSRC hRes = FindResourceA(GetModuleHandle(nullptr), "MYFONT", (LPCSTR)RT_RCDATA);
    if (hRes) {
        HGLOBAL hD = LoadResource(GetModuleHandle(nullptr), hRes);
        if (!globalFont.openFromMemory(LockResource(hD), SizeofResource(GetModuleHandle(nullptr), hRes))) {
            LOG_WARN("Resource", "Failed to load embedded font MYFONT from resource.");
        }
    }
    unsigned int maxTexSize = sf::Texture::getMaximumSize();
    if (!sf::Shader::isAvailable() || maxTexSize < 2048) {
        LOG_ERROR("GPU", "Unsupported GPU/OpenGL (Shaders: " << (sf::Shader::isAvailable() ? "OK" : "NO")
                                                             << ", MaxTextureSize: " << maxTexSize << "). Exiting...");
        return 1;
    }
    SyncedLifeEngine eng(static_cast<int>(curW), static_cast<int>(curH));
    if (!eng.getCfg().bg_image_path.empty()) {
        std::error_code ec;
        fs::path wpPath(eng.getCfg().bg_image_path);
        if (fs::is_regular_file(wpPath, ec)) {
            eng.loadUserWallpaper(wpPath);
        }
    }
    static int rAP = eng.getCfg().res;
    sf::RenderTexture frameBuffer;
    if (!frameBuffer.resize({curW, curH}))
        return 1;
    sf::Sprite frameBufferSpr(frameBuffer.getTexture());
    sf::RenderWindow sWin;
    sf::RectangleShape sb({360.f, 2.f}), chk({16.f, 16.f});
    sf::CircleShape sk(7.f);
    sk.setFillColor({60, 204, 232});
    sk.setOrigin({7.f, 7.f});
    sf::Text txt(globalFont);
    auto applyWindowResolution = [&](unsigned int newW, unsigned int newH, bool fsMode, int presetIdx) {
        isFullscreen = fsMode;
        activePresetIdx = presetIdx;
        if (fsMode) {
            sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
            curW = desktop.size.x;
            curH = desktop.size.y;
            win.create(desktop, L"Syntropy Core", sf::State::Fullscreen);
        } else {
            curW = std::max(640u, newW);
            curH = std::max(480u, newH);
            win.create(sf::VideoMode({curW, curH}), L"Syntropy Core", sf::Style::Default);
        }
        setIcon(win);
        win.setView(sf::View(sf::FloatRect({0.f, 0.f}, {static_cast<float>(curW), static_cast<float>(curH)})));
        (void)frameBuffer.resize({curW, curH});
        frameBufferSpr.setTexture(frameBuffer.getTexture(), true);
        eng.resizeCanvas(static_cast<int>(curW), static_cast<int>(curH));
    };
    constexpr float TOP_BAR_H = 34.0f;
    bool wasMainMouseDown = false;
    int lastAppliedFps = -1;
    int lastAppliedVsync = -1;
    while (win.isOpen()) {
        bool ru = isRussian.load();
        sf::Vector2i mousePos = sf::Mouse::getPosition(win);
        sf::Vector2f mousePosF(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));
        bool isMouseDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
        while (const std::optional ev = win.pollEvent()) {
            if (ev->is<sf::Event::Closed>()) {
                win.close();
            } else if (const auto *rs = ev->getIf<sf::Event::Resized>()) {
                if (!isFullscreen && rs->size.x >= 400 && rs->size.y >= 300) {
                    curW = rs->size.x;
                    curH = rs->size.y;
                    activePresetIdx = -1;
                    for (size_t i = 0; i < presets.size(); ++i) {
                        if (!presets[i].fullscreen && presets[i].width == curW && presets[i].height == curH) {
                            activePresetIdx = static_cast<int>(i);
                            break;
                        }
                    }
                    win.setView(
                        sf::View(sf::FloatRect({0.f, 0.f}, {static_cast<float>(curW), static_cast<float>(curH)})));
                    (void)frameBuffer.resize({curW, curH});
                    frameBufferSpr.setTexture(frameBuffer.getTexture(), true);
                    eng.resizeCanvas(static_cast<int>(curW), static_cast<int>(curH));
                }
            } else if (const auto *kp = ev->getIf<sf::Event::KeyPressed>()) {
                if (kp->code == sf::Keyboard::Key::Space) {
                    bool nextP = !isPaused.load();
                    isPaused.store(nextP);
                    if (!nextP) {
                        eng.needsResort = true;
                        eng.glowWeightsNeedUpdate = true;
                    }
                } else if (kp->code == sf::Keyboard::Key::R) {
                    needRestart.store(true);
                } else if (kp->code == sf::Keyboard::Key::F11) {
                    if (isFullscreen) {
                        applyWindowResolution(1280, 720, false, 1);
                    } else {
                        applyWindowResolution(0, 0, true, 4);
                    }
                } else if (kp->code == sf::Keyboard::Key::Escape && isFullscreen) {
                    applyWindowResolution(1280, 720, false, 1);
                }
            } else if (const auto *mb = ev->getIf<sf::Event::MouseButtonPressed>()) {
                if (mb->button == sf::Mouse::Button::Left && mb->position.y > static_cast<int>(TOP_BAR_H)) {
                    Config &c = eng.getCfg();
                    if (c.mouse_enabled && !isPaused.load()) {
                        int res = std::max(1, c.res);
                        sf::Vector2f camOff = eng.getCameraOffset();
                        int tx = static_cast<int>(std::floor((static_cast<float>(mb->position.x) + camOff.x) /
                                                             static_cast<float>(res))) +
                                 static_cast<int>(eng.cachedPadX);
                        int ty = static_cast<int>(std::floor((static_cast<float>(mb->position.y) + camOff.y) /
                                                             static_cast<float>(res))) +
                                 static_cast<int>(eng.cachedPadY);
                        int cols = eng.getCols(), rows = eng.getRows();
                        if (tx >= 0 && tx < cols && ty >= 0 && ty < rows) {
                            int tId = 0;
                            auto &aMap = eng.getAliveMap();
                            auto &tMap = eng.getTeamMap();
                            size_t mapBounds = aMap.size();
                            for (int i = 0; i < 25; i++) {
                                int nx = (tx + (i % 5) - 2 + cols) % cols;
                                int ny = (ty + (i / 5) - 2 + rows) % rows;
                                size_t ix = (size_t)ny * cols + nx;
                                if (ix < mapBounds && aMap[ix]) {
                                    tId = tMap[ix];
                                    break;
                                }
                            }
                            if (tId > 0) {
                                eng.spawnCluster(tx, ty, tId);
                                eng.worldChanged = true;
                                eng.needsResort = true;
                            }
                        }
                    }
                }
            }
        }
        if (showSettings.load()) {
            if (!sWin.isOpen()) {
                unsigned int sh = 850;
                sWin.create(sf::VideoMode({380, sh}), ru ? L"Настройки" : L"Settings", sf::Style::Close);
                setIcon(sWin);
                sWin.setFramerateLimit(0);
                rAP = eng.getCfg().res;
                sf::Vector2i mainPos = win.getPosition();
                sWin.setPosition({mainPos.x + 24, mainPos.y + 50});
            }
            renderSettingsWindow(sWin, eng, rAP, sb, chk, sk, txt);
        } else if (sWin.isOpen()) {
            sWin.close();
        }
        if (needWallpaperReload.exchange(false)) {
            std::wstring chosenPath;
            std::optional<sf::Image> decodedImg;
            {
                std::lock_guard<std::mutex> lock(win_mutex);
                chosenPath = g_pendingWallpaperPath;
                decodedImg = std::move(g_pendingWallpaperImage);
                g_pendingWallpaperImage.reset();
            }
            eng.getCfg().bg_image_path = chosenPath;
            if (chosenPath.empty()) {
                eng.clearUserWallpaper();
            } else if (decodedImg.has_value()) {
                if (eng.loadUserWallpaperFromImage(*decodedImg)) {
                    LOG_INFO("Render", "Background image updated: " << wideToUtf8(chosenPath));
                } else {
                    eng.clearUserWallpaper();
                }
            } else {
                std::error_code ec;
                fs::path wpPath(chosenPath);
                if (fs::is_regular_file(wpPath, ec) && eng.loadUserWallpaper(wpPath)) {
                    LOG_INFO("Render", "Background image updated: " << wideToUtf8(chosenPath));
                } else {
                    eng.clearUserWallpaper();
                }
            }
            eng.saveCurrentConfig();
            eng.worldChanged = true;
        }
        if (needRestart.exchange(false)) {
            std::error_code ec;
            fs::path p = get_cfg_path("world.dat");
            if (fs::exists(p, ec))
                fs::remove(p, ec);
            eng.restart(keepColorsOnRestart.load(), true);
            rAP = eng.getCfg().res;
            keepColorsOnRestart.store(false);
            eng.worldChanged = true;
            eng.glowWeightsNeedUpdate = true;
        }
        int rawConfigFps = eng.getCfg().fps;
        bool rawConfigVsync = eng.getCfg().vsync;
        bool uiWindowOpen = sWin.isOpen();
        int vsyncInt = (rawConfigVsync && !uiWindowOpen) ? 1 : 0;
        if (rawConfigFps != lastAppliedFps || vsyncInt != lastAppliedVsync) {
            if (vsyncInt == 1) {
                win.setFramerateLimit(0);
                win.setVerticalSyncEnabled(true);
            } else {
                win.setVerticalSyncEnabled(false);
                win.setFramerateLimit(static_cast<unsigned int>(rawConfigFps));
            }
            lastAppliedFps = rawConfigFps;
            lastAppliedVsync = vsyncInt;
        }
        if (!isPaused.load()) {
            if (eng.glowWeightsNeedUpdate) {
                eng.generateCellAtlas();
                eng.updateColorCache();
                eng.staticBufferNeedsUpdate = true;
                eng.worldChanged = true;
                eng.glowWeightsNeedUpdate = false;
            }
            eng.update();
        } else if (eng.worldChanged || eng.glowWeightsNeedUpdate) {
            if (eng.glowWeightsNeedUpdate) {
                eng.generateCellAtlas();
                eng.updateColorCache();
                eng.staticBufferNeedsUpdate = true;
            }
            eng.worldChanged = false;
            eng.glowWeightsNeedUpdate = false;
        }
        eng.render(frameBuffer, win);
        frameBuffer.display();
        win.clear(eng.currentRuntimeBgColor);
        if (eng.screenQuadVB.getVertexCount() == 6) {
            sf::RenderStates wpSt;
            wpSt.texture = &frameBuffer.getTexture();
            wpSt.blendMode = sf::BlendNone;
            win.draw(eng.screenQuadVB, wpSt);
        } else {
            win.draw(frameBufferSpr);
        }
        sf::RectangleShape topBar({static_cast<float>(curW), TOP_BAR_H});
        topBar.setPosition({0.f, 0.f});
        topBar.setFillColor(sf::Color(18, 14, 41, 215));
        win.draw(topBar);
        sf::RectangleShape topLine({static_cast<float>(curW), 1.f});
        topLine.setPosition({0.f, TOP_BAR_H});
        topLine.setFillColor(sf::Color(60, 204, 232, 90));
        win.draw(topLine);
        bool canClickTop = win.hasFocus() && isMouseDown && !wasMainMouseDown;
        float xCursor = 10.f;
        sf::Text barLabel(globalFont, ru ? L"Разрешение:" : L"Resolution:", 12);
        barLabel.setFillColor(sf::Color(170, 165, 210));
        barLabel.setPosition({xCursor, 9.f});
        win.draw(barLabel);
        xCursor += barLabel.getLocalBounds().size.x + 10.f;
        auto drawTopBtn = [&](const sf::String &label, float btnW, bool active,
                              sf::Color accent = {60, 204, 232}) -> bool {
            sf::RectangleShape btn({btnW, 22.f});
            btn.setPosition({xCursor, 6.f});
            bool hover = win.hasFocus() && btn.getGlobalBounds().contains(mousePosF);
            if (active) {
                btn.setFillColor(sf::Color(55, 95, 130, 235));
                btn.setOutlineColor(accent);
            } else if (hover) {
                btn.setFillColor(sf::Color(78, 65, 148, 230));
                btn.setOutlineColor(sf::Color(120, 105, 195));
            } else {
                btn.setFillColor(sf::Color(42, 35, 86, 210));
                btn.setOutlineColor(sf::Color(78, 65, 148));
            }
            btn.setOutlineThickness(1.f);
            win.draw(btn);
            sf::Text bTxt(globalFont, label, 11);
            bTxt.setFillColor(active ? sf::Color::White : sf::Color(225, 225, 235));
            sf::FloatRect tb = bTxt.getLocalBounds();
            bTxt.setPosition({std::round(xCursor + (btnW - tb.size.x) * 0.5f - tb.position.x),
                              std::round(6.f + (22.f - tb.size.y) * 0.5f - tb.position.y)});
            win.draw(bTxt);
            xCursor += btnW + 6.f;
            return hover && canClickTop;
        };
        for (size_t i = 0; i < presets.size(); ++i) {
            sf::String pLabel =
                (presets[i].fullscreen && ru) ? sf::String(L"Полный экран") : sf::String(presets[i].label);
            float bw = presets[i].fullscreen ? (ru ? 88.f : 74.f) : 72.f;
            if (drawTopBtn(pLabel, bw, activePresetIdx == static_cast<int>(i))) {
                applyWindowResolution(presets[i].width, presets[i].height, presets[i].fullscreen, static_cast<int>(i));
            }
        }
        float rightX = static_cast<float>(curW) - 10.f;
        auto drawRightBtn = [&](const sf::String &label, float btnW, bool active) -> bool {
            rightX -= btnW;
            sf::RectangleShape btn({btnW, 22.f});
            btn.setPosition({rightX, 6.f});
            bool hover = win.hasFocus() && btn.getGlobalBounds().contains(mousePosF);
            btn.setFillColor(active ? sf::Color(55, 95, 130, 235)
                                    : (hover ? sf::Color(78, 65, 148, 230) : sf::Color(42, 35, 86, 210)));
            btn.setOutlineThickness(1.f);
            btn.setOutlineColor(active ? sf::Color(60, 204, 232) : sf::Color(78, 65, 148));
            win.draw(btn);
            sf::Text bTxt(globalFont, label, 11);
            bTxt.setFillColor(sf::Color::White);
            sf::FloatRect tb = bTxt.getLocalBounds();
            bTxt.setPosition({std::round(rightX + (btnW - tb.size.x) * 0.5f - tb.position.x),
                              std::round(6.f + (22.f - tb.size.y) * 0.5f - tb.position.y)});
            win.draw(bTxt);
            rightX -= 6.f;
            return hover && canClickTop;
        };
        if (drawRightBtn(ru ? L"Параметры" : L"Settings", 78.f, showSettings.load())) {
            bool nextS = !showSettings.load();
            showSettings.store(nextS);
            if (!nextS && sWin.isOpen()) {
                eng.saveCurrentConfig();
                sWin.close();
            }
        }
        if (drawRightBtn(ru ? L"Рестарт" : L"Restart", 66.f, false)) {
            needRestart.store(true);
        }
        if (drawRightBtn(ru ? L"Пауза" : L"Pause", 58.f, isPaused.load())) {
            bool nextP = !isPaused.load();
            isPaused.store(nextP);
            if (!nextP) {
                eng.needsResort = true;
                eng.glowWeightsNeedUpdate = true;
            }
        }
        if (drawRightBtn(ru ? L"EN" : L"RU", 32.f, false)) {
            isRussian.store(!ru);
            eng.saveCurrentConfig();
        }
        wasMainMouseDown = isMouseDown;
        win.display();
    }
    if (sWin.isOpen())
        sWin.close();
    eng.saveWorldState();
    eng.saveCurrentConfig();
    LOG_INFO("System", "Syntropy Core (Windows) shutdown complete.");
    return 0;
}
