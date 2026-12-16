// The disc installer: extracts the disc's file tree from the player's own GameCube disc image into
// the data folder at boot (see port/disc_install.h). Copying the files by hand stays an option:
// a data folder that already holds the game is left alone.
//
// Images: plain ISO / GCM, and Dolphin's RVZ (uncompressed or Zstandard, Dolphin's default;
// bzip2 / LZMA RVZ files are refused with a hint). RVZ, after Dolphin's docs/WiaAndRvz.md and
// Source/Core/DiscIO (WIABlob.cpp, WIACompression.cpp; LaggedFibonacciGenerator.cpp, CC0):
//   header 1 (0x48 bytes) and header 2 (disc type, compression, chunk size, the disc's first 0x80
//   bytes, the raw data and group tables); for a GameCube disc one raw data area covers the disc.
//   Its offset is rounded down to 0x8000, and it is split into groups of chunk_size bytes, each
//   stored on its own: compressed (high bit of data_size) or not, all zeroes (size 0), and
//   "RVZ packed" when rvz_packed_size != 0: runs of literal bytes and of the discs' padding junk,
//   which a lagged Fibonacci generator (k 521, j 32) recreates from a 68-byte seed.
// The disc: header at 0, file system table offset / size at 0x424 / 0x428, 12-byte entries
// (type | name offset, file offset or parent, size or end index), names after the entries.
//
// Every extracted file is checked against disc_manifest.h (sizes and CRC-32s of a known-good
// GSPP69 disc). An interrupted install leaves data/.installing behind and is started again.
#include "port/disc_install.h"

#include <ctype.h>
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <zlib.h>
#include <zstd.h>

#ifdef _WIN32
#include <direct.h>
#define MakeDir(p) _mkdir(p)
#else
#define MakeDir(p) mkdir(p, 0777)
#endif

#include "disc_manifest.h"

void port_log(const char* fmt, ...);

#define PATH_MAX_LEN 512

static uint32_t Be32(const uint8_t* p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}
static uint64_t Be64(const uint8_t* p) {
    return (uint64_t)Be32(p) << 32 | Be32(p + 4);
}
static uint32_t Swap32(uint32_t x) {
    return x >> 24 | (x >> 8 & 0xFF00) | (x << 8 & 0xFF0000) | x << 24;
}

// --- Lagged Fibonacci generator (the discs' padding junk) ---------------------------------------
enum { LFG_K = 521, LFG_J = 32, LFG_SEED = 17 };
typedef struct Lfg {
    uint32_t buf[LFG_K];
    size_t pos; // byte position in buf
} Lfg;

static void LfgForwardBlock(Lfg* l) {
    for (int i = 0; i < LFG_J; i++) {
        l->buf[i] ^= l->buf[i + LFG_K - LFG_J];
    }
    for (int i = LFG_J; i < LFG_K; i++) {
        l->buf[i] ^= l->buf[i - LFG_J];
    }
}

static void LfgSetSeed(Lfg* l, const uint8_t* seed) {
    l->pos = 0;
    for (int i = 0; i < LFG_SEED; i++) {
        l->buf[i] = Be32(seed + i * 4);
    }
    for (int i = LFG_SEED; i < LFG_K; i++) {
        l->buf[i] = (l->buf[i - 17] << 23) ^ (l->buf[i - 16] >> 9) ^ l->buf[i - 1];
    }
    // The output takes bits 16-23 from bits 18-25 ("shift by 18"); done here once, and stored
    // byte-swapped so the buffer's bytes are the output (little-endian hosts).
    for (int i = 0; i < LFG_K; i++) {
        uint32_t x = l->buf[i];
        l->buf[i] = Swap32((x & 0xFF00FFFF) | ((x >> 2) & 0x00FF0000));
    }
    for (int i = 0; i < 4; i++) {
        LfgForwardBlock(l);
    }
}

static void LfgSkip(Lfg* l, size_t count) {
    l->pos += count;
    while (l->pos >= LFG_K * 4) {
        LfgForwardBlock(l);
        l->pos -= LFG_K * 4;
    }
}

static void LfgBytes(Lfg* l, uint8_t* out, size_t count) {
    while (count > 0) {
        size_t n = LFG_K * 4 - l->pos;
        n = n < count ? n : count;
        memcpy(out, (uint8_t*)l->buf + l->pos, n);
        l->pos += n;
        out += n;
        count -= n;
        if (l->pos == LFG_K * 4) {
            LfgForwardBlock(l);
            l->pos = 0;
        }
    }
}

// --- Disc image reader ---------------------------------------------------------------------------
typedef struct Image {
    FILE* f;
    int rvz;
    uint64_t discSize;
    // RVZ
    uint32_t compression, chunkSize;
    uint8_t head[0x80];
    uint64_t rawOff, rawSize; // the raw data area, offset rounded down to 0x8000
    uint32_t firstGroup, numGroups;
    uint8_t* groups; // 12 bytes each: data_off4, data_size, rvz_packed_size
    uint32_t numGroupEntries;
    uint8_t* chunk;   // the decoded group
    int64_t chunkIdx; // which group is in chunk (-1: none)
    uint32_t chunkLen;
    uint8_t* packed; // decompressed, still packed
    uint8_t* comp;   // compressed, as read
    size_t compCap;
    ZSTD_DCtx* zstd;
    char error[200];
} Image;

static int ReadAt(FILE* f, uint64_t off, void* buf, size_t n) {
    if (off > 0x7FFFFFFFull || fseek(f, (long)off, SEEK_SET) != 0) {
        return 0;
    }
    return fread(buf, 1, n, f) == n;
}

// A table or group stored with the image's compression method.
static int Decompress(Image* im, const uint8_t* src, size_t srcLen, uint8_t* dst, size_t dstLen, int compressed) {
    if (!compressed || im->compression == 0) {
        if (srcLen < dstLen) {
            return 0;
        }
        memcpy(dst, src, dstLen);
        return 1;
    }
    size_t frame = ZSTD_findFrameCompressedSize(src, srcLen); // the stored size may be padded
    if (ZSTD_isError(frame)) {
        return 0;
    }
    size_t got = ZSTD_decompressDCtx(im->zstd, dst, dstLen, src, frame);
    return !ZSTD_isError(got) && got == dstLen;
}

static uint8_t* ReadTable(Image* im, uint64_t off, uint32_t storedSize, size_t size) {
    uint8_t* src = (uint8_t*)malloc(storedSize ? storedSize : 1);
    uint8_t* dst = (uint8_t*)malloc(size ? size : 1);
    if (!src || !dst || !ReadAt(im->f, off, src, storedSize) || !Decompress(im, src, storedSize, dst, size, 1)) {
        free(src);
        free(dst);
        return NULL;
    }
    free(src);
    return dst;
}

static int OpenRvz(Image* im) {
    uint8_t h1[0x48];
    if (!ReadAt(im->f, 0, h1, sizeof(h1))) {
        return 0;
    }
    uint32_t h2Size = Be32(h1 + 0x0C);
    im->discSize = Be64(h1 + 0x24);
    uint8_t h2[0x200];
    if (h2Size < 0xDC || h2Size > sizeof(h2) || !ReadAt(im->f, 0x48, h2, h2Size)) {
        snprintf(im->error, sizeof(im->error), "The RVZ file's header is damaged.");
        return 0;
    }
    uint32_t discType = Be32(h2 + 0x00);
    im->compression = Be32(h2 + 0x04);
    im->chunkSize = Be32(h2 + 0x0C);
    memcpy(im->head, h2 + 0x10, 0x80);
    // (0x90: Wii partition count, entry size, offset, hash)
    uint32_t nRaw = Be32(h2 + 0xB4);
    uint64_t rawTableOff = Be64(h2 + 0xB8);
    uint32_t rawTableSize = Be32(h2 + 0xC0);
    im->numGroupEntries = Be32(h2 + 0xC4);
    uint64_t groupTableOff = Be64(h2 + 0xC8);
    uint32_t groupTableSize = Be32(h2 + 0xD0);
    if (discType != 1) {
        snprintf(im->error, sizeof(im->error), "This RVZ file is not a GameCube disc.");
        return 0;
    }
    if (im->compression != 0 && im->compression != 5) {
        snprintf(im->error, sizeof(im->error),
                 "This RVZ file uses a compression the installer can't read.\n"
                 "Convert it again in Dolphin with Zstandard (the default).");
        return 0;
    }
    if (im->chunkSize == 0 || im->chunkSize > (32u << 20) || nRaw == 0 || im->numGroupEntries == 0) {
        snprintf(im->error, sizeof(im->error), "The RVZ file's header is damaged.");
        return 0;
    }
    im->zstd = ZSTD_createDCtx();
    uint8_t* raw = ReadTable(im, rawTableOff, rawTableSize, (size_t)nRaw * 24);
    im->groups = ReadTable(im, groupTableOff, groupTableSize, (size_t)im->numGroupEntries * 12);
    if (!raw || !im->groups) {
        free(raw);
        snprintf(im->error, sizeof(im->error), "The RVZ file's tables are damaged.");
        return 0;
    }
    // A GameCube disc: one raw data area (the installer reads only from the first).
    uint64_t off = Be64(raw + 0), size = Be64(raw + 8);
    im->rawOff = off - off % 0x8000;
    im->rawSize = size + off % 0x8000;
    im->firstGroup = Be32(raw + 16);
    im->numGroups = Be32(raw + 20);
    free(raw);
    im->chunk = (uint8_t*)malloc(im->chunkSize);
    im->packed = (uint8_t*)malloc(im->chunkSize * 2 + 4096);
    im->chunkIdx = -1;
    return im->chunk && im->packed;
}

// Decodes RVZ packing (dataOff: the group's offset in the raw data area, for the junk's phase).
static int Unpack(const uint8_t* in, size_t inLen, uint8_t* out, size_t outLen, uint64_t dataOff) {
    static Lfg lfg;
    size_t i = 0, o = 0;
    while (o < outLen) {
        if (i + 4 > inLen) {
            return 0;
        }
        uint32_t size = Be32(in + i);
        i += 4;
        int junk = (size & 0x80000000u) != 0;
        size &= 0x7FFFFFFFu;
        if (size > outLen - o) {
            return 0;
        }
        if (junk) {
            if (i + LFG_SEED * 4 > inLen) {
                return 0;
            }
            LfgSetSeed(&lfg, in + i);
            LfgSkip(&lfg, (size_t)((dataOff + o) % 0x8000));
            i += LFG_SEED * 4;
            LfgBytes(&lfg, out + o, size);
        } else {
            if (i + size > inLen) {
                return 0;
            }
            memcpy(out + o, in + i, size);
            i += size;
        }
        o += size;
    }
    return 1;
}

static int LoadGroup(Image* im, uint32_t g) {
    if (im->chunkIdx == (int64_t)g) {
        return 1;
    }
    im->chunkIdx = -1;
    uint64_t start = (uint64_t)g * im->chunkSize;
    uint64_t left = im->rawSize - start;
    uint32_t len = left < im->chunkSize ? (uint32_t)left : im->chunkSize;
    uint32_t idx = im->firstGroup + g;
    if (g >= im->numGroups || idx >= im->numGroupEntries) {
        return 0;
    }
    const uint8_t* e = im->groups + (size_t)idx * 12;
    uint64_t fileOff = (uint64_t)Be32(e) << 2;
    uint32_t dataSize = Be32(e + 4);
    uint32_t packedSize = Be32(e + 8);
    int compressed = (dataSize & 0x80000000u) != 0;
    dataSize &= 0x7FFFFFFFu;
    if (dataSize == 0) {
        memset(im->chunk, 0, len);
    } else {
        if (dataSize > im->compCap) {
            free(im->comp);
            im->compCap = dataSize;
            im->comp = (uint8_t*)malloc(dataSize);
            if (!im->comp) {
                im->compCap = 0;
                return 0;
            }
        }
        if (!ReadAt(im->f, fileOff, im->comp, dataSize)) {
            return 0;
        }
        if (packedSize) {
            if (packedSize > im->chunkSize * 2 + 4096 ||
                !Decompress(im, im->comp, dataSize, im->packed, packedSize, compressed) ||
                !Unpack(im->packed, packedSize, im->chunk, len, start)) {
                return 0;
            }
        } else if (!Decompress(im, im->comp, dataSize, im->chunk, len, compressed)) {
            return 0;
        }
    }
    im->chunkIdx = g;
    im->chunkLen = len;
    return 1;
}

static int ImageRead(Image* im, uint64_t off, void* buf, size_t n) {
    uint8_t* out = (uint8_t*)buf;
    if (!im->rvz) {
        return ReadAt(im->f, off, out, n);
    }
    while (n > 0) {
        if (off < 0x80) { // the disc's first 0x80 bytes are kept in the header
            size_t k = (size_t)(0x80 - off) < n ? (size_t)(0x80 - off) : n;
            memcpy(out, im->head + off, k);
            off += k, out += k, n -= k;
            continue;
        }
        if (off < im->rawOff || off >= im->rawOff + im->rawSize) {
            memset(out, 0, n); // outside the stored data: unused disc space
            return 1;
        }
        uint64_t rel = off - im->rawOff;
        uint32_t g = (uint32_t)(rel / im->chunkSize);
        if (!LoadGroup(im, g)) {
            return 0;
        }
        uint32_t at = (uint32_t)(rel - (uint64_t)g * im->chunkSize);
        size_t k = im->chunkLen - at < n ? im->chunkLen - at : n;
        memcpy(out, im->chunk + at, k);
        off += k, out += k, n -= k;
    }
    return 1;
}

static void ImageClose(Image* im) {
    if (im->f) {
        fclose(im->f);
    }
    free(im->groups);
    free(im->chunk);
    free(im->packed);
    free(im->comp);
    if (im->zstd) {
        ZSTD_freeDCtx(im->zstd);
    }
    memset(im, 0, sizeof(*im));
}

static int ImageOpen(Image* im, const char* path) {
    memset(im, 0, sizeof(*im));
    im->f = fopen(path, "rb");
    if (!im->f) {
        snprintf(im->error, sizeof(im->error), "The disc image can't be opened.");
        return 0;
    }
    setvbuf(im->f, NULL, _IOFBF, 1 << 20);
    uint8_t magic[4];
    if (!ReadAt(im->f, 0, magic, 4)) {
        snprintf(im->error, sizeof(im->error), "The disc image is too short.");
        return 0;
    }
    if (memcmp(magic, "RVZ\x01", 4) == 0) {
        im->rvz = 1;
        if (!OpenRvz(im)) {
            if (!im->error[0]) {
                snprintf(im->error, sizeof(im->error), "The RVZ file can't be read (out of memory?).");
            }
            return 0;
        }
        return 1;
    }
    if (memcmp(magic, "WIA\x01", 4) == 0) {
        snprintf(im->error, sizeof(im->error), "WIA images are not supported.\nConvert it to RVZ or ISO in Dolphin.");
        return 0;
    }
    fseek(im->f, 0, SEEK_END);
    im->discSize = (uint64_t)ftell(im->f);
    return 1;
}

// --- Files ----------------------------------------------------------------------------------------
static int Exists(const char* path) {
    FILE* f = fopen(path, "rb");
    if (f) {
        fclose(f);
    }
    return f != NULL;
}

static void MakeDirs(const char* path) { // every folder of path (up to its last '/')
    char tmp[PATH_MAX_LEN];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char* p = tmp + 1; *p; p++) {
        if (*p == '/' && p[-1] != ':') {
            *p = 0;
            MakeDir(tmp);
            *p = '/';
        }
    }
}

static int HasImageExt(const char* name) {
    size_t n = strlen(name);
    if (n < 5 || name[n - 4] != '.') {
        return 0;
    }
    char ext[4];
    for (int i = 0; i < 3; i++) {
        ext[i] = (char)tolower((unsigned char)name[n - 3 + i]);
    }
    ext[3] = 0;
    return !strcmp(ext, "rvz") || !strcmp(ext, "iso") || !strcmp(ext, "gcm");
}

static int FindImage(const char* dir, char* out, size_t outLen) {
    DIR* d = opendir(dir);
    if (!d) {
        return 0;
    }
    int found = 0;
    struct dirent* e;
    while (!found && (e = readdir(d)) != NULL) {
        if (HasImageExt(e->d_name)) {
            snprintf(out, outLen, "%s/%s", dir, e->d_name);
            found = 1;
        }
    }
    closedir(d);
    return found;
}

static const struct DiscManifestFile* ManifestFind(const char* path) {
    for (int i = 0; i < DISC_MANIFEST_FILES; i++) {
        const char* a = s_manifest[i].path;
        const char* b = path;
        while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
            a++, b++;
        }
        if (!*a && !*b) {
            return &s_manifest[i];
        }
    }
    return NULL;
}

// --- Install --------------------------------------------------------------------------------------
typedef struct Job {
    Image im;
    const DiscInstallUi* ui;
    const char* dataDir;
    uint64_t done, total;
    unsigned files;
    uint8_t* buf;
    char msg[400];
} Job;

enum { kCopyBuf = 2 << 20 };

static void Progress(Job* j, const char* name) {
    char text[300];
    snprintf(text, sizeof(text), "Copying the game's files from your disc image.\nThis takes a few minutes; please don't close the app.\n\n%s\n%u MB of %u MB",
             name, (unsigned)(j->done >> 20), (unsigned)(j->total >> 20));
    j->ui->show(j->ui->ctx, "Installing", text, j->total ? (float)((double)j->done / (double)j->total) : 0.0f);
}

static int ExtractFile(Job* j, const char* rel, uint64_t off, uint32_t size) {
    const struct DiscManifestFile* m = ManifestFind(rel);
    if (!m || m->size != size) {
        snprintf(j->msg, sizeof(j->msg), "This disc image doesn't match the supported version\n(unexpected file %s).", rel);
        return 0;
    }
    char path[PATH_MAX_LEN];
    snprintf(path, sizeof(path), "%s/%s", j->dataDir, rel);
    MakeDirs(path);
    FILE* out = fopen(path, "wb");
    if (!out) {
        snprintf(j->msg, sizeof(j->msg), "Can't create %s.", path);
        return 0;
    }
    Progress(j, rel);
    uLong crc = crc32(0L, Z_NULL, 0);
    uint32_t left = size;
    uint64_t lastShown = j->done;
    while (left > 0) {
        uint32_t n = left < kCopyBuf ? left : kCopyBuf;
        if (!ImageRead(&j->im, off, j->buf, n)) {
            fclose(out);
            snprintf(j->msg, sizeof(j->msg), "The disc image is damaged or incomplete\n(reading %s).", rel);
            return 0;
        }
        if (fwrite(j->buf, 1, n, out) != n) {
            fclose(out);
            snprintf(j->msg, sizeof(j->msg), "Can't write %s.\nThe memory card may be full: the game needs about %u MB.", path,
                     (unsigned)(DISC_MANIFEST_BYTES >> 20) + 10);
            return 0;
        }
        crc = crc32(crc, j->buf, n);
        off += n;
        left -= n;
        j->done += n;
        if (j->done - lastShown >= (8u << 20)) {
            Progress(j, rel);
            lastShown = j->done;
        }
    }
    if (fclose(out) != 0) {
        snprintf(j->msg, sizeof(j->msg), "Can't write %s.\nThe memory card may be full.", path);
        return 0;
    }
    if ((uint32_t)crc != m->crc) {
        snprintf(j->msg, sizeof(j->msg), "The disc image is damaged or modified\n(%s doesn't match).", rel);
        return 0;
    }
    j->files++;
    return 1;
}

// Walks the disc's file system table and extracts every file.
static int ExtractAll(Job* j) {
    uint8_t hdr[0x440];
    if (!ImageRead(&j->im, 0, hdr, sizeof(hdr))) {
        snprintf(j->msg, sizeof(j->msg), "The disc image can't be read.");
        return 0;
    }
    if (memcmp(hdr, DISC_MANIFEST_ID, 6) != 0) {
        char id[7];
        memcpy(id, hdr, 6);
        id[6] = 0;
        for (int i = 0; i < 6; i++) {
            id[i] = isprint((unsigned char)id[i]) ? id[i] : '?';
        }
        snprintf(j->msg, sizeof(j->msg),
                 "This disc image is %s.\nOnly the PAL GameCube version (" DISC_MANIFEST_ID ") is supported.", id);
        return 0;
    }
    uint32_t fstOff = Be32(hdr + 0x424), fstSize = Be32(hdr + 0x428);
    if (fstSize < 12 || fstSize > (8u << 20)) {
        snprintf(j->msg, sizeof(j->msg), "The disc image's file table is damaged.");
        return 0;
    }
    uint8_t* fst = (uint8_t*)malloc(fstSize);
    if (!fst || !ImageRead(&j->im, fstOff, fst, fstSize)) {
        free(fst);
        snprintf(j->msg, sizeof(j->msg), "The disc image's file table can't be read.");
        return 0;
    }
    uint32_t count = Be32(fst + 8);
    if (count == 0 || (uint64_t)count * 12 > fstSize) {
        free(fst);
        snprintf(j->msg, sizeof(j->msg), "The disc image's file table is damaged.");
        return 0;
    }
    const char* names = (const char*)fst + count * 12;
    size_t namesLen = fstSize - count * 12;
    // Sizes first, for the progress bar.
    for (uint32_t i = 1; i < count; i++) {
        const uint8_t* e = fst + i * 12;
        if (!(e[0] & 1)) {
            j->total += Be32(e + 8);
        }
    }
    // Folder stack: the entry index each folder ends at, and the path length it adds.
    uint32_t endAt[32];
    size_t pathLen[32];
    int depth = 0;
    char rel[PATH_MAX_LEN];
    rel[0] = 0;
    int ok = 1;
    for (uint32_t i = 1; i < count && ok; i++) {
        while (depth > 0 && i >= endAt[depth - 1]) {
            depth--;
            rel[pathLen[depth]] = 0;
        }
        const uint8_t* e = fst + i * 12;
        uint32_t nameOff = Be32(e) & 0xFFFFFF;
        if (nameOff >= namesLen) {
            snprintf(j->msg, sizeof(j->msg), "The disc image's file table is damaged.");
            ok = 0;
            break;
        }
        const char* name = names + nameOff;
        size_t base = strlen(rel);
        snprintf(rel + base, sizeof(rel) - base, "%s%s", base ? "/" : "", name);
        if (e[0] & 1) { // a folder: its entries follow, up to the end index
            if (depth >= 32) {
                snprintf(j->msg, sizeof(j->msg), "The disc image's file table is damaged.");
                ok = 0;
                break;
            }
            pathLen[depth] = base;
            endAt[depth] = Be32(e + 8);
            depth++;
        } else {
            ok = ExtractFile(j, rel, Be32(e + 4), Be32(e + 8));
            rel[base] = 0;
        }
    }
    free(fst);
    if (ok && j->files != DISC_MANIFEST_FILES) {
        snprintf(j->msg, sizeof(j->msg), "This disc image doesn't match the supported version\n(%u of %u files).", j->files,
                 (unsigned)DISC_MANIFEST_FILES);
        ok = 0;
    }
    return ok;
}

int disc_install(const char* imageDir, const char* dataDir, const DiscInstallUi* ui) {
    char marker[PATH_MAX_LEN], probe[PATH_MAX_LEN], image[PATH_MAX_LEN];
    snprintf(marker, sizeof(marker), "%s/.installing", dataDir);
    snprintf(probe, sizeof(probe), "%s/always.rcf", dataDir);
    int interrupted = Exists(marker);
    if (Exists(probe) && !interrupted) {
        return 1; // the game's files are there (copied by hand, or installed before)
    }
    if (!FindImage(imageDir, image, sizeof(image))) {
        char text[400];
        snprintf(text, sizeof(text),
                 "%s\n\nCopy your GameCube disc image (.rvz, .iso or .gcm)\nto %s/ and start the game again,\n"
                 "or copy the disc's files into %s/.",
                 interrupted ? "The last install didn't finish." : "The game's files weren't found.", imageDir, dataDir);
        port_log("[install] no data and no disc image in %s", imageDir);
        ui->show(ui->ctx, "Game data needed", text, -1.0f);
        ui->wait(ui->ctx);
        return 0;
    }
    port_log("[install] installing from %s", image);
    static Job j;
    memset(&j, 0, sizeof(j));
    j.ui = ui;
    j.dataDir = dataDir;
    ui->show(ui->ctx, "Installing", "Opening the disc image...", 0.0f);
    int ok = ImageOpen(&j.im, image);
    if (!ok) {
        snprintf(j.msg, sizeof(j.msg), "%s", j.im.error);
    } else {
        MakeDir(dataDir);
        FILE* m = fopen(marker, "wb");
        if (m) {
            fclose(m);
        }
        j.buf = (uint8_t*)malloc(kCopyBuf);
        ok = j.buf && ExtractAll(&j);
    }
    ImageClose(&j.im);
    free(j.buf);
    j.buf = NULL;
    if (!ok) {
        port_log("[install] failed: %s", j.msg);
        char text[500];
        snprintf(text, sizeof(text), "%s\n\nImage: %s", j.msg, image);
        ui->show(ui->ctx, "Install failed", text, -1.0f);
        ui->wait(ui->ctx);
        return 0;
    }
    remove(marker);
    port_log("[install] done: %u files, %u MB, all match", j.files, (unsigned)(j.done >> 20));
    char text[600];
    snprintf(text, sizeof(text),
             "All %u files are installed and check out.\n\nDelete the disc image to free %s?\n(The game doesn't need it any more.)",
             j.files, image);
    ui->show(ui->ctx, "Install complete", text, 1.0f);
    if (ui->ask(ui->ctx)) {
        int r = remove(image);
        port_log("[install] disc image %s", r == 0 ? "deleted" : "NOT deleted");
    }
    return 1;
}
