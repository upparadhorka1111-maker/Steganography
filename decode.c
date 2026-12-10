#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "decode.h"
#include "common.h"

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    char *extn;

    if (argv[2] == NULL)
        return e_failure;

    extn = strrchr(argv[2], '.');

    if (extn == NULL || strcmp(extn, ".bmp") != 0)
        return e_failure;

    decInfo->stego_image_fname = argv[2];

    if (argv[3] != NULL)
    {
        decInfo->output_fname = argv[3];
    }
    else
    {
        decInfo->output_fname = "decoded";
    }

    return e_success;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image =
        fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
        return e_failure;

    return e_success;
}

Status decode_byte_from_lsb(char *image_buffer, char *data)
{
    unsigned char value = 0;

    for (int i = 0; i < 8; i++)
    {
        value |= ((unsigned char)image_buffer[i] & 1U) << i;
    }

    *data = (char)value;
    return e_success;
}

Status decode_size_from_lsb(char *image_buffer, int *size)
{
    unsigned int value = 0;

    for (int i = 0; i < 32; i++)
    {
        value |= ((unsigned char)image_buffer[i] & 1U) << i;
    }

    *size = (int)value;
    return e_success;
}

Status decode_magic_string(DecodeInfo *decInfo)
{
    char buffer[16];
    char magic[3] = {0};

    if (fseek(decInfo->fptr_stego_image, 54, SEEK_SET) != 0)
        return e_failure;

    if (fread(buffer, 1, 16, decInfo->fptr_stego_image) != 16)
        return e_failure;

    decode_byte_from_lsb(buffer, &magic[0]);
    decode_byte_from_lsb(buffer + 8, &magic[1]);

    if (strcmp(magic, MAGIC_STRING) == 0)
        return e_success;

    return e_failure;
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];
    int size;

    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
        return e_failure;

    decode_size_from_lsb(buffer, &size);

    if (size < 1 || size > 4)
        return e_failure;

    decInfo->size_secret_file = size;
    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    int extn_size = (int)decInfo->size_secret_file;
    char buffer[8];

    for (int i = 0; i < extn_size; i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
            return e_failure;

        decode_byte_from_lsb(buffer, &decInfo->extn_secret_file[i]);
    }

    decInfo->extn_secret_file[extn_size] = '\0';
    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char buffer[32];
    int size;

    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
        return e_failure;

    decode_size_from_lsb(buffer, &size);

    if (size < 0)
        return e_failure;

    decInfo->size_secret_file = size;
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];
    char ch;

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");

    if (decInfo->fptr_output == NULL)
        return e_failure;

    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            fclose(decInfo->fptr_output);
            decInfo->fptr_output = NULL;
            return e_failure;
        }

        decode_byte_from_lsb(buffer, &ch);

        if (fputc((unsigned char)ch, decInfo->fptr_output) == EOF)
        {
            fclose(decInfo->fptr_output);
            decInfo->fptr_output = NULL;
            return e_failure;
        }
    }

    fclose(decInfo->fptr_output);
    decInfo->fptr_output = NULL;

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    if (open_decode_files(decInfo) != e_success)
        return e_failure;

    if (decode_magic_string(decInfo) != e_success)
        goto failure;

    if (decode_secret_file_extn_size(decInfo) != e_success)
        goto failure;

    if (decode_secret_file_extn(decInfo) != e_success)
        goto failure;

    if (decode_secret_file_size(decInfo) != e_success)
        goto failure;

    if (decode_secret_file_data(decInfo) != e_success)
        goto failure;

    fclose(decInfo->fptr_stego_image);
    decInfo->fptr_stego_image = NULL;

    return e_success;

failure:
    fclose(decInfo->fptr_stego_image);
    decInfo->fptr_stego_image = NULL;
    return e_failure;
}
