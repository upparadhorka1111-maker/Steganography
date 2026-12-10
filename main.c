#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

OperationType check_operation_type(char *);
int main(int argc, char *argv[])
{
    EncodeInfo encInfo;
    DecodeInfo decInfo;
    OperationType op_type;

    if (argc < 2)
    {
        printf("Error: Insufficient arguments\n");
        return 1;
    }

    op_type = check_operation_type(argv[1]);

    if (op_type == e_encode)
    {
        if (read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            printf("Read and validate arguments is successful\n");

            if (do_encoding(&encInfo) == e_success)
            {
                printf("Encoding is successful\n");
            }
            else
            {
                printf("Encoding is failed\n");
                return 1;
            }
        }
        else
        {
            printf("Read and validate arguments is failed\n");
            return 1;
        }
    }
    else if (op_type == e_decode)
    {
        if (read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("Read and validate arguments is successful\n");

            if (do_decoding(&decInfo) == e_success)
            {
                printf("Decoding is successful\n");
            }
            else
            {
                printf("Decoding is failed\n");
                return 1;
            }
        }
        else
        {
            printf("Read and validate arguments is failed\n");
            return 1;
        }
    }
    else
    {
        printf("Unsupported operation\n");
        return 1;
    }

    return 0;
}

OperationType check_operation_type(char *symbol)
{
    if (symbol == NULL)
    {
        return e_unsupported;
    }

    if (symbol[0] == '-' && symbol[1] == 'e' && symbol[2] == '\0')
    {
        return e_encode;
    }

    if (symbol[0] == '-' && symbol[1] == 'd' && symbol[2] == '\0')
    {
        return e_decode;
    }

    return e_unsupported;
}

