#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
 
OperationType check_operation_type(char *);

int main(int argc, char *argv[])             
{
        EncodeInfo encInfo = {0}; // Initialize all members to 0
        OperationType op;

        if (argc < 2){
            printf("ERROR: Insufficient arguments provided.\n");
            printf("Usage: ./Steganography -e <source_image.bmp> <secret_file> [stego_image.bmp]\n");
            return 1; 
        }

        op = check_operation_type(argv[1]);

        if (op == e_encode)
        {
            if (argc < 4 || argc > 5)
            {
                printf("ERROR: Invalid number of arguments for encoding.\n");
                printf("Usage: ./Steganography -e <source_image.bmp> <secret_file> [stego_image.bmp]\n");
                return 1;
            }
            else
            {
                if (read_and_validate_encode_args(argv, &encInfo) == e_failure)
                {
                    printf("ERROR: Argument validation failed.\n");
                    return 1;
                }
                else
                {
                    if (do_encoding(&encInfo) == e_failure)
                    {
                        printf("ERROR: Encoding failed.\n");
                        return 1;
                    }
                    else
                    {
                        printf("Encoding completed successfully.\n");
                    }
                }
            }
        }

        else if (op == e_decode)
        {
            if (argc<3 || argc>4)
            {
                printf("ERROR: Invalid number of arguments for decoding.\n");
                printf("Usage: ./Steganography -d <stego_image.bmp>\n");
                return 1;
            }
            DecodeInfo decInfo = {0};

            if (read_and_validate_decode_args(argv, &decInfo) != e_success)
            {
               printf("ERROR: Decode argument validation failed.\n");
               return 1;
            }

            if (do_decoding(&decInfo) != e_success)
            {
               printf("ERROR: Decoding failed.\n");
               return 1;
            }
          printf("Decoding completed successfully.\n");
            }

        else
        {
            printf("ERROR: Unsupported operation type.\n");
            printf("Use -e for encoding or -d for decoding.\n");
            return 1;
        }

    return 0;    
}

OperationType check_operation_type(char *symbol)
{
        if (symbol == NULL){
            return e_unsupported;
       }    

    // step 1 -> check symbol is -e or not
        // yes -> return e_encode
        if (strcmp(symbol, "-e") == 0)
        {
            return e_encode;
        }
    
    // step 2 -> check symbol is -d or not
        // yes -> return e_decode
            if (strcmp(symbol, "-d") == 0)
            {
                return e_decode;
            }

    // return e_unsupported

        return e_unsupported;   
}
