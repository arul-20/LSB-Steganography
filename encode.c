#include <stdio.h>
#include <string.h>
#include "encode.h" // contains encode function prototypes
#include "types.h" // Contains user defined types
#include "common.h" // Contains magic string

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */

 // Get image size for bmp file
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

// Check operation type
OperationType check_operation_type(char *argv[])
{
        if(strcmp(argv[1],"-e")==0)
                return e_encode;
        else if(strcmp(argv[1],"-d")==0)
                return e_decode;
        else
                return e_unsupported;
}

// Read and validate Encode args from argv
Status read_and_validate_encode_args(int argc, char *argv[], EncodeInfo *encInfo)
{
        if (argc < 4)
    {
        printf("Error: insufficient arguments for encoding\n");
        printf("Usage: %s -e <input.bmp> <secret.txt|.c|.sh> [output.bmp]\n", argv[0]);
        return e_failure;
    }
        //To check whether the file is .bmp or not
        char* ext = strrchr(argv[2],'.');

        if( ext != NULL && strcmp(ext,".bmp") == 0 )
        {
                encInfo->src_image_fname = argv[2];

                char* sec_extn = strrchr(argv[3],'.');

                //validating secret file extension
                if(sec_extn != NULL &&(strcmp(sec_extn,".txt")==0 ||strcmp(sec_extn,".c")==0 ||strcmp(sec_extn,".sh")==0))
                {
                        encInfo->secret_fname = argv[3];
                        strcpy(encInfo->extn_secret_file, sec_extn);   //for storing extension

                        if(argv[4] != NULL)
                        {
                                encInfo->stego_image_fname = argv[4];
                        }

                        else
                                encInfo->stego_image_fname = "stego.bmp";

                        return e_success;
                }

                else{
                        printf("No a .txt|.c|.sh file\n");
                        return e_failure;
                }
        }

        else{
                printf("Error, Source file is not  a .bmp file\n");
                        return e_failure;
        }
}

// Check capacity
Status check_capacity(EncodeInfo *encInfo)
{
        uint image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

        uint magic_str_len = strlen(MAGIC_STRING);

        uint extn_len = strlen(encInfo->extn_secret_file);

        encInfo->secret_file_size = get_file_size(encInfo->fptr_secret);


        uint Encoding_things = 54 + (magic_str_len + sizeof(int) + extn_len + sizeof(int) + encInfo->secret_file_size) * 8;

        if(Encoding_things <= image_capacity)
                return e_success;
        else
                return e_failure;

}

// Get file size
uint get_file_size(FILE* fptr_secret_img)
{
        fseek(fptr_secret_img,0,SEEK_END);
        long size = ftell(fptr_secret_img);
        fseek(fptr_secret_img,0,SEEK_SET);
        return size;
}
// Perform the encoding
Status do_encoding(EncodeInfo *encInfo)
{
        if(open_files(encInfo) == e_success)
        {
                if(check_capacity(encInfo) == e_success)
                {
                        if(copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
                        {
                                if(encode_magic_string(MAGIC_STRING, encInfo) == e_success)
                                {
                                        if(encode_secret_file_extn_size(strlen(encInfo->extn_secret_file), encInfo) == e_success)
                                        {
                                                if(encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_success)
                                                {
                                                        if(encode_secret_file_size(encInfo->secret_file_size, encInfo) == e_success)
                                                        {
                                                                if(encode_secret_file_data(encInfo) == e_success)
                                                                {
                                                                        if(copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_success)
                                                                        {
                                                                                return e_success;
                                                                        }
                                                                }
                                                        }
                                                }
                                                //retrun e_failure;
                                        }
                                        //retrun e_failure;
                                }
                                //retrun e_failure;
                        }
                        //retrun e_failure;
                }
        }

        return e_success;
}


/* Open required files for encoding
 * - src image : read binary
 * - secret    : read binary
 * - stego     : write binary (created/truncated)
 */

 // Get File pointers for i/p and o/p files
Status open_files(EncodeInfo *encInfo)
{
        /* Open source image for reading in binary mode */
        encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
        if (encInfo->fptr_src_image == NULL)
        {
                printf("Error: Unable to open source image file '%s'\n", encInfo->src_image_fname);
                return e_failure;
        }

        /* Open secret file for reading in binary mode */
        encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
        if (encInfo->fptr_secret == NULL)
        {
                printf("Error: Unable to open secret file '%s'\n", encInfo->secret_fname);
                fclose(encInfo->fptr_src_image);
                encInfo->fptr_src_image = NULL;
                return e_failure;
        }

        /* Open stego image for writing in binary mode. Create/truncate if exists */
        encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
        if (encInfo->fptr_stego_image == NULL)
        {
                printf("Error: Unable to create/open stego image file '%s'\n", encInfo->stego_image_fname);
                fclose(encInfo->fptr_src_image);
                fclose(encInfo->fptr_secret);
                encInfo->fptr_src_image = NULL;
                encInfo->fptr_secret = NULL;
                return e_failure;
        }

        return e_success;
}

// Copy bmp image header
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_stego_image)
{
        unsigned char buffer[54]; //buffer for storing header which is 54 bytes

        fseek(fptr_src_image,0,SEEK_SET); //moving the offset to 0th postion

        if(fread(buffer, 1, 54, fptr_src_image) != 54)
        {
                printf("Error: Unable to read BMP header\n");
                return e_failure;
        }

        if( fwrite(buffer, 1, 54, fptr_stego_image) != 54) //copying the same 54 bytes to output image
        {
                printf("Error: Unable to write BMP header\n");
                return e_failure;
        }


        return e_success;
}


// Store Magic String
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
        if(encode_data_to_image(MAGIC_STRING, strlen(MAGIC_STRING), encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
        {
                return e_success;
        }
        return e_failure;
}

// Encode data to image LSBs

Status encode_data_to_image(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image)
{

        unsigned char buffer[8];   // to store 8 bytes from image

        for(int i = 0; i < size; i++)
        {
                // Read 8 bytes (for 1 character)
                if(fread(buffer, 1, 8, fptr_src_image) != 8)
                {
                        printf("Error: Unable to read 8 bytes from source image\n");
                        return e_failure;
                }

                // Encode that character into these 8 bytes
                encode_byte_to_lsb(data[i], buffer);

                // Write the modified bytes
                if(fwrite(buffer, 1, 8, fptr_stego_image) != 8)
                {
                        printf("Error: Unable to write 8 bytes to stego image\n");
                        return e_failure;
                }
        }

        return e_success;
}

// Encode a byte into LSB of image data array
Status encode_byte_to_lsb(char data, char *image_buffer)
{
        for(int i=0;i<8;i++)
        {
                int bit = (data >> (7 - i)) & 1;   // Extract each bit (MSB→LSB)
                image_buffer[i] &= 0xFE;           // Clear LSB
                image_buffer[i] |= bit;            // Insert bit
        }
        return e_success;
}

// encode secret file extenstion size
Status encode_secret_file_extn_size(int size,EncodeInfo *encInfo)
{

        unsigned char buffer[32];

        // Read 32 bytes (for 32 bits)
        if(fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
        {
                printf("Error: Unable to read 32 bytes from source image\n");
                return e_failure;
        }

        // Encode extension size (int)
        encode_int_to_lsb(size, buffer);

        // Write encoded bytes into stego image
        if(fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
        {
                printf("Error: Unable to write 32 bytes to output image\n");
                return e_failure;
        }

    return e_success;
}


// Encode integer data to LSB of image data array
Status encode_int_to_lsb(int data, unsigned char *buffer)
{
    for (int i = 0; i < 32; i++)
    {
        int bit = (data >> (31 - i)) & 1;  // Extract each bit
        buffer[i] &= 0xFE;   // Clear LSB
        buffer[i] |= bit;    // Insert bit
    }
    return e_success;
}

// Encode secret file extenstion
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
        if(encode_data_to_image((char *)file_extn, strlen(file_extn), encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
                return e_success;
        else
                return e_failure;
}

// Encode secret file size
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
        unsigned char buffer[32];

        // Read 32 bytes from the source image
        if(fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
        {
                printf("Error: Unable to read 32 bytes for secret file size\n");
                return e_failure;
        }

        // Encode the integer 'size' into the 32-byte buffer
        encode_int_to_lsb(file_size, buffer);

        // Write the modified 32 bytes into the stego image
        if(fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
        {
                printf("Error: Unable to write secret file size to stego image\n");
                return e_failure;
        }

        return e_success;

}


// Encode secret file data
Status encode_secret_file_data(EncodeInfo *encInfo)
{

        char ch;

        // Move secret file pointer to beginning
        fseek(encInfo->fptr_secret, 0, SEEK_SET);

        // Read the secret file byte-by-byte
        while(fread(&ch, 1, 1, encInfo->fptr_secret) == 1)
        {
                // Encode one character (1 byte → 8 image bytes)
                if(encode_data_to_image( &ch, 1, encInfo->fptr_src_image, encInfo->fptr_stego_image) != e_success)
                {
                        printf("Error: Failed to encode secret file data\n");
                        return e_failure;
                }
        }

        return e_success;
}

// Copy remaining image bytes from src to stego image after encoding
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
        unsigned char buffer;

        //Read 1 byte at a time and write it to stego_image, until EOF in source image
        while (fread(&buffer, 1, 1, fptr_src) == 1)
        {
                if (fwrite(&buffer, 1, 1, fptr_dest) != 1)
                {
                        printf("Error: Failed to write remaining image data\n");
                        return e_failure;
                }
        }

        return e_success;
}