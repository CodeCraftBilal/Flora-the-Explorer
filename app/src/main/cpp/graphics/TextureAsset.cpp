#include "graphics/TextureAsset.h"

#include <cmath>
#include <cstring>
#include <vector>
#include <zlib.h>

#include "AndroidOut.h"

namespace flora {

namespace {

uint32_t readBE32(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 24) |
           (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8)  |
            static_cast<uint32_t>(p[3]);
}

uint8_t paethPredictor(int a, int b, int c) {
    int p = a + b - c;
    int pa = std::abs(p - a);
    int pb = std::abs(p - b);
    int pc = std::abs(p - c);
    if (pa <= pb && pa <= pc) return static_cast<uint8_t>(a);
    if (pb <= pc) return static_cast<uint8_t>(b);
    return static_cast<uint8_t>(c);
}

bool decodePngRGBA8(
        const uint8_t* data,
        size_t size,
        int32_t& outWidth,
        int32_t& outHeight,
        std::vector<uint8_t>& outRGBA) {
    static constexpr uint8_t kPngSig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    if (!data || size < 33 || std::memcmp(data, kPngSig, 8) != 0) {
        return false;
    }

    uint32_t width = 0;
    uint32_t height = 0;
    uint8_t bitDepth = 0;
    uint8_t colorType = 0;
    uint8_t interlace = 0;
    bool gotIHDR = false;

    std::vector<uint8_t> palette;
    std::vector<uint8_t> trns;
    std::vector<uint8_t> idat;

    size_t pos = 8;
    while (pos + 12 <= size) {
        uint32_t chunkLen = readBE32(data + pos);
        const uint8_t* type = data + pos + 4;
        pos += 8;
        if (pos + chunkLen + 4 > size) {
            return false;
        }
        const uint8_t* chunkData = data + pos;

        if (std::memcmp(type, "IHDR", 4) == 0 && chunkLen >= 13) {
            width = readBE32(chunkData);
            height = readBE32(chunkData + 4);
            bitDepth = chunkData[8];
            colorType = chunkData[9];
            interlace = chunkData[12];
            gotIHDR = true;
        } else if (std::memcmp(type, "PLTE", 4) == 0) {
            palette.assign(chunkData, chunkData + chunkLen);
        } else if (std::memcmp(type, "tRNS", 4) == 0) {
            trns.assign(chunkData, chunkData + chunkLen);
        } else if (std::memcmp(type, "IDAT", 4) == 0) {
            idat.insert(idat.end(), chunkData, chunkData + chunkLen);
        } else if (std::memcmp(type, "IEND", 4) == 0) {
            break;
        }

        pos += static_cast<size_t>(chunkLen) + 4;
    }

    if (!gotIHDR || width == 0 || height == 0 || bitDepth != 8 || interlace != 0 || idat.empty()) {
        return false;
    }

    size_t bpp = 0;
    switch (colorType) {
        case 0: bpp = 1; break;
        case 2: bpp = 3; break;
        case 3: bpp = 1; break;
        case 4: bpp = 2; break;
        case 6: bpp = 4; break;
        default: return false;
    }

    size_t rowBytes = static_cast<size_t>(width) * bpp;
    uLongf rawSize = static_cast<uLongf>(static_cast<size_t>(height) * (1 + rowBytes));
    std::vector<uint8_t> raw(rawSize);

    int zRes = uncompress(raw.data(), &rawSize, idat.data(), static_cast<uLong>(idat.size()));
    if (zRes != Z_OK) {
        return false;
    }

    std::vector<uint8_t> unfiltered(static_cast<size_t>(height) * rowBytes);
    for (uint32_t y = 0; y < height; ++y) {
        const uint8_t* srcRow = raw.data() + static_cast<size_t>(y) * (1 + rowBytes);
        uint8_t filterType = srcRow[0];
        const uint8_t* scan = srcRow + 1;
        uint8_t* dst = unfiltered.data() + static_cast<size_t>(y) * rowBytes;
        const uint8_t* prev = (y > 0) ? (dst - rowBytes) : nullptr;

        for (size_t i = 0; i < rowBytes; ++i) {
            int xByte = scan[i];
            int a = (i >= bpp) ? dst[i - bpp] : 0;
            int b = prev ? prev[i] : 0;
            int c = (prev && i >= bpp) ? prev[i - bpp] : 0;

            switch (filterType) {
                case 0: dst[i] = static_cast<uint8_t>(xByte); break;
                case 1: dst[i] = static_cast<uint8_t>((xByte + a) & 0xFF); break;
                case 2: dst[i] = static_cast<uint8_t>((xByte + b) & 0xFF); break;
                case 3: dst[i] = static_cast<uint8_t>((xByte + ((a + b) >> 1)) & 0xFF); break;
                case 4: dst[i] = static_cast<uint8_t>((xByte + paethPredictor(a, b, c)) & 0xFF); break;
                default: return false;
            }
        }
    }

    outWidth = static_cast<int32_t>(width);
    outHeight = static_cast<int32_t>(height);

    if (colorType == 6) {
        outRGBA = std::move(unfiltered);
        return true;
    }

    size_t pixelCount = static_cast<size_t>(width) * static_cast<size_t>(height);
    outRGBA.resize(pixelCount * 4);
    for (size_t p = 0; p < pixelCount; ++p) {
        uint8_t r = 255, g = 255, b = 255, a = 255;
        if (colorType == 2) {
            r = unfiltered[p * 3 + 0];
            g = unfiltered[p * 3 + 1];
            b = unfiltered[p * 3 + 2];
        } else if (colorType == 0) {
            r = g = b = unfiltered[p];
        } else if (colorType == 4) {
            r = g = b = unfiltered[p * 2 + 0];
            a = unfiltered[p * 2 + 1];
        } else if (colorType == 3) {
            uint8_t idx = unfiltered[p];
            if (static_cast<size_t>(idx) * 3 + 2 < palette.size()) {
                r = palette[idx * 3 + 0];
                g = palette[idx * 3 + 1];
                b = palette[idx * 3 + 2];
            }
            if (idx < trns.size()) {
                a = trns[idx];
            }
        }
        outRGBA[p * 4 + 0] = r;
        outRGBA[p * 4 + 1] = g;
        outRGBA[p * 4 + 2] = b;
        outRGBA[p * 4 + 3] = a;
    }
    return true;
}

} // namespace

std::shared_ptr<TextureAsset> TextureAsset::loadFromAssets(
        AAssetManager* assetManager,
        const std::string& assetPath) {
    if (!assetManager) {
        aout << "TextureAsset::loadFromAssets failed: null AAssetManager for " << assetPath << std::endl;
        return createSolidWhite();
    }

    AAsset* asset = AAssetManager_open(assetManager, assetPath.c_str(), AASSET_MODE_BUFFER);
    if (!asset) {
        aout << "TextureAsset::loadFromAssets missing asset: " << assetPath << std::endl;
        return createSolidWhite();
    }

    size_t byteLen = static_cast<size_t>(AAsset_getLength(asset));
    const auto* bytePtr = static_cast<const uint8_t*>(AAsset_getBuffer(asset));

    int32_t width = 0;
    int32_t height = 0;
    std::vector<uint8_t> pixels;
    bool decoded = decodePngRGBA8(bytePtr, byteLen, width, height, pixels);
    AAsset_close(asset);

    if (!decoded || width <= 0 || height <= 0 || pixels.empty()) {
        aout << "TextureAsset: PNG decode failed for " << assetPath << std::endl;
        return createSolidWhite();
    }

    GLuint textureId = 0;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGBA,
            width,
            height,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    return std::shared_ptr<TextureAsset>(new TextureAsset(textureId, width, height));
}

std::shared_ptr<TextureAsset> TextureAsset::createSolidWhite() {
    const uint8_t whitePixels[16] = {
            255, 255, 255, 255,  255, 255, 255, 255,
            255, 255, 255, 255,  255, 255, 255, 255
    };
    GLuint textureId = 0;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitePixels);
    return std::shared_ptr<TextureAsset>(new TextureAsset(textureId, 2, 2));
}

TextureAsset::~TextureAsset() {
    if (textureId_ != 0) {
        glDeleteTextures(1, &textureId_);
        textureId_ = 0;
    }
}

} // namespace flora
