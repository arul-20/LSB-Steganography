#ifndef DECODE_H 
#define DECODE_H

#include "types.h" // Contains user defined types

/* 
 * Structure to store information required for
 * decoding secret file from stego Image
 * Info about output and intermediate data is
 * also stored
 */

typedef struct _DecodeInfo
{
    /* File names */
    char *src_image_fname;
    char *stego_image_fname;

    /* File pointers */
    FILE *fptr_src_image;
    FILE *fptr_stego_image;

    /* Optional output filename */
    char *output_file;

    /* Secret file size */
    uint secret_file_size;
} DecodeInfo;

/* Check operation type */
OperationType check_operation_type(char *argv[]);

/* Read and validate Encode args from argv */
DecodeStatus read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo); 

/* Perform the encoding */
DecodeStatus do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
DecodeStatus open_files_decode(DecodeInfo *decInfo);

/* Copy bmp image header */
DecodeStatus skip_bmp_header(DecodeInfo *decInfo);

/* Decode Magic String */
DecodeStatus decode_magic_string(DecodeInfo *decInfo);

/*Decode secret file extension size*/
DecodeStatus decode_secret_file_extn_size(DecodeInfo *decInfo);

/*Decode secret file extension*/
DecodeStatus decode_secret_file_extn(DecodeInfo *decInfo);

/*Decode secret file size*/
DecodeStatus decode_secret_file_data(DecodeInfo *decInfo);

/*Decode bytes from lsb*/
DecodeStatus decode_bytes_from_lsb(DecodeInfo *decInfo);

/*Decode int from lsb*/
DecodeStatus decode_int_from_lsb(int *data, DecodeInfo *decInfo);

#endif

