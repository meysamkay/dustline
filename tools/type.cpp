// Offline font atlas compiler. The binary is checked in so players need no fonts.
#include <ft2build.h>
#include FT_FREETYPE_H
#include <webp/encode.h>
#include <cstdio>
#include <cstdint>
#include <vector>
#include <cstdlib>
#include <algorithm>
int main() {
    FT_Library ft = nullptr;
    if (FT_Init_FreeType(&ft))
        return 1;
    const char* paths[] = {
        "/usr/share/fonts/TTF/OpenSans-CondensedExtraBold.ttf", "/usr/share/fonts/TTF/OpenSans-Bold.ttf",
        "/usr/share/fonts/TTF/OpenSans-SemiBold.ttf", "/usr/share/fonts/liberation/LiberationMono-Bold.ttf"};
    constexpr int sizes[] = {108, 52, 46, 42};
    constexpr int W = 2048, H = 1024;
    std::vector<uint8_t> image(W * H * 3);
    int16_t metrics[4][96][8] = {};
    int x = 6, y = 6, row = 0;
    for (int i = 0; i < 4; i++) {
        FT_Face face;
        if (FT_New_Face(ft, paths[i], 0, &face)) {
            fprintf(stderr, "Missing %s\n", paths[i]);
            return 1;
        }
        FT_Set_Pixel_Sizes(face, 0, sizes[i]);
        FT_Load_Char(face, 'H', FT_LOAD_RENDER);
        int cap = face->glyph->bitmap_top;
        for (int c = 32; c < 127; c++) {
            FT_Load_Char(face, c, FT_LOAD_RENDER);
            auto g = face->glyph;
            int w = g->bitmap.width, h = g->bitmap.rows;
            if (x + w + 6 > W) {
                y += row + 10;
                x = 6;
                row = 0;
            }
            if (y + h + 6 > H)
                return 2;
            int16_t* m = metrics[i][c - 32];
            m[0] = x;
            m[1] = y;
            m[2] = w;
            m[3] = h;
            m[4] = g->bitmap_left;
            m[5] = cap - g->bitmap_top;
            m[6] = (g->advance.x + 32) / 64;
            m[7] = cap;
            for (int j = 0; j < h; j++)
                for (int k = 0; k < w; k++)
                    for (int n = 0; n < 3; n++)
                        image[((j + y) * W + k + x) * 3 + n] = g->bitmap.buffer[j * g->bitmap.pitch + k];
            x += w + 10;
            row = std::max(row, h);
        }
        FT_Done_Face(face);
    }
    uint8_t* bytes = nullptr;
    size_t size = WebPEncodeLosslessRGB(image.data(), W, H, 3 * W, &bytes);
    if (!size)
        return 3;
    FILE* f = fopen("assets/type.bin", "wb");
    if (!f)
        return 4;
    fwrite(metrics, sizeof metrics, 1, f);
    fwrite(bytes, 1, size, f);
    fclose(f);
    printf("Atlas used %d of %d rows, %zu bytes\n", y + row, H, size + sizeof metrics);
    WebPFree(bytes);
    FT_Done_FreeType(ft);
}
