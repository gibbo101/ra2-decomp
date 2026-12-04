// SPDX-License-Identifier: MIT
#include "always.h"
#include "b64pipe.h"
#include "xpipe.h"
#include <string.h>

int main()
{
    if (sizeof(Base64Pipe) != EXPECTED_PIPE_SIZE) return 1;

    unsigned char output[15];
    memset(output, 0xCC, sizeof(output));
    BufferPipe sink(output + 1, sizeof(output) - 2);
    Base64Pipe decoder(Base64Pipe::DECODE);
    decoder.Put_To(&sink);

    int size = decoder.Put("SGV", 3);
    size += decoder.Put("sbG8s", 5);
    size += decoder.Put("IFdvc", 5);
    size += decoder.Put("mxkIQ==", 7);
    size += decoder.End();

    if (size != 13 || memcmp(output + 1, "Hello, World!", 13) != 0) return 2;
    if (output[0] != 0xCC || output[14] != 0xCC) return 3;
    return 0;
}
