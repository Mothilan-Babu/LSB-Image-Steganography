#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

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
    //printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    //printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    // Find the size of secret file data
    fseek(fptr, 0,SEEK_END);
    return ftell(fptr);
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
    //check whether the file name is present or not.
    if(argv[2] == NULL || argv[3] == NULL)
    {
        if(argv[2] == NULL)
        {
            printf("====================================================\n");
            printf("ENTER THE BMP FILE NAME!\n");
            printf("====================================================\n");
        }
        else
        {
            printf("====================================================\n");
            printf("ENTER THE SECRET FILE NAME!\n");
            printf("====================================================\n");
        }
        return e_failure;
    }
    //check the source file extension
    if(source_file_validation(argv[2]) == e_success)
    {
        encInfo -> src_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }
    //check the secret file extension
    if(secret_file_validation(argv[3]) == e_success)
    {
        encInfo -> secret_fname = argv[3];
    }
    else
    {
        printf("====================================================\n");
        printf("ENTER THE VALID SECRET FILE VALIDATION!\n");
        printf("====================================================\n");
        return e_failure;
    }
    if(argv[4] == NULL)
    {
        encInfo -> stego_image_fname = "output.bmp";
    }
    else
    {
        if(source_file_validation(argv[4]) == e_success)
        {
            encInfo -> stego_image_fname = argv[4];
        }
        else
        {
            return e_failure;
        }
    }
    char *extn = strstr(encInfo -> secret_fname,".");
    strcpy(encInfo -> extn_secret_file,extn);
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
    // find the total image size in bytes
    encInfo -> image_capacity = get_image_size_for_bmp(encInfo -> fptr_src_image);
    // find the secret file size
    encInfo -> size_secret_file = get_file_size(encInfo -> fptr_secret);
    // to store the extension address and used to find the extension size
    char *extn = strstr(encInfo -> secret_fname,".");
    // extension size was founded
    encInfo -> externsion_size = strlen(extn);
    // calculating the total number of data going to encode in the bmp file
    int total_bytes = 54 + 16 + 32 + (encInfo -> externsion_size * 8) + 32 + (encInfo -> size_secret_file * 8);
    // checking the image size and encoding data size
    if(encInfo -> image_capacity > total_bytes)
    {
        encInfo -> rem_data = encInfo -> image_capacity - total_bytes;
        return e_success;
    }
    else
    {
        printf("====================================================\n");
        printf("THE SECRET FILE DATA EXCEEDS IMAGE FILE DATA!\n");
        printf("====================================================\n");
        return e_failure;
    }
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    rewind(fptr_src_image);
    // create an array of 54 bytes and store the header file of the bmp
    char buffer[54];
    fread(buffer,54,1,fptr_src_image);
    // copy the header file data into the destination file
    fwrite(buffer,54,1,fptr_dest_image);
    // check the data is copied or not
    if(ftell(fptr_src_image) == ftell(fptr_dest_image))
    {
        return e_success;
    }
    else
    {
        printf("====================================================\n");
        printf("THE COPYING OF THE HEADER FILE FAILED!\n");
        printf("====================================================\n");
        return e_failure;
    }
    
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char buffer[8];
    for(int i = 0;i < strlen(magic_string);i++)
    {
        //get 8 byte of binary data and store it into buffer
        fread(buffer, 1, 8,encInfo -> fptr_src_image);
        // encode the data from the magic string int ls bit of the buffer from the bmp file
        encode_byte_to_lsb(magic_string[i],buffer);
        //write the buffer data into the output file
        fwrite(buffer,1, 8,encInfo -> fptr_stego_image);
    }
    return e_success;
}

Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char buffer[32];
    //get 32 byte of binary data and store it into buffer
    fread(buffer, 1, 32,encInfo -> fptr_src_image);
    // encode the size(integer) into lsb bit of the buffer from the bmp file
    encode_size_to_lsb(size,buffer);
    //write the buffer data into the output file
    fwrite(buffer,1, 32,encInfo -> fptr_stego_image);
    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char buffer[8];
    for(int i = 0;i < strlen(file_extn);i++)
    {
        //get 8 byte of binary data and store it into buffer
        fread(buffer, 1, 8,encInfo -> fptr_src_image);
        // encode the data from the magic string int ls bit of the buffer from the bmp file
        encode_byte_to_lsb(file_extn[i],buffer);
        //write the buffer data into the output file
        fwrite(buffer,1, 8,encInfo -> fptr_stego_image);
    }
    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    //get 64 byte of binary data and store it into buffer
    fread(buffer, 1, 32,encInfo -> fptr_src_image);
    // encode the size(integer) into lsb bit of the buffer from the bmp file
    encode_size_to_lsb(file_size,buffer);
    //write the buffer data into the output file
    fwrite(buffer,1, 32,encInfo -> fptr_stego_image);
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    rewind(encInfo -> fptr_secret);
    //storing the datas in the secret file into the character array(secret data)
    fread(encInfo ->secret_data,1,encInfo -> size_secret_file,encInfo -> fptr_secret);
    char buffer[8];
    for (int i = 0; i < encInfo -> size_secret_file; i++)
    {
        //get 8 byte of binary data and store it into buffer
        fread(buffer,1,8,encInfo -> fptr_src_image);
        // encode the data from the magic string int ls bit of the buffer from the bmp file
        encode_byte_to_lsb(encInfo -> secret_data[i],buffer);
        //write the buffer data into the output file
        fwrite(buffer,1, 8,encInfo -> fptr_stego_image);
    }
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest,EncodeInfo *encInfo)
{
    char buffer[8];
    //copy remaining inage data into created outout file 
    while (fread(buffer, 1, 8, fptr_src) == 8)
    {
        fwrite(buffer, 1, 8, fptr_dest);
    }
    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    //for clearing lsb bit in the buffer(in buffer there will be the 8 byte data that fetched from the bmp file)
    for (int i = 0; i < 8; i++)
    {
        //geting one bit by one bit from the data that we fetched from the seceret file
        image_buffer[i] = (data >> i) & 1 | (image_buffer[i] & (~1));
    }
    return e_success;   
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
    //for clearing lsb bit in the buffer(in buffer there will be the 8 byte data that fetched from the bmp file)
    for (int i = 0; i < 32; i++)
    {
        //geting one bit by one bit from the data that we fetched from the seceret file
        imageBuffer[i] = ((size >> i) & 1) | (imageBuffer[i] & (~1));
    }
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_success)
    {
        // open secret file and source file and 
        if (check_capacity(encInfo) == e_success)
        {
            // checking the capacity whether we can store the data or not
            if(copy_bmp_header(encInfo -> fptr_src_image, encInfo -> fptr_stego_image) == e_success)
            {
                // copy the header file into the output file
                if (encode_magic_string(MAGIC_STRING,encInfo) == e_success)
                {
                    // encode the magic string into the stego file
                    if (encode_secret_file_extn_size(encInfo -> externsion_size,encInfo) == e_success)
                    {
                        // encode the secret file externsion size
                        if (encode_secret_file_extn(encInfo -> extn_secret_file,encInfo) == e_success)
                        {
                            // encode the secret file externsion
                            if(encode_secret_file_size(encInfo -> size_secret_file,encInfo) == e_success)
                            {
                                // encode the secret file size
                                if (encode_secret_file_data(encInfo) == e_success)
                                {
                                    // encode the secret file data
                                    if (copy_remaining_img_data(encInfo -> fptr_src_image, encInfo -> fptr_stego_image,encInfo) == e_success)
                                    {
                                        //copy the remaining file image data
                                        printf("====================================================\n");
                                        printf("THE IMAGE HAVE BEEN SUCCESSFULLY ENCODED!\n");
                                        printf("====================================================\n");
                                        return e_success;
                                    }
                                    else    
                                    {
                                        printf("====================================================\n");
                                        printf("COPYING OF THE REMAINING DATA IS FAILED!\n");
                                        printf("====================================================\n");
                                        return e_failure;
                                    }
                                }
                                else
                                {
                                    printf("====================================================\n");
                                    printf("ENCODING SECRET FILE IS FAILED!\n");
                                    printf("====================================================\n");
                                    return e_failure;
                                }
                            }
                            else
                            {
                                printf("====================================================\n");
                                printf("ENCODING SECRET FILE IS SIZE IS FAILED!\n");
                                printf("====================================================\n");
                                return e_failure;
                            }
                        }
                        else
                        {
                            printf("====================================================\n");
                            printf("ENCODING SECRET FILE EXTENSION FAILED!\n");
                            printf("====================================================\n");
                            return e_failure;
                        }
                    }
                    else
                    {
                        printf("====================================================\n");
                        printf("ENCODING SECRET FILE EXTENSION SIZE FAILED!\n");
                        printf("====================================================\n");
                        return e_failure;
                    }
                }
                else
                {
                    printf("====================================================\n");
                    printf("ENCODING MAGIC STRING FAILED!\n");
                    printf("====================================================\n");
                    return e_failure;
                }
            }
            else
            {
                printf("====================================================\n");
                printf("COPY BMP HEADER IS FAILED!\n");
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

Status source_file_validation(char *symbol)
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
            printf("====================================================\n");
            printf("THE EXTENSION OF THE FILE SHOULD BE PRESENT AT THE END OF THE FILE NAME !\n");
            printf("====================================================\n");
            return e_failure;
        }
    }
    if (*(ptr + 4) == '\0')
    {
        return e_success;
    }
    else
    {
        printf("============================================================================\n");
        printf("THE EXTENSION OF THE FILE SHOULD BE PRESENT AT THE END OF THE FILE NAME !\n");
        printf("============================================================================\n");
        return e_failure;
    }
    
}

Status secret_file_validation(char *symbol)
{
    char *ptr = strchr(symbol,'.');
    int flag = 0;
    int len = strlen(ptr);
    if((ptr != NULL) && (*(ptr + len) == 0))
    {
        if (((len > 1) && (len <= 4)))
        {
            if(len == 2)
            {
                if(*(ptr + 1) == 'c' || *(ptr + 1) == 'h')
                {
                    flag = 1;
                }
            }
            else if (len == 3)
            {
                char arr[] = {'.', 's', 'h'};
                for(int i = 0;i < 3;i++)
                {
                    flag = 0;
                    if(ptr[i] == arr[i])
                    {
                        flag = 1;
                    }
                    else
                    {
                        flag = 0;
                        break;
                    }
                }
            }
            else
            {
                char arr[] = {'.', 't', 'x', 't'};
                for(int i = 0;i < 4;i++)
                {
                    flag = 0;
                    if(ptr[i] == arr[i])
                    {
                        flag = 1;
                    }
                    else
                    {
                        flag = 0;
                        break;
                    }
                }
            }
            if(flag == 1)
            {
                return e_success;
            }
            else
            {
                printf("====================================================\n");
                printf("THE SECRET FILE IS NOT IN THE CORRECT FORMAT!\n");
                printf("====================================================\n");
                return e_failure;
            }
        }
    }
}
