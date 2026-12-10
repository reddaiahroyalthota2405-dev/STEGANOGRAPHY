#ifndef DECODE_H
#define DECODE_H
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "types.h" // Contains user defined types

typedef struct _DecodeInfo
{
    char *stego_image_fname;
    FILE *fptr_stego_image;

    char *secret_fname;
    FILE *fptr_secret;

    char extn_secret_file[5];
    uint32_t extn_size;
    uint32_t size_secret_file;  

} DecodeInfo;

/* Decoding function prototype */
/* Validate command-line arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Main decoding function */
Status do_decoding(DecodeInfo *decInfo);

/* Decode and verify magic string */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

/* Extract one byte from 8 image bytes */
Status decode_byte_from_lsb(char *data, const unsigned char *image_buffer);

/* Decode a 32-bit integer */
Status decode_size_from_lsb(uint32_t *size, DecodeInfo *decInfo);

/* Decode secret extension length and extension */
Status decode_secret_file_extn_size(DecodeInfo *decInfo);
Status decode_secret_file_extn(DecodeInfo *decInfo);

/* Decode secret file size and data */
Status decode_secret_file_size(DecodeInfo *decInfo);
Status decode_secret_file_data(DecodeInfo *decInfo);

#endif