// GIVEN: 2 buffers in the wasm memory - one frame each (640 x 480 pixels, 4 bytes per pixel: R G B A)
//   src_buff - JS writes the camera frame here
//   dst_buff - blur writes the result here, JS reads it from here
static unsigned char src_buff[640 * 480 * 4];
static unsigned char dst_buff[640 * 480 * 4];

// GIVEN: getters - return where the buffers start in the wasm memory (for JS just a number)
unsigned char *get_src(void) { return src_buff; }
unsigned char *get_dst(void) { return dst_buff; }

// GIVEN: blur function - read the pixels from src_buff, blur it and write the result to dst_buff
void blur(int width, int height, int r) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int sr = 0, sg = 0, sb =0, n = 0;
            for (int dy = -r; dy <= r; dy++){
                for (int dx = -r; dx <= r; dx++) {
                    int xx = x + dx, yy = y + dy;
                    if (xx < 0 || yy < 0 || xx >= width || yy >= height) continue;
                    int i = (yy * width + xx) * 4;
                    sr += src_buff[i]; sg += src_buff[i + 1]; sb += src_buff[i + 2]; n++;
                }
            }
            int o = (y * width + x) * 4;
            dst_buff[o] = sr / n; dst_buff[o + 1] = sg/n; dst_buff[o + 2] = sb /n; dst_buff[o + 3] = 255;
        }
    }
}
