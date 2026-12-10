#include"decode.h"
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include"encode.h"
#include"types.h"

/* Validate command-line arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo){
    char *extn = strrchr(argv[2], '.');

    if (extn == NULL || strcmp(extn, ".bmp") != 0){
        printf("Error: Stego Image must have .bmp extension\n");
        return e_failure;
    }
    
    decInfo->stego_image_fname = argv[2];

    if  (argv[3] != NULL){
        decInfo->secret_fname = argv[3];
    }
    else{
        decInfo->secret_fname = NULL;
    }

    return e_success;
}

/* Main decoding function */
Status do_decoding(DecodeInfo *decInfo){
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL){
        perror("Unable to open stego image file");
        return e_failure;
    }

    if (fseek(decInfo->fptr_stego_image, 54, SEEK_SET) != 0){
        //perror("Unable to seek to pixel data in stego image");
        fclose(decInfo->fptr_stego_image);
        return e_failure;
    }

    if (decode_magic_string(MAGIC_STRING,decInfo) != e_success){
        goto cleanup;
    }

    if (decode_secret_file_extn_size(decInfo) != e_success){
        goto cleanup;
    }

    if (decode_secret_file_extn(decInfo) != e_success){
        goto cleanup;
    }

    if (decode_secret_file_size(decInfo) != e_success){
        goto cleanup;
    }
    
    if(decInfo->secret_fname == NULL){
        char filename[64];

        snprintf(filename, sizeof(filename), "decoded_secret.%s", decInfo->extn_secret_file);
        decInfo->fptr_secret = fopen(filename, "wb");
        if (decInfo->fptr_secret == NULL){
            perror("Unable to create secret file");
            goto cleanup;
        }
        printf("Secret file will be saved as: %s\n", filename);
    }
    else{
        decInfo->fptr_secret = fopen(decInfo->secret_fname, "wb");
        if (decInfo->fptr_secret == NULL){
            perror("Unable to create secret file");
            goto cleanup;
        }
    }

    if (decode_secret_file_data(decInfo) != e_success)
       goto cleanup;

    fclose(decInfo->fptr_secret);
    fclose(decInfo->fptr_stego_image);
    
    return e_success;


  cleanup:
    if (decInfo->fptr_secret != NULL)
    {
        fclose(decInfo->fptr_secret);
        decInfo->fptr_secret = NULL;
    }

    if (decInfo->fptr_stego_image != NULL)
    {
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
    }

    return e_failure; 

}

/* Decode and verify magic string */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo){
    unsigned char buffer[8];
    char decoded_byte;

    for (int i = 0; magic_string[i] != '\0'; i++)
    {
        // step 1 -> read 8 bytes from stego image
        if (fread(buffer, sizeof(char), 8, decInfo->fptr_stego_image) != 8)
        {
            printf("Error: Unable to read image data\n");
            return e_failure;
        }

        // step 2 -> call decode_byte_from_lsb(&decoded_byte, buffer)
        if (decode_byte_from_lsb(&decoded_byte, buffer) != e_success)
        {
            printf("Error: Unable to decode byte from LSB\n");
            return e_failure;
        }

        // step 3 -> check decoded_byte == magic_string[i]
        if (decoded_byte != magic_string[i])
        {
            printf("Error: Magic string does not match\n");
            return e_failure;
        }
    }
    return e_success;
}

/* Extract one byte from 8 image bytes */
Status decode_byte_from_lsb(char *data, const unsigned char *image_buffer)
{
    unsigned char value = 0;

    for (int i = 0; i < 8; i++)
    {
        value = (unsigned char)((value << 1) | (image_buffer[i] & 1u));
    }

    *data = (char)value;

    return e_success;
}

/* Decode a 32-bit integer */
Status decode_size_from_lsb(uint32_t *size, DecodeInfo *decInfo){
    unsigned char buffer[32];
    uint32_t value = 0;

    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
    {
        printf("Error: Unable to read size data\n");
        return e_failure;
    }

    for (int i = 0; i < 32; i++)
    {
        value = (value << 1) | (buffer[i] & 1u);
    }

    *size = value;

    return e_success;
}

/* Decode secret extension length and extension */
Status decode_secret_file_extn_size(DecodeInfo *decInfo){
    uint32_t size;

    if (decode_size_from_lsb(&size, decInfo) != e_success)
    {
        printf("Error: Unable to decode secret file extension size\n");
        return e_failure;
    }

    printf("Decoded extension size: %u\n", (unsigned int)size);

    if (size == 0 || size >= sizeof(decInfo->extn_secret_file))
    {
        printf("Error: Invalid secret file extension size\n");
        return e_failure;
    }

    decInfo->extn_size = size;

    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo){
    unsigned char image_buffer[8];

    for (uint32_t i = 0; i < decInfo->extn_size; i++)
    {
        char data;

        if (fread(image_buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            printf("Error: Unable to read extension data\n");
            return e_failure;
        }

        if (decode_byte_from_lsb(&data, image_buffer) != e_success)
        {
            printf("Error: Unable to decode extension data\n");
            return e_failure;
        }

        decInfo->extn_secret_file[i] = data;
    }

    decInfo->extn_secret_file[decInfo->extn_size] = '\0';

    printf("Secret file extension: %s\n", decInfo->extn_secret_file);

    return e_success;

}

/* Decode secret file size and data */
Status decode_secret_file_size(DecodeInfo *decInfo){
    if (decode_size_from_lsb(&decInfo->size_secret_file, decInfo) != e_success)
    {
        printf("Error: Unable to decode secret file size\n");
        return e_failure;
    }

    printf("Secret file size: %u bytes\n",
           (unsigned int)decInfo->size_secret_file);

    return e_success;
}
Status decode_secret_file_data(DecodeInfo *decInfo){

unsigned char image_buffer[8];

    for (uint i = 0; i < decInfo->size_secret_file; i++)
    {
        char data;

        if (fread(image_buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            printf("Error: Unable to read secret file data\n");
            return e_failure;
        }

        if (decode_byte_from_lsb(&data, (char *)image_buffer) != e_success)
        {
            printf("Error: Unable to decode secret file data\n");
            return e_failure;
        }

        if (fwrite(&data, 1, 1, decInfo->fptr_secret) != 1)
        {
            printf("Error: Unable to write secret file data\n");
            return e_failure;
        }
    }
    return e_success;
}
