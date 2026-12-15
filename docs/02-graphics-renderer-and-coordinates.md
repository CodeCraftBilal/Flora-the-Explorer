# 02. 2D Rendering, Shaders & Responsive Coordinates

Android phones and tablets come in many shapes (`16:9`, `20:9`, `4:3`). This guide explains how our OpenGL ES 3.0 `Renderer` keeps every circle perfectly round, eliminates black bars, and draws sprites & text fast.

---

## Step 1: The Virtual `1280 x 720` Coordinate System

Instead of doing math with raw phone pixels (like `2400x1080` or `1600x720`), **all screens in Flora the Explorer design their layouts in a single virtual `1280 x 720` box**:

- `(0, 0)` is the **top-left** corner of the safe design area.
- `(640, 360)` is the exact **center** of the screen.
- `(1280, 720)` is the **bottom-right** corner of the safe design area.
- `X` increases going **right**; `Y` increases going **down**.

### How we adapt to ultra-wide phones (like `1600 x 720`) without stretching:

```cpp
// app/src/main/cpp/graphics/Renderer.cpp
float aspect = static_cast<float>(w) / static_cast<float>(h);
constexpr float kDesignAspect = kDesignWidth / kDesignHeight; // 1280 / 720 = 1.777

if (aspect >= kDesignAspect) {
    // Wider screen (e.g., 20:9 phone): keep height 0..720 and expand left/right margins
    viewTop_ = 0.0f;
    viewBottom_ = kDesignHeight;
    float totalW = kDesignHeight * aspect;
    float marginX = (totalW - kDesignWidth) * 0.5f;
    viewLeft_ = -marginX;
    viewRight_ = kDesignWidth + marginX;
} else {
    // Taller screen (e.g., 4:3 tablet): keep width 0..1280 and expand top/bottom margins
    viewLeft_ = 0.0f;
    viewRight_ = kDesignWidth;
    float totalH = kDesignWidth / aspect;
    float marginY = (totalH - kDesignHeight) * 0.5f;
    viewTop_ = -marginY;
    viewBottom_ = kDesignHeight + marginY;
}
```

### Why this is awesome for beginners:
1. Any button or plant placed inside `x = [0..1280]`, `y = [0..720]` is **guaranteed to be 100% visible and centered** on every Android phone and tablet!
2. Circles stay perfect circles (zero horizontal stretching).
3. Backgrounds use `renderer.drawBackground(*bg)` which fills the extended `[viewLeft_..viewRight_, viewTop_..viewBottom_]` area edge-to-edge so there are **never ugly black letterbox bars**.

---

## Step 2: How Our OpenGL ES 3.0 Shader Works

Every image, rectangle, particle, and letter in the game is drawn as a textured 2D rectangle (2 triangles = 4 vertices) using `SpriteShader` (`app/src/main/cpp/graphics/Shader.cpp`):

```glsl
// Vertex Shader: converts virtual (x, y) into OpenGL screen coordinates (-1..+1)
#version 300 es
layout(location = 0) in vec2 aPosition;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aColor;

uniform mat4 uProjection;

out vec2 vUV;
out vec4 vColor;

void main() {
    vUV = aUV;
    vColor = aColor;
    gl_Position = uProjection * vec4(aPosition, 0.0, 1.0);
}
```

```glsl
// Fragment Shader: picks pixel from texture and multiplies by tint color & alpha
#version 300 es
precision mediump float;

in vec2 vUV;
in vec4 vColor;

uniform sampler2D uTexture;
out vec4 outColor;

void main() {
    vec4 texel = texture(uTexture, vUV);
    outColor = texel * vColor;
}
```

### Step-by-step explanation:
- **`aPosition`**: Where the corner is in our `1280x720` virtual coordinates.
- **`aUV`**: Which corner of the image to sample (`(0,0)` = top-left of PNG, `(1,1)` = bottom-right of PNG).
- **`aColor`**: RGBA tint! Passing `Color::White()` (`1, 1, 1, 1`) draws the PNG in its original colors. Passing `Color::White(0.5f)` makes it 50% transparent! Passing `Color::BerryRed()` tints a white texture bright red!
- **`uProjection`**: The 4×4 orthographic matrix calculated from `viewLeft_..viewBottom_` in Step 1.

---

## Step 3: Drawing Shapes, Sprites, and Backgrounds with `Renderer`

Inside any screen's `render(Renderer& renderer)` method, you have four simple drawing functions:

```cpp
// 1. Full-screen background (fills edge-to-edge without black bars)
renderer.drawBackground(*bgTex);

// 2. Centered sprite (cx, cy, width, height, optional rotation in radians, optional tint)
renderer.drawSprite(*sunflowerTex, 640.0f, 360.0f, 180.0f, 180.0f, 0.1f, Color::White());

// 3. Solid colored rectangle (top-left x, y, width, height, color)
renderer.drawRect(100.0f, 50.0f, 300.0f, 80.0f, Color::Black(0.5f));

// 4. Sub-region of a sprite sheet / font atlas (used internally by BitmapFont)
renderer.drawSpriteUV(*atlasTex, x, y, w, h, u0, v0, u1, v1, Color::Gold());
```

### How Batched Rendering Keeps the Frame Rate at 60 FPS:
- When you call `drawSprite()` or `drawText()` many times in a row using the **same texture** (for example, drawing 25 letters of text or 40 sparkles), `Renderer::pushQuad()` packs all of those quads into a single pre-allocated buffer `batchVertices_`.
- It only sends one GPU draw call (`glDrawElements`) when the texture changes or when `endFrame()` runs! This avoids per-frame memory allocations and keeps frame times silky smooth on budget phones.

---

## Step 4: Drawing Outlined Cartoon Text (`BitmapFont`)

OpenGL does not have a built-in `drawText()` function, so we pre-rendered all ASCII characters (`32..127`) into one sprite sheet (`assets/images/ui/font_atlas.png`) with a **pure white interior** and a **dark brown cartoon outline**, plus character widths in `font_metrics.txt`.

```cpp
// Draw centered golden text at (640, 120) with height 48 virtual pixels:
engine_.assets().font().drawText(
        renderer,
        "CONGRATULATIONS!",
        640.0f,         // X coordinate
        120.0f,         // Vertical center Y coordinate
        48.0f,          // Font height in virtual pixels
        Color::Gold(),  // Tints the white letter fill while keeping dark outline!
        TextAlign::Center);
```

### Available `Color` presets (`graphics/Types.h`):
- `Color::White()`, `Color::Black(alpha)`, `Color::Gold()`, `Color::Cream()`, `Color::LeafGreen()`, `Color::SkyBlue()`, `Color::BerryRed()`, `Color::WarmOrange()`, `Color::DarkBrown()`, or any custom RGB via `Color::fromRGBA8(255, 128, 0, 1.0f)`.
- Alignment options: `TextAlign::Left`, `TextAlign::Center`, `TextAlign::Right`.

---

**Previous:** [01. Project Setup, GameActivity & the Game Loop](01-project-setup-and-game-loop.md) | **Next:** [03. How to Import, Load & Draw PNG Images](03-importing-and-using-png-images.md)
