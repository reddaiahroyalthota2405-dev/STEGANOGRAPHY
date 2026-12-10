#include <stdio.h>
#include "encode.h"
#include "types.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET); 

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    // Find the size of secret file data
    fseek(fptr, 0, SEEK_END);
    uint size = ftell(fptr);
    rewind(fptr); // Reset file pointer to the beginning of the file
    // return secret file size
    return size;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *extn = strrchr(argv[2], '.');
    // step 1 -> check argv[2] is having .bmp or not
    if (extn == NULL || strcmp(extn, ".bmp") != 0){
        printf("Error: Source Image must have .bmp extension\n");
        return e_failure;
    }

    encInfo->src_image_fname = argv[2];
    extn = strrchr(argv[3], '.');

    if (extn == NULL || extn == argv[3] || extn[1] == '\0') {
        printf("ERROR: Invalid Secret file extension\n");
        return e_failure;
    }
    
    if (strlen(extn) >= sizeof(encInfo->extn_secret_file)){
        printf("Error: Secret file extension is too long\n");
        return e_failure;
    }

    // step 3 -> check argv[4] is NULL or not
        // yes -> encInfo -> stego_image_fname = "stego.bmp"
        // no -> check argv[4] is having .bmp or not
                // no -> print error msg and return e_failure
                // yes -> encInfo -> stego_image_fname = argv[4];
    encInfo->secret_fname = argv[3];
    strcpy(encInfo->extn_secret_file, extn+1);
    
    encInfo->stego_image_fname = argv[4];
    if (argv[4] == NULL){
        encInfo->stego_image_fname = "stego.bmp";
    }

    else{
        extn = strrchr(argv[4], '.');

        if (extn == NULL || strcmp(extn, ".bmp")!=0){
            printf("Error: Ouput image must have .bmp extension\n");
            return e_failure;
        }
    }

    return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    // step 1 -> encInfo -> image_capacity = call get_image_size_for_bmp(encInfo -> fptr_src_image)
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    // step 2 -> encInfo -> size_secret_file = call get_file_size(encInfo -> fptr_secret)
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    // step 3 -> check encInfo -> image_capacity > 16 + 32 + (strlen(encInfo -> extn_secret_file) * 8) + 32 + encInfo -> size_secret_file * 8
            // t -> return e_success
            // f -> return e_failure
    if (encInfo->image_capacity > 16 + 32 + (strlen(encInfo->extn_secret_file) * 8) + 32 + encInfo->size_secret_file * 8)
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    // char buffe[54]
    char buffer[54];

    // step 1 -> rewind src file pointer to 0th pos
    rewind(fptr_src_image);
    // step 2 -> read 54 bytes from src file
    if  (fread(buffer, sizeof(char), 54, fptr_src_image) != 54)
    {
        fprintf(stderr, "ERROR: Unable to read BMP header from source image\n");
        return e_failure;
    }
    // step 3 -> write 54 bytes to dest file
    if (fwrite(buffer, sizeof(char), 54, fptr_dest_image) != 54)
    {
        fprintf(stderr, "ERROR: Unable to write BMP header to destination image\n");
        return e_failure;
    }
    return e_success;
}
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    // char buffer[8]
    char buffer[8];

    // step 1 -> read 8 bytes from src file
    for (size_t i=0;i<strlen(magic_string);i++){
        if (fread(buffer, sizeof(char), 8, encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        // step 2 -> call encode_byte_to_lsb(magic_string[i], buffer)
        if (encode_byte_to_lsb(magic_string[i], buffer) == e_failure)
        {
            return e_failure;
        }

        // step 3 -> write encoded buffer to dest file
        if (fwrite(buffer, sizeof(char), 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }
    return e_success;

}
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    // char buffer[32]
    char buffer[32];

    // step 1 -> read 32 bytes from src file
    if (fread(buffer, sizeof(char), 32, encInfo->fptr_src_image) != 32)
    {
        printf("Error: Unable to read image data\n");
        return e_failure;
    }

    // step 2 -> call encode_size_to_lsb(size, buffer)
    if (encode_size_to_lsb(size, buffer) != e_success)
    {
        printf("Error: Unable to encode size to LSB\n");
        return e_failure;
    }

    // step 3 -> write encoded buffer to dest file
    if (fwrite(buffer, sizeof(char), 32, encInfo->fptr_stego_image) != 32)
    {
        printf("Error: Unable to write to stego image\n");
        return e_failure;
    }
    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    // char buffer[8]
    char buffer[8];
    int len = strlen(file_extn);

    // step 1 -> read 8 bytes from src file
    for(int i=0;i<len;i++){
        if (fread(buffer, sizeof(char), 8, encInfo->fptr_src_image) != 8)
        {
            printf("Error: Unable to read image data\n");
            return e_failure;
        }

        // step 2 -> call encode_byte_to_lsb(file_extn[i], buffer)
        if (encode_byte_to_lsb(file_extn[i], buffer) != e_success)
        {
            printf("Error: Unable to encode byte to LSB\n");
            return e_failure;
        }

        // step 3 -> write encoded buffer to dest file
        if (fwrite(buffer, sizeof(char), 8, encInfo->fptr_stego_image) != 8)
        {
            printf("Error: Unable to write to stego image\n");
            return e_failure;
        }
    }
    return e_success;
   
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
     // char buffer[32]
    char buffer[32];

    // step 1 -> read 32 bytes from src file
    if (fread(buffer, sizeof(char), 32, encInfo->fptr_src_image) != 32)
    {
        printf("Error: Unable to read image data\n");
        return e_failure;
    }

    // step 2 -> call encode_size_to_lsb(size, buffer)
    if (encode_size_to_lsb((int)file_size, buffer) != e_success)
    {
        printf("Error: Unable to encode size to LSB\n");
        return e_failure;
    }

    // step 3 -> write encoded buffer to dest file
    if (fwrite(buffer, sizeof(char), 32, encInfo->fptr_stego_image) != 32)
    {
        printf("Error: Unable to write to stego image\n");
        return e_failure;
    }
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buffer[8];
    char data;

    for (long i=0;i<encInfo->size_secret_file;i++){
        // step 1 -> read 1 byte from secret file
        if (fread(&data, sizeof(char), 1, encInfo->fptr_secret) != 1)
        {
            return e_failure;
        }

        // step 2 -> read 8 bytes from src file
        if (fread(buffer, sizeof(char), 8, encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        // step 3 -> call encode_byte_to_lsb(data, buffer)
        if (encode_byte_to_lsb(data, buffer) != e_success)
        {
            return e_failure;
        }

        // step 4 -> write encoded buffer to dest file
        if (fwrite(buffer, sizeof(char), 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }
    return e_success;
    
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char buffer[1024];
    size_t bytes_read;

    while((bytes_read = fread(buffer, sizeof(char), sizeof(buffer), fptr_src)) > 0)
    {
        if (fwrite(buffer, sizeof(char), bytes_read, fptr_dest) != bytes_read)
        {
            return e_failure;
        }
    }
    if(ferror(fptr_src)){
        return e_failure;
    }

    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    // logic
    unsigned char mask = (unsigned char)data; // Convert char to unsigned char for bitwise operations)

    for (int i = 0; i < 8; i++)
    {
        int bit = (mask >> (7 - i)) & 1; // Extract the i-th bit from the data byte
        image_buffer[i] = (image_buffer[i] & 0xFE) | bit; // Clear the LSB of the image byte and set it to the extracted bit
    }
    return e_success;
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
    // logic
    uint mask = (uint)size;

    for(int i=0;i<32;i++){
        int bit = (mask >> (31 - i)) &1;
        imageBuffer[i] = (imageBuffer[i] & 0xFE) | bit;
    }
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    // step 1 -> check open_files(encInfo) is returning e_success or not
            // no -> print error msg and return e_failure
            // yes -> print success msg and goto next step
    if(open_files(encInfo) != e_success){
        printf("Error: Unable to open files\n");
        return e_failure;
    }
    else{
        printf("Files opened successfully\n");
    }

    // step 2 -> check check_capacity(encInfo) is returning e_success or not
            // no -> print error msg and return e_failure
            // yes -> print success msg and goto next step
    if (check_capacity(encInfo) != e_success){
        printf("Error: Insufficient image capacity\n");
        return e_failure;
    }
    else{
        printf("Image has sufficient capacity\n");
    }        

    // step 3 -> call copy_bmp_header(encInfo ->fptr_src_image , encInfo ->fptr_stego_image)
            // no -> print error msg and return e_failure
            // yes -> print success msg and goto next step
    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) != e_success){
        printf("Error: Unable to copy BMP header\n");
        return e_failure;
    }
    else{
        printf("BMP header copied successfully\n");
    }

    // step 4 -> call encode_magic_string(MAGIC_STRING, encInfo)
    if (encode_magic_string(MAGIC_STRING, encInfo) != e_success){
        printf("Error: Unable to encode magic string\n");
        return e_failure;
    }
    else{
        printf("Magic string encoded successfully\n");
    }

    // step 5 -> call encode_secret_file_extn_size(strlen(encInfo -> extn_secret_file), encInfo)
    if (encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),encInfo)!=e_success){
        printf("Error: Unable to encode secret file extension size\n");
        return e_failure;
    }
    else{
        printf("Secret file extension size encoded successfully\n");
    }

    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) != e_success){
        printf("Error: Unable to encode secret file extension\n");
        return e_failure;
    }
    else{
        printf("Secret file extension encoded successfully\n");
    }

    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) != e_success){
        printf("Error: Unable to encode secret file size\n");
        return e_failure;
    }
    else{
        printf("Secret file size encoded successfully\n");
    }

    if (encode_secret_file_data(encInfo) != e_success){
        printf("Error: Unable to encode secret file data\n");
        return e_failure;
    }
    else{
        printf("Secret file data encoded successfully\n");
    }

    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) != e_success){
        printf("Error: Unable to copy remaining image data\n");
        return e_failure;
    }
    else{
        printf("Remaining image data copied successfully\n");
    }


    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    return e_success;
}
