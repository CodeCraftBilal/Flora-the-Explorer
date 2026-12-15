# 03. How to Import, Load & Draw PNG Images

This guide shows you **exactly how PNG images work** in Flora the Explorer and how to add a brand-new image to the game in 3 easy steps.

---

## Step 1: Where to Put Your PNG File

All game images live inside Android's `assets/images/` folder, organized by type:

```text
app/src/main/assets/images/
├── backgrounds/   # Full-screen scenes (1280x720 recommended)
├── characters/    # Flora's 7 FSM expression sprites (256x256 PNG with transparency)
├── flowers/       # 10 Flower Plant sprites (256x256 PNG with transparency)
├── fruits/        # 10 Fruit Plant sprites (256x256 PNG with transparency)
└── ui/            # Buttons, cards, banners, icons, bubbles, stars, font atlas
```

**Image format rules:**
- Save as standard **8-bit PNG** (RGBA with transparency, RGB, Grayscale, or Indexed palette).
- Do **not** save as interlaced PNG (`interlace` must be off — standard default in Photoshop, Figma, GIMP, and Pillow).
- Use lowercase filenames with underscores (e.g., `mango.png`, `btn_star.png`).

---

## Step 2: How C++ Decodes a PNG into an OpenGL Texture

You never have to call OpenGL texture code yourself—`TextureAsset` does it for you (`app/src/main/cpp/graphics/TextureAsset.cpp`):

```cpp
// app/src/main/cpp/graphics/TextureAsset.cpp (simplified flow)
std::shared_ptr<TextureAsset> TextureAsset::loadFromAssets(
        AAssetManager* assetManager,
        const std::string& assetPath) {
    // 1. Open the PNG file packaged inside the APK's assets/ folder
    AAsset* asset = AAssetManager_open(assetManager, assetPath.c_str(), AASSET_MODE_BUFFER);

    // 2. Decode compressed PNG bytes into raw RGBA8888 pixels using NDK zlib
    int32_t width = 0, height = 0;
    std::vector<uint8_t> pixels;
    bool decoded = decodePngRGBA8(bytePtr, byteLen, width, height, pixels);
    AAsset_close(asset);

    // 3. Upload pixels to the GPU as an OpenGL ES 3.0 2D texture
    GLuint textureId = 0;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    return std::shared_ptr<TextureAsset>(new TextureAsset(textureId, width, height));
}
```

### Why we use `decodePngRGBA8` + `zlib` instead of Android's API-30 `AImageDecoder`:
- Using standard NDK `zlib` (`uncompress()`) works on **Android 9 (API 28) through Android 17 (API 37)** with zero external libraries!
- When the `TextureAsset` object is destroyed, its destructor (`~TextureAsset()`) automatically calls `glDeleteTextures(1, &textureId_)` so GPU memory is never leaked.

---

## Step 3: Always Load Textures Through `AssetManager` (Caching!)

**Never** call `TextureAsset::loadFromAssets()` inside `render()`—that would reload the PNG from disk 60 times per second!

Instead, always call `engine_.assets().getTexture("images/...")`:

```cpp
// app/src/main/cpp/assets/AssetManager.cpp
std::shared_ptr<TextureAsset> AssetManager::getTexture(const std::string& assetPath) {
    // 1. Already in RAM/VRAM cache? Return immediately (zero disk I/O!)
    auto it = textures_.find(assetPath);
    if (it != textures_.end()) {
        return it->second;
    }

    // 2. Not loaded yet? Load once, store in cache map, and return it.
    auto loaded = TextureAsset::loadFromAssets(androidAssets_, assetPath);
    textures_.emplace(assetPath, loaded);
    return loaded;
}
```

### What happens when the player minimizes the app and comes back?
- Android destroys the OpenGL context when an app goes to the background, invalidating all GPU texture IDs.
- Our `GameEngine` calls `assets_.onGlContextDestroyed()` (which clears `textures_`) when the window closes, and `assets_.onGlContextCreated()` when it returns.
- On the very next frame, `getTexture(...)` seamlessly re-uploads each visible PNG to the fresh GPU context!

---

## Step 4: Practical Example — Adding & Drawing a New PNG

Suppose you drop a new file `app/src/main/assets/images/fruits/mango.png` into the project. Here is how you draw it inside any screen's `render(Renderer& renderer)` method:

```cpp
void MyScreen::render(Renderer& renderer) {
    auto& assets = engine_.assets();

    // Example A: Draw normally at center (640, 360), size 200x200
    if (auto mango = assets.getTexture("images/fruits/mango.png")) {
        renderer.drawSprite(*mango, 640.0f, 360.0f, 200.0f, 200.0f);
    }

    // Example B: Draw rotated slightly (+0.2 radians) and half-transparent (alpha = 0.5)
    if (auto mango = assets.getTexture("images/fruits/mango.png")) {
        renderer.drawSprite(
                *mango,
                900.0f,             // center X
                360.0f,             // center Y
                160.0f,             // width
                160.0f,             // height
                0.20f,              // rotation in radians
                Color::White(0.5f)  // 50% opacity
        );
    }
}
```

### Checklist for Adding Any New Image:
1. Copy the `.png` into `app/src/main/assets/images/<subfolder>/my_image.png`.
2. Call `engine_.assets().getTexture("images/<subfolder>/my_image.png")` (path is relative to `assets/`—do **not** include `"assets/"` in the string!).
3. Check `if (auto tex = ...)` and call `renderer.drawSprite(*tex, ...)` or `renderer.drawBackground(*tex)`.
4. Rebuild in Android Studio—Gradle automatically packages everything in `app/src/main/assets/` into the APK!

---

**Previous:** [02. 2D Rendering, Shaders & Responsive Coordinates](02-graphics-renderer-and-coordinates.md) | **Next:** [04. Touch Input, UI Buttons & Animations](04-touch-input-buttons-and-animations.md)
