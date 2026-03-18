/*Documenation

1. Project Title: MP3 Tag Editor

2. Name: ARUL AMUDAN AM 

3. Start Date: 05/11/2025

4. End Date: 17/11/2025*/

#include <stdio.h>
#include <string.h>
#include "encode.h" // contains encode function prototypes
#include "decode.h" // contains decode function prototypes
#include "types.h" // Contains user defined types
#include "common.h" // Contains magic string

/* Main function */
int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("Usage:\n  %s -e <input.bmp> <secret.txt> [output.bmp]\n  %s -d <stego.bmp>\n", argv[0], argv[0]);
        return 1;
    }

    /* Decide operation */
    if (strcmp(argv[1], "-e") == 0)
    {
        EncodeInfo encInfo = {0};
        if (read_and_validate_encode_args(argc, argv, &encInfo) == e_success)
        {
            if (do_encoding(&encInfo) == e_success)
                printf("Encoding completed successfully!\n");
            else
                printf("Encoding failed!\n");
        }
        else
        {
            printf("Invalid arguments for encoding\n");
        }
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        DecodeInfo decInfo = {0};
        if (read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            if (do_decoding(&decInfo) == e_success)
                printf("Decoding completed successfully!\n");
            else
                printf("Decoding failed!\n");
        }
        else
        {
            printf("Invalid arguments for decoding\n");
        }
    }
    else
    {
        printf("Unknown operation '%s'\n", argv[1]);
        return 1;
    }

    return 0;
}
