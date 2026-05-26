

#ifndef FINAL_PALETTE_MANAGER_H
#define FINAL_PALETTE_MANAGER_H
#include <string>
#include <vector>

#include "cyVector.h"
#include "GL/glew.h"

class PaletteManager {
public:
    void load_palettes(const std::string &directory);

    void upload_texture();

    void next_palette();

    GLuint get_texture() const { return palette_texture; }
    int get_palette_index() const { return current_palette; }
    int get_current_palette_size() const { return palette_sizes[current_palette]; }
    std::string &get_current_palette_name() { return palette_names[current_palette]; }

private:
    std::vector<std::vector<cyVec3f> > palettes;
    std::vector<std::string> palette_names;

    GLuint palette_texture = 0;

    std::vector<int> palette_sizes;
    int max_palette_size = 0;
    int current_palette = 0;

    static cyVec3f hex_to_rgb(const std::string &hex);
};


#endif //FINAL_PALETTE_MANAGER_H
