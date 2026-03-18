#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "decode.h"    /* prototypes for these functions */
#include "types.h"     /* DecodeInfo, DecodeStatus, uint, etc. */
#include "common.h"    /* MAGIC_STRING */

 /* Shared decode buffer (used by all LSB reads) */
static unsigned char decode_buffer[64]; /* 64 bytes is enough for 32 or 8 reads */

/* Internal global helpers */
static char g_secret_ext[32] = {0};
static char g_output_fname[256] = {0};

/* Validate decode args:
 * Usage:
 *   ./program -d <stego_image.bmp> [optional_output_file]
 */

// Read and validate Decode args from argv
DecodeStatus read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (argv == NULL || decInfo == NULL)
        return e_failure;

    if (argv[2] == NULL)
    {
        printf("Error: Missing stego image file for decode\n");
        return e_failure;
    }

    char *ext = strrchr(argv[2], '.');
    if (ext == NULL || strcmp(ext, ".bmp") != 0)
    {
        printf("Error: Provided file is not a .bmp file\n");
        return e_failure;
    }

    decInfo->stego_image_fname = argv[2];

    /* Optional output filename - argv[3] if present */
    if (argv[3] != NULL && argv[3][0] != '\0')
        decInfo->output_file = argv[3];
    else
        decInfo->output_file = NULL;

    return e_success;
}

/* Open the stego image for reading */
DecodeStatus open_files_decode(DecodeInfo *decInfo)
{
    if (decInfo == NULL || decInfo->stego_image_fname == NULL)
        return e_failure;

    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL)
    {
        printf("Error: Unable to open stego image '%s'\n", decInfo->stego_image_fname);
        return e_failure;
    }

    return e_success;
}

/* Seek past BMP header (54 bytes) */
DecodeStatus skip_bmp_header(DecodeInfo *decInfo)
{
    if (decInfo == NULL || decInfo->fptr_stego_image == NULL)
        return e_failure;

    if (fseek(decInfo->fptr_stego_image, 54, SEEK_SET) != 0)
    {
        printf("Error: Unable to seek past BMP header\n");
        return e_failure;
    }

    return e_success;
}

/* Read one decoded byte from image LSBs (8 image bytes -> 1 data byte) */
static DecodeStatus read_lsb_byte_from_image(FILE *fptr, unsigned char *out)
{
    if (fptr == NULL || out == NULL)
        return e_failure;

    /* use shared buffer for this read */
    if (fread(decode_buffer, 1, 8, fptr) != 8)
        return e_failure;

    unsigned char value = 0;
    for (int i = 0; i < 8; i++)
    {
        value = (value << 1) | (decode_buffer[i] & 0x01);
    }

    *out = value;
    return e_success;
}

/* Decode a 32-bit integer from image LSBs (32 image bytes -> int) */
DecodeStatus decode_int_from_lsb(int *data, DecodeInfo *decInfo)
{
    if (data == NULL || decInfo == NULL || decInfo->fptr_stego_image == NULL)
        return e_failure;

    if (fread(decode_buffer, 1, 32, decInfo->fptr_stego_image) != 32)
    {
        printf("Error: Unable to read 32 bytes from image to decode int\n");
        return e_failure;
    }

    int value = 0;
    for (int i = 0; i < 32; i++)
    {
        value = (value << 1) | (decode_buffer[i] & 0x01);
    }

    *data = value;
    return e_success;
}

/* Verify magic string stored in image */
DecodeStatus decode_magic_string(DecodeInfo *decInfo)
{
    if (decInfo == NULL || decInfo->fptr_stego_image == NULL)
        return e_failure;

    size_t len = strlen(MAGIC_STRING);
    for (size_t i = 0; i < len; i++)
    {
        unsigned char ch;
        if (read_lsb_byte_from_image(decInfo->fptr_stego_image, &ch) != e_success)
        {
            printf("Error: Unable to read magic string from image\n");
            return e_failure;
        }

        if (ch != (unsigned char)MAGIC_STRING[i])
        {
            printf("Error: Magic string mismatch — not a stego image or corrupted\n");
            return e_failure;
        }
    }

    return e_success;
}

/* Decode secret file extension length (stored as 32-bit int) */
DecodeStatus decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    if (decInfo == NULL)
        return e_failure;

    int ext_len = 0;
    if (decode_int_from_lsb(&ext_len, decInfo) != e_success)
    {
        printf("Error: Failed to decode secret file extension size\n");
        return e_failure;
    }

    if (ext_len <= 0 || ext_len >= (int)sizeof(g_secret_ext))
    {
        printf("Error: Invalid extension length decoded: %d\n", ext_len);
        return e_failure;
    }

    /* Temporarily store extension length in secret_file_size */
    decInfo->secret_file_size = (uint)ext_len;
    return e_success;
}

/* Decode the extension string itself */
DecodeStatus decode_secret_file_extn(DecodeInfo *decInfo)
{
    if (decInfo == NULL || decInfo->fptr_stego_image == NULL)
        return e_failure;

    int ext_len = (int)decInfo->secret_file_size;
    if (ext_len <= 0)
    {
        printf("Error: Extension length not set\n");
        return e_failure;
    }

    for (int i = 0; i < ext_len; i++)
    {
        unsigned char ch;
        if (read_lsb_byte_from_image(decInfo->fptr_stego_image, &ch) != e_success)
        {
            printf("Error: Unable to read extension byte %d\n", i);
            return e_failure;
        }
        g_secret_ext[i] = (char)ch;
    }
    g_secret_ext[ext_len] = '\0';

    /* prepare output filename: prefer user-specified, else generate */
   if (decInfo->output_file != NULL && decInfo->output_file[0] != '\0')
   {
    /* Copy the base name */
    strncpy(g_output_fname, decInfo->output_file, sizeof(g_output_fname) - 1);
    g_output_fname[sizeof(g_output_fname) - 1] = '\0';

    /* Append the extension */
    strncat(g_output_fname, g_secret_ext, sizeof(g_output_fname) - strlen(g_output_fname) - 1);
   }
   else
   {
    snprintf(g_output_fname, sizeof(g_output_fname), "decoded_secret%s", g_secret_ext);
   }
    return e_success;
}   

/* Decode the secret file data and write to output file */
DecodeStatus decode_secret_file_data(DecodeInfo *decInfo)
{
    if (decInfo == NULL || decInfo->fptr_stego_image == NULL)
        return e_failure;

    int secret_size = 0;
    if (decode_int_from_lsb(&secret_size, decInfo) != e_success)
    {
        printf("Error: Failed to decode secret file size\n");
        return e_failure;
    }

    if (secret_size < 0)
    {
        printf("Error: Invalid secret size: %d\n", secret_size);
        return e_failure;
    }

    decInfo->secret_file_size = (uint)secret_size;

    FILE *fout = fopen(g_output_fname, "wb");
    if (fout == NULL)
    {
        printf("Error: Unable to create output file '%s'\n", g_output_fname);
        return e_failure;
    }

    for (int i = 0; i < secret_size; i++)
    {
        unsigned char ch;
        if (read_lsb_byte_from_image(decInfo->fptr_stego_image, &ch) != e_success)
        {
            fclose(fout);
            printf("Error: Failed while decoding secret data at byte %d\n", i);
            return e_failure;
        }

        if (fwrite(&ch, 1, 1, fout) != 1)
        {
            fclose(fout);
            printf("Error: Failed to write to output secret file\n");
            return e_failure;
        }
    }

    fclose(fout);
    printf("Decoded secret written to '%s'\n", g_output_fname);
    return e_success;
}

/* decode and print single byte from LSBs (for debug) */
DecodeStatus decode_bytes_from_lsb(DecodeInfo *decInfo)
{
    if (decInfo == NULL || decInfo->fptr_stego_image == NULL)
        return e_failure;

    unsigned char ch;
    if (read_lsb_byte_from_image(decInfo->fptr_stego_image, &ch) != e_success)
        return e_failure;

    printf("Decoded byte: 0x%02x ('%c')\n", ch, (ch >= 32 && ch <= 126) ? ch : '.');
    return e_success;
}

/* Main decode IF condition */
DecodeStatus do_decoding(DecodeInfo *decInfo)
{
    if (decInfo == NULL)
        return e_failure;

    if (open_files_decode(decInfo) == e_success)
    {
        if (skip_bmp_header(decInfo) == e_success)
        {
            if (decode_magic_string(decInfo) == e_success)
            {
                if (decode_secret_file_extn_size(decInfo) == e_success)
                {
                    if (decode_secret_file_extn(decInfo) == e_success)
                    {
                        if (decode_secret_file_data(decInfo) == e_success)
                        {
                            if (decInfo->fptr_stego_image)
                                fclose(decInfo->fptr_stego_image);
                            return e_success;
                        }
                    }
                }
            }
        }

        if (decInfo->fptr_stego_image)
            fclose(decInfo->fptr_stego_image);
    }

    return e_failure;
}
