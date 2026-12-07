#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "qrcodegen.h"

#define BORDER 4

// DEFINITIONS
// this is buffer of qr code 
static unsigned char qr_buff[177 * 177];
// this func uses library to generate qr_code in the qr_buff
int make_qr(const char *text);
// this is a getter, returns the qr_buff
unsigned char *get_qr(void);
// this is a function that prints the qr_buff in terminal - for native usage, not for browser
void print_terminal(unsigned char *qr, int size);


int main(int argc, char **argv) {
    const char *text = argc > 1 ? argv[1] : "https://webassembly.org";
    int size = make_qr(text);
    print_terminal(qr_buff, size);
    return 0;
}

int make_qr(const char *text) {
    static
    uint8_t qrcode[qrcodegen_BUFFER_LEN_MAX];
    uint8_t temp[qrcodegen_BUFFER_LEN_MAX];
    bool ok = qrcodegen_encodeText(text, temp, qrcode, qrcodegen_Ecc_MEDIUM,
        qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true);
    if (!ok) return 0;
    int size = qrcodegen_getSize(qrcode);
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++)
            qr_buff[y * size + x] = qrcodegen_getModule(qrcode, x, y);
    return size;
}
unsigned char *get_qr(void) {
    return qr_buff;
}
void print_terminal(unsigned char *qr, int size) {
    for (int y = -BORDER; y < size + BORDER; y++) {
        for (int x = -BORDER; x < size + BORDER; x++) {
            int dark = x >= 0 && y >= 0 && x < size && y < size && qr[y * size + x];
            printf(dark ? "\033[40m  " : "\033[47m  ");
        }
        printf("\033[0m\n");
    }
}
