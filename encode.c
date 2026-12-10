#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "encode.h"
#include "common.h"

/* Get BMP image size using width and height */
uint get_image_size_for_bmp(FILE *fptr_image)
{
uint width = 0;
uint height = 0;

fseek(fptr_image, 18, SEEK_SET);

fread(&width, sizeof(uint), 1, fptr_image);
fread(&height, sizeof(uint), 1, fptr_image);

return width * height * 3;

}

/* Get file size */
uint get_file_size(FILE *fptr)
{
long size;

fseek(fptr, 0, SEEK_END);
size = ftell(fptr);
rewind(fptr);

if (size < 0)
    return 0;

return (uint)size;

}

/* Read and validate command-line arguments */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
char *extn;

if (argv[2] == NULL || argv[3] == NULL || argv[4] == NULL)
    return e_failure;

extn = strrchr(argv[2], '.');

if (extn == NULL || strcmp(extn, ".bmp") != 0)
    return e_failure;

extn = strrchr(argv[3], '.');

if (extn == NULL)
    return e_failure;

if (strlen(extn) >= sizeof(encInfo->extn_secret_file))
    return e_failure;

strcpy(encInfo->extn_secret_file, extn);

encInfo->src_image_fname = argv[2];
encInfo->secret_fname = argv[3];
encInfo->stego_image_fname = argv[4];

return e_success;

}

/* Open source image, secret file and output image */
Status open_files(EncodeInfo *encInfo)
{
encInfo->fptr_src_image =
fopen(encInfo->src_image_fname, "rb");

if (encInfo->fptr_src_image == NULL)
    return e_failure;

encInfo->fptr_secret =
    fopen(encInfo->secret_fname, "rb");

if (encInfo->fptr_secret == NULL)
{
    fclose(encInfo->fptr_src_image);
    encInfo->fptr_src_image = NULL;
    return e_failure;
}

encInfo->fptr_stego_image =
    fopen(encInfo->stego_image_fname, "wb");

if (encInfo->fptr_stego_image == NULL)
{
    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);

    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;

    return e_failure;
}

return e_success;

}

/* Check whether image has enough capacity */
Status check_capacity(EncodeInfo *encInfo)
{
uint image_capacity;
uint secret_size;
unsigned long required_size;

image_capacity =
    get_image_size_for_bmp(encInfo->fptr_src_image);

secret_size =
    get_file_size(encInfo->fptr_secret);

encInfo->image_capacity = image_capacity;
encInfo->size_secret_file = secret_size;

required_size =
    16UL +
    32UL +
    strlen(encInfo->extn_secret_file) * 8UL +
    32UL +
    (unsigned long)secret_size * 8UL;

rewind(encInfo->fptr_src_image);
rewind(encInfo->fptr_secret);

if (required_size <= image_capacity)
    return e_success;

return e_failure;

}

/* Copy 54-byte BMP header */
Status copy_bmp_header(FILE *fptr_src_image,
FILE *fptr_dest_image)
{
unsigned char header[54];

rewind(fptr_src_image);

if (fread(header, 1, 54, fptr_src_image) != 54)
    return e_failure;

if (fwrite(header, 1, 54, fptr_dest_image) != 54)
    return e_failure;

return e_success;

}

/* Encode one byte into 8 image bytes */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
unsigned char value = (unsigned char)data;

for (int i = 0; i < 8; i++)
{
    image_buffer[i] =
        (image_buffer[i] & 0xFE) |
        ((value >> i) & 1U);
}

return e_success;

}

/* Encode a 32-bit size into 32 image bytes */
Status encode_size_to_lsb(int size, char *image_buffer)
{
unsigned int value = (unsigned int)size;

for (int i = 0; i < 32; i++)
{
    image_buffer[i] =
        (image_buffer[i] & 0xFE) |
        ((value >> i) & 1U);
}

return e_success;

}

/* Encode magic string */
Status encode_magic_string(const char *magic_string,
EncodeInfo *encInfo)
{
char image_buffer[16];

if (fread(image_buffer, 1, 16,
          encInfo->fptr_src_image) != 16)
    return e_failure;

for (int i = 0; i < 2; i++)
{
    if (encode_byte_to_lsb(magic_string[i],
                           image_buffer + (i * 8)) != e_success)
        return e_failure;
}

if (fwrite(image_buffer, 1, 16,
           encInfo->fptr_stego_image) != 16)
    return e_failure;

return e_success;

}

/* Encode secret file extension length */
Status encode_secret_file_extn_size(int size,
EncodeInfo *encInfo)
{
char image_buffer[32];

if (fread(image_buffer, 1, 32,
          encInfo->fptr_src_image) != 32)
    return e_failure;

if (encode_size_to_lsb(size, image_buffer) != e_success)
    return e_failure;

if (fwrite(image_buffer, 1, 32,
           encInfo->fptr_stego_image) != 32)
    return e_failure;

return e_success;

}

/* Encode secret file extension */
Status encode_secret_file_extn(const char *file_extn,
EncodeInfo *encInfo)
{
char image_buffer[8];
size_t extn_size = strlen(file_extn);

for (size_t i = 0; i < extn_size; i++)
{
    if (fread(image_buffer, 1, 8,
              encInfo->fptr_src_image) != 8)
        return e_failure;

    if (encode_byte_to_lsb(file_extn[i],
                           image_buffer) != e_success)
        return e_failure;

    if (fwrite(image_buffer, 1, 8,
               encInfo->fptr_stego_image) != 8)
        return e_failure;
}

return e_success;

}

/* Encode secret file size */
Status encode_secret_file_size(long file_size,
EncodeInfo *encInfo)
{
char image_buffer[32];

if (file_size < 0 || file_size > 2147483647L)
    return e_failure;

if (fread(image_buffer, 1, 32,
          encInfo->fptr_src_image) != 32)
    return e_failure;

if (encode_size_to_lsb((int)file_size,
                       image_buffer) != e_success)
    return e_failure;

if (fwrite(image_buffer, 1, 32,
           encInfo->fptr_stego_image) != 32)
    return e_failure;

return e_success;

}

/* Encode secret file contents */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
char image_buffer[8];
int ch;

rewind(encInfo->fptr_secret);

while ((ch = fgetc(encInfo->fptr_secret)) != EOF)
{
    if (fread(image_buffer, 1, 8,
              encInfo->fptr_src_image) != 8)
        return e_failure;

    if (encode_byte_to_lsb((char)ch,
                           image_buffer) != e_success)
        return e_failure;

    if (fwrite(image_buffer, 1, 8,
               encInfo->fptr_stego_image) != 8)
        return e_failure;
}

return ferror(encInfo->fptr_secret) ? e_failure : e_success;

}

/* Copy remaining image data */
Status copy_remaining_img_data(FILE *fptr_src,
FILE *fptr_dest)
{
int ch;

while ((ch = fgetc(fptr_src)) != EOF)
{
    if (fputc(ch, fptr_dest) == EOF)
        return e_failure;
}

return ferror(fptr_src) ? e_failure : e_success;

}

/* Perform encoding */
Status do_encoding(EncodeInfo *encInfo)
{
int extn_size = (int)strlen(encInfo->extn_secret_file);
Status result = e_failure;

if (open_files(encInfo) != e_success)
{
    printf("Error: Unable to open input/output files\n");
    return e_failure;
}

if (check_capacity(encInfo) != e_success)
{
    printf("Error: Image capacity is insufficient\n");
    goto cleanup;
}

if (copy_bmp_header(encInfo->fptr_src_image,
                    encInfo->fptr_stego_image) != e_success)
    goto cleanup;

if (encode_magic_string(MAGIC_STRING, encInfo) != e_success)
    goto cleanup;

if (encode_secret_file_extn_size(extn_size,
                                 encInfo) != e_success)
    goto cleanup;

if (encode_secret_file_extn(encInfo->extn_secret_file,
                            encInfo) != e_success)
    goto cleanup;

if (encode_secret_file_size(encInfo->size_secret_file,
                            encInfo) != e_success)
    goto cleanup;

if (encode_secret_file_data(encInfo) != e_success)
    goto cleanup;

if (copy_remaining_img_data(encInfo->fptr_src_image,
                            encInfo->fptr_stego_image) != e_success)
    goto cleanup;

result = e_success;

cleanup:
if (encInfo->fptr_src_image != NULL)
{
fclose(encInfo->fptr_src_image);
encInfo->fptr_src_image = NULL;
}

if (encInfo->fptr_secret != NULL)
{
    fclose(encInfo->fptr_secret);
    encInfo->fptr_secret = NULL;
}

if (encInfo->fptr_stego_image != NULL)
{
    fclose(encInfo->fptr_stego_image);
    encInfo->fptr_stego_image = NULL;
}

return result;

}
