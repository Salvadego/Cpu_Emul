#include <stddef.h>

#define FATALF(...)                           \
        do {                                  \
                fprintf(stderr, __VA_ARGS__); \
                exit(EXIT_FAILURE);           \
        } while (0)

typedef enum {
        ERR_OK = 0,
        ERR_NO_FILE,
        ERR_FILE_READ,
        ERR_CURSOR,
        ERR_INVALID_ARG,
        ERR_UNKNOWN,
        ERR_LEN,
} Error;

const char* error_str[ERR_LEN] = {
    [ERR_OK] = "OK",
    [ERR_NO_FILE] = "No such file",
    [ERR_FILE_READ] = "Could not read file",
    [ERR_CURSOR] = "Could not move cursor",
    [ERR_INVALID_ARG] = "Invalid args",
    [ERR_UNKNOWN] = "unknow err",
};

typedef struct {
        Error err;
        char* data;
        size_t len;
} OptionalBuf;
