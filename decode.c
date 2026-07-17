#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"
#include "common.h"

//read and validate the file
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    //check the source file extension
    if(decode_file_validation(argv[2]) == e_success)
    {
        decInfo -> src_image_fname = argv[2];
    }
    else
    {
        //return e failure if the name is not in needed manner
        return e_failure;
    }
    
    if (argv[3] == NULL)
    {
        //assign the default name if no file name as given
        strcpy(decInfo -> secret_fname,"output");
    }
    else
    {
        //assign the given name if the file name was given
        strcpy(decInfo -> secret_fname,argv[3]);
    }
    return e_success;
}

Status open_file(DecodeInfo *decInfo)
{
    // Src Image file
    decInfo->fptr_src_image = fopen(decInfo->src_image_fname, "r");
    // Do Error handling
    if (decInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->src_image_fname);

        return e_failure;
    }
    //open and move to 54th bit
    fseek(decInfo -> fptr_src_image,54,SEEK_SET);
    return e_success;
}

Status open_secret_file(DecodeInfo *decInfo)
{
    strcpy(decInfo->secret_fname,strcat(decInfo -> secret_fname, decInfo -> extn_secret_file));
    decInfo->fptr_secret = fopen(decInfo->secret_fname, "w");
    // Do Error handling
    if (decInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->secret_fname);

        return e_failure;
    }
    return e_success;
}

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    int count = 0;
    char data[strlen(magic_string) + 1];
    char buffer[8];
    for(int i = 0;i < strlen(magic_string);i++)
    {
        //get 8 byte of binary data and store it into buffer
        fread(buffer, 8, 1,decInfo -> fptr_src_image);
        // decode the data from the magic string int ls bit of the buffer from the bmp file
        decode_byte_from_lsb((data + i),buffer);
        //check whether the magic string is present or not
    }
    data[strlen(magic_string)] = '\0';
    if ((strcmp(data,magic_string)) == 0)
    {
        return e_success;
    }
    else
    {
        printf("====================================================\n");
        printf("THE GIVEN FILE IS NOT ENCODED WITH ANY SECRET MESSAGE!\n");
        printf("====================================================\n");
        return e_failure;
    }
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];
    int size;
    //get 32 byte of binary data and store it into buffer
    fread(buffer, 1, 32,decInfo -> fptr_src_image);
    // decode the size(integer) into lsb bit of the buffer from the bmp file
    decode_size_from_lsb(&size,buffer);
    //store the extn size in structure member
    decInfo -> externsion_size = size;
    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char buffer[8];
    for(int i = 0;i < decInfo -> externsion_size;i++)
    {
        //get 8 byte of binary data and store it into buffer
        fread(buffer, 1, 8,decInfo -> fptr_src_image);
        // decode the data from the image in lsb bit and store it in extn
        decode_byte_from_lsb((decInfo -> extn_secret_file + i),buffer);
    }
    decInfo -> extn_secret_file[decInfo -> externsion_size] = '\0';
    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    int file_size;
    char buffer[32];
    //get 64 byte of binary data and store it into buffer
    fread(buffer, 1, 32,decInfo -> fptr_src_image);
    // decode the size(integer) into lsb bit of the buffer from the bmp file
    decode_size_from_lsb(&file_size,buffer);
    decInfo -> size_secret_file = file_size;
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char data;
    char buffer[8];
    for (int i = 0; i < decInfo -> size_secret_file; i++)
    {
        //get 8 byte of binary data and store it into buffer
        fread(buffer,1,8,decInfo -> fptr_src_image);
        // decode the data from the magic string int ls bit of the buffer from the bmp file
        decode_byte_from_lsb(&data,buffer);
        //write the buffer data into the output file
        fwrite(&data,1, 1,decInfo -> fptr_secret);
    }
    return e_success;
}
// function for decodeing byte from lasb
status decode_byte_from_lsb(char *data, char *buffer)
{
    *data = 0;
    for(int i = 0;i < 8;i++)
    {
        //get 1 bit from lsb and store it in passed variable
        *data = *data | ((buffer[i] & 1) << i);
    }
    return e_success;
}

Status decode_size_from_lsb(int *data, char *buffer)
{
    *data = 0;
    for(int i = 0;i < 32;i++)
    {
        //get 1 bit from lsb and store it in passed variable
        *data = *data | ((buffer[i] & 1) << i);
    }
    return e_success;
}
// Function to perform full encoding of secret data into a BMP image.
Status do_decoding(DecodeInfo *decInfo)
{
    // 1. Open source and destination files.
    if(open_file(decInfo) == e_success)
    {
        //open source file and move 54 bytes
        if(decode_magic_string(MAGIC_STRING,decInfo) == e_success)
        {
            // decode magic string and check the magic string is there or not
            if(decode_secret_file_extn_size(decInfo) == e_success)
            {
                // decode secret file extension size
                if(decode_secret_file_extn(decInfo) == e_success)
                {
                    // decode secret file extension
                    if(open_secret_file(decInfo) == e_success)
                    {
                        // open secret file 
                        if(decode_secret_file_size(decInfo) == e_success)
                        {
                            // decode secret file size 
                            if(decode_secret_file_data(decInfo) == e_success)
                            {
                                // decode secret file data
                                printf("====================================================\n");
                                printf("THE IMAGE HAVE BEEN SUCCESSFULLY DECODED!\n");
                                printf("====================================================\n");
                                return e_success;
                            }
                            else
                            {
                                return e_failure;
                            }
                        }
                        else
                        {
                            printf("====================================================\n");
                            printf("DECODING FILE EXTENSION WAS FAILED!\n");
                            printf("====================================================\n");
                            return e_failure;
                        }
                    }
                    else
                    {
                        printf("====================================================\n");
                        printf("DECODING SECRET FILE EXTENSION WAS FAILED!\n");
                        printf("====================================================\n");
                        return e_failure;
                    }
                }
                else
                {
                    printf("====================================================\n");
                    printf("OPENING SECERET FIL WAS FAILED!\n");
                    printf("====================================================\n");
                    return e_failure;
                }
            }
            else
            {
                return e_failure;
            }
        }
        else
        {
           return e_failure; 
        }
    }
    else
    {
        return e_failure;
    }
}

Status decode_file_validation(char *symbol)
{
    char *ptr = strstr(symbol, ".bmp");
    if(ptr == NULL)
    {
        printf("====================================================\n");
        printf("THERE IS NO EXTENSION WITH '.BMP'!\n");
        printf("====================================================\n");
        return e_failure;
    }
    if(*symbol == '.')
    {
        if(*(symbol + 4) == '\0');
        {
            printf("==============================================================================\n");
            printf("THE EXTENSION OF THE FILE SHOULD BE PRESENT AT THE END OF THE FILE NAME !\n");
            printf("==============================================================================\n");
            return e_failure;
        }
    }
    if (*(ptr + 4) == '\0')
    {
        return e_success;
    }
    else
    {
        printf("====================================================\n");
        printf("THE EXTENSION OF THE FILE SHOULD BE PRESENT AT THE END OF THE FILE NAME !\n");
        printf("====================================================\n");
        return e_failure;
    }
    
}
    