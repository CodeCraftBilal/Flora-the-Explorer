#ifndef FLORATHEEXPLORER_GRAPHICS_TYPES_H
#define FLORATHEEXPLORER_GRAPHICS_TYPES_H

namespace flora {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;

    constexpr bool contains(float px, float py) const {
        return px >= x && px <= (x + w) && py >= y && py <= (y + h);
    }

    constexpr float centerX() const { return x + w * 0.5f; }
    constexpr float centerY() const { return y + h * 0.5f; }

    static constexpr Rect fromCenter(float cx, float cy, float w, float h) {
        return Rect{cx - w * 0.5f, cy - h * 0.5f, w, h};
    }
};

struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;

    constexpr Color withAlpha(float alpha) const {
        return Color{r, g, b, alpha};
    }

    static constexpr Color White(float a = 1.0f) { return {1.0f, 1.0f, 1.0f, a}; }
    static constexpr Color Black(float a = 1.0f) { return {0.0f, 0.0f, 0.0f, a}; }
    static constexpr Color Gold(float a = 1.0f)  { return {1.0f, 0.86f, 0.18f, a}; }
    static constexpr Color Cream(float a = 1.0f) { return {1.0f, 0.98f, 0.90f, a}; }
    static constexpr Color LeafGreen(float a = 1.0f) { return {0.36f, 0.88f, 0.28f, a}; }
    static constexpr Color SkyBlue(float a = 1.0f)   { return {0.38f, 0.78f, 1.0f, a}; }
    static constexpr Color BerryRed(float a = 1.0f)  { return {0.96f, 0.28f, 0.34f, a}; }
    static constexpr Color WarmOrange(float a = 1.0f){ return {1.0f, 0.64f, 0.18f, a}; }
    static constexpr Color DarkBrown(float a = 1.0f) { return {0.26f, 0.15f, 0.10f, a}; }

    static constexpr Color fromRGBA8(int rr, int gg, int bb, float alpha = 1.0f) {
        return {rr / 255.0f, gg / 255.0f, bb / 255.0f, alpha};
    }
};

} // namespace flora

#endif // FLORATHEEXPLORER_GRAPHICS_TYPES_H
