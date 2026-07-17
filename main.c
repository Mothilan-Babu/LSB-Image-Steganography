#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
OperationType check_operation_type(char *);

int main(int argc, char *argv[])
{
    if(argv[1] == NULL)
    {
        printf("====================================================\n");
        printf("ENTER THE COMMAND LINE ARGUMENT!\n");
        printf("====================================================\n");
        return e_failure;
    }

    // Step 1 : Call the check_operation_type(argv[1]) == e_encode )) -> step 2
    if(check_operation_type(argv[1]) == e_encode)
    {
        // Step 1 : Check the argc >= 4 true - > true - > step 3
        if(argc >= 4)
        {
            // Step 3 : Declare structure variable EncodeInfo enc_info
            EncodeInfo enc_info;
            // Step 4 : Call the read_and_validate_encode_args(argv,&enc_info)== e_success)
            if(read_and_validate_encode_args(argv,&enc_info) == e_success)
            {
                //  true -> Step 5 , false - > terminate the program
                do_encoding (&enc_info);
                // Step 5 : Call the do_encoding (&encInfo);
            }
            else
            {
                return e_failure;
            }
        }
    }
    // Step 6 : Call the check_operation_type(argv[1]) == e_decode )) true - > step 7
    else if(check_operation_type(argv[1]) == e_decode)
    {
        // Step 7 : Declare structure variable DecodeInfo dec_info
        DecodeInfo dec_info;
        // Step 8 : Call the read_and_validate_decode_args(argv,&enc_info)== e_success)
        if(read_and_validate_decode_args(argv,&dec_info) == e_success)
        {
            // true -> Step 9 , false - > terminate the program
            do_decoding(&dec_info);
            // Step 9 : Call the do_encoding (&encInfo);
        }
        else
        {
            return e_failure;
        }
    }
    else
    {
        printf("====================================================\n");
        printf("ENTER VALID OPERATION TYPE SUCH AS '-e' AND '-d'!\n");
        printf("====================================================\n");
        return e_failure;
    }
}

OperationType check_operation_type(char *symbol)
{
    // Step 1 : Check whether the symbol is -e or not true - > return e_encode false -> Step 2
    if ((strcmp(symbol,"-e")) == 0)
    {
        return e_encode;
    }
    // Step 2 : Check whether the symbol is -d or not true - > return e_decode false -> return e_unsupported
    else if ((strcmp(symbol,"-d")) == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}
