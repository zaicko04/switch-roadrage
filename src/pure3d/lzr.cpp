// UNIT-NOTE: the LZR decompressor TU: .text 0x801535EC-0x801537EC (one leaf function, no data;
// called by tFile::Decompress and tFileFTT).
// 0x801535EC
extern "C" void fn_801535EC(const unsigned char* in, unsigned int inSize, unsigned char* out,
                            unsigned int outSize) {
    unsigned int written = 0;
    while (written < outSize) {
        unsigned int code = *in++;
        if (code > 15) {
            int length = code & 15;
            if (length == 0) {
                length += 15;
                while (*in == 0) {
                    length += 255;
                    in++;
                }
                length += *in++;
            }
            unsigned char* from = out - ((code >> 4) | (*in++ << 4));
            int blocks = length >> 2;
            length -= blocks << 2;
            do {
                out[0] = from[0];
                out[1] = from[1];
                out[2] = from[2];
                out[3] = from[3];
                from += 4;
                out += 4;
                written += 4;
            } while (--blocks);
            while (length--) {
                *out++ = *from++;
                written++;
            }
        } else {
            int length = code;
            if (length == 0) {
                while (*in == 0) {
                    length += 255;
                    in++;
                }
                length += *in++;
                out[0] = in[0];
                out[1] = in[1];
                out[2] = in[2];
                out[3] = in[3];
                out[4] = in[4];
                out[5] = in[5];
                out[6] = in[6];
                out[7] = in[7];
                out[8] = in[8];
                out[9] = in[9];
                out[10] = in[10];
                out[11] = in[11];
                out[12] = in[12];
                out[13] = in[13];
                out[14] = in[14];
                in += 15;
                out += 15;
                written += 15;
            }
            do {
                *out++ = *in++;
                written++;
            } while (--length);
        }
    }
}
