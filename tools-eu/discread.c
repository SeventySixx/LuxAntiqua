/* eu-discread: reads a disc image (.iso or .chd) for the Lux Antiqua comparison tools, with the port's own
   readers (port/platform/disc_image.c and iso9660.c). Read only.

   eu-discread IMAGE

   On start it writes the file list to stdout, one "F <lsn> <size> <path>" line each, then "END". After that
   it serves requests from stdin, one "<lsn> <sectors>" line each, answering with a 4-byte little-endian
   count of the sectors really read followed by sectors * 2048 bytes. It stops at end of input. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "port/disc_image.h"
#include "port/iso9660.h"

#define MAX_SECTORS_A_REQUEST 1024

static void print_file(void *context, const char *path, uint32_t lsn, uint32_t size) {
    (void)context;
    printf("F %u %u %s\n", lsn, size, path);
}

int main(int argc, char **argv) {
    static unsigned char buffer[MAX_SECTORS_A_REQUEST * DISC_IMAGE_SECTOR_SIZE];
    DiscImage *image;
    DiscImageResult opened;
    uint32_t total, lsn, sectors;
    char line[64];
    FILE *file;

    if (argc != 2) {
        fprintf(stderr, "usage: eu-discread IMAGE\n");
        return 2;
    }
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    file = fopen(argv[1], "rb");
    if (file == NULL) {
        fprintf(stderr, "eu-discread: cannot open %s\n", argv[1]);
        return 1;
    }
    opened = disc_image_open(file, &image);
    if (opened != DISC_IMAGE_OK) {
        fprintf(stderr, "eu-discread: %s\n", disc_image_result_text(opened));
        return 1;
    }
    if (iso9660_list(image, &total, print_file, NULL) != ISO9660_OK) {
        fprintf(stderr, "eu-discread: not a readable ISO 9660 disc\n");
        return 1;
    }
    printf("END\n");
    fflush(stdout);
    while (fgets(line, sizeof(line), stdin) != NULL) {
        uint32_t read;
        unsigned char header[4];

        if (sscanf(line, "%u %u", &lsn, &sectors) != 2 || sectors == 0 || sectors > MAX_SECTORS_A_REQUEST) {
            fprintf(stderr, "eu-discread: bad request\n");
            return 1;
        }
        read = disc_image_read(image, lsn, sectors, buffer);
        header[0] = (unsigned char)read;
        header[1] = (unsigned char)(read >> 8);
        header[2] = (unsigned char)(read >> 16);
        header[3] = (unsigned char)(read >> 24);
        fwrite(header, 1, sizeof(header), stdout);
        fwrite(buffer, DISC_IMAGE_SECTOR_SIZE, sectors, stdout);
        fflush(stdout);
    }
    disc_image_close(image);
    return 0;
}
