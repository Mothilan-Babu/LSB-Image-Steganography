
#ifndef DECODE_H
#define DECODE_H
#include <stdio.h>

#include "types.h" // Contains user defined types

/*
 * Structure to store information required for
 * decoding source Image to secret file
 * Info about output and intermediate data is
 * also stored
*/

typedef struct _DecodeInfo
{
    /* Source Image info */
    char *src_image_fname; // To store the src image name
    FILE *fptr_src_image;  // To store the address of the src image
    uint image_capacity;   // To store the size of image
    uint rem_data;         // To store rmeining data after decoding 

    /* Decode File Info */
    char secret_fname[100];       // To store the secret file name
    FILE *fptr_secret;        // To store the secret file address
    int externsion_size;
    char extn_secret_file[5]; // To store the Secret file extension
    char secret_data[100];    // To store the secret data
    long size_secret_file;    // To store the size of the secret data

} DecodeInfo;

/* decoding function prototype */

/* Read and validate decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
Status open_file(DecodeInfo *decInfo);

/* open secret file */
Status open_secret_file(DecodeInfo *decInfo);

/* check whether the file is encoded or not */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

/*decode extension size*/
Status decode_secret_file_extn_size(DecodeInfo *decInfo);

/* decode secret file extenstion */
Status decode_secret_file_extn(DecodeInfo *decInfo);

/* decode secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo);

/* decode secret file data*/
Status decode_secret_file_data(DecodeInfo *decInfo);

/* decode a byte into LSB of image data array */
Status decode_byte_from_lsb(char* data, char *buffer);

// decode a size to lsb
Status decode_size_from_lsb(int* size, char *buffer);

/*for validating the source file*/
Status decode_file_validation(char *);

#endif