
#include "palette_manager.h"

#include <filesystem>
#include <fstream>
#include <iostream>

#include "cyVector.h"

void PaletteManager::load_palettes(const std::string &directory) {
    palettes.clear();

    for (const auto &entry: std::filesystem::directory_iterator(directory)) {
        if (entry.path().extension() != ".hex") {
            continue;
        }

        std::ifstream file(entry.path());
        if (!file.is_open()) {
            continue;
        }

        std::vector<cyVec3f> palette;

        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) {
                continue;
            }

            palette.push_back(hex_to_rgb(line));
        }

        if (!palette.empty()) {
            palette_sizes.push_back(palette.size());
            max_palette_size = std::max(max_palette_size, static_cast<int>(palette.size()));
            palettes.push_back(palette);
            palette_names.push_back(entry.path().filename().string());
        }
    }

    std::cout << "Loaded " << palettes.size() << " palettes" << std::endl;
    std::cout << "Current Palette: " << get_current_palette_name() << std::endl;
}

void PaletteManager::upload_texture() {
    const int width = max_palette_size;
    const int height = palettes.size();

    std::vector data(width * height * 3, 0.0f);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < palette_sizes[y]; x++) {
            const cyVec3f c = palettes[y][x];

            const int index = (y * width + x) * 3;
            data[index + 0] = c.x;
            data[index + 1] = c.y;
            data[index + 2] = c.z;
        }
    }
    glGenTextures(1, &palette_texture);
    glBindTexture(GL_TEXTURE_2D, palette_texture);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGB32F,
        width,
        height,
        0,
        GL_RGB,
        GL_FLOAT,
        data.data()
    );

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void PaletteManager::next_palette() {
    current_palette = (current_palette + 1) % palettes.size();

    std::cout << "Switched to: " << get_current_palette_name() << std::endl;
}

cyVec3f PaletteManager::hex_to_rgb(const std::string &hex) {
    std::string clean = hex;

    if (clean[0] == '#') {
        clean = clean.substr(1);
    }

    const int r = std::stoi(clean.substr(0, 2), nullptr, 16);
    const int g = std::stoi(clean.substr(2, 2), nullptr, 16);
    const int b = std::stoi(clean.substr(4, 2), nullptr, 16);

    return cyVec3f(
        r / 255.0f,
        g / 255.0f,
        b / 255.0f
    );
}
