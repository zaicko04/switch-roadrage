// UNIT-NOTE: Doug Lea's malloc 2.7.0 (malloc.c, built with USE_DL_PREFIX, HAVE_MMAP 0,
// MORECORE_CANNOT_TRIM and a MORECORE over the OS arena): .text 0x800C5AE0-0x800C69AC, .bss
// 0x8027CE30 (the malloc_state, 0x478), .sbss 0x802A93A8-0x802A93B8 (MORECORE's static locals),
// no .data. Only sYSMALLOc, mALLOc, fREe, malloc_consolidate and mALLINFo survived the linker
// (the game calls dlmalloc/dlfree from fn_80014BE4/fn_80014C24, dlmallinfo from GameStateWatcher).

/* ----------------------------------------------------------------------------------------- */
/* TU 1: Doug Lea malloc 2.7.0                                                                 */
/* ----------------------------------------------------------------------------------------- */

extern "C" void* OSGetArenaLo(void);
extern "C" void* OSGetArenaHi(void);

typedef unsigned long size_t;
#define INTERNAL_SIZE_T size_t
#define CHUNK_SIZE_T unsigned long
#define Void_t void

#define SIZE_SZ (sizeof(INTERNAL_SIZE_T))
#define MALLOC_ALIGNMENT (2 * SIZE_SZ)
#define MALLOC_ALIGN_MASK (MALLOC_ALIGNMENT - 1)

#define MORECORE_FAILURE (-1)
#define MORECORE(n) gcn_sbrk(n)

// MORECORE: a bump allocator over the OS arena.
// @data 0x802A93A8 s_arenaHi$localstatic0$gcn_sbrk__Fl
// @data 0x802A93AC init$localstatic1$gcn_sbrk__Fl
// @data 0x802A93B0 s_arenaLo$localstatic2$gcn_sbrk__Fl
// @data 0x802A93B4 init$localstatic3$gcn_sbrk__Fl
inline void* gcn_sbrk(long increment) {
    static void* s_arenaHi = 0;
    static void* s_arenaLo = 0;
    if (s_arenaLo == 0) {
        s_arenaLo = OSGetArenaLo();
        s_arenaHi = OSGetArenaHi();
    }
    void* old = s_arenaLo;
    s_arenaLo = (char*)s_arenaLo + increment;
    if (s_arenaLo > s_arenaHi) {
        return (void*)MORECORE_FAILURE;
    }
    return old;
}

struct mallinfo {
    int arena;    /* non-mmapped space allocated from system */
    int ordblks;  /* number of free chunks */
    int smblks;   /* number of fastbin blocks */
    int hblks;    /* number of mmapped regions */
    int hblkhd;   /* space in mmapped regions */
    int usmblks;  /* maximum total allocated space */
    int fsmblks;  /* space available in freed fastbin blocks */
    int uordblks; /* total allocated space */
    int fordblks; /* total free space */
    int keepcost; /* top-most, releasable (via malloc_trim) space */
};

struct malloc_chunk {
    INTERNAL_SIZE_T prev_size; /* Size of previous chunk (if free).  */
    INTERNAL_SIZE_T size;      /* Size in bytes, including overhead. */
    struct malloc_chunk* fd;   /* double links -- used only if free. */
    struct malloc_chunk* bk;
};

typedef struct malloc_chunk* mchunkptr;

#define chunk2mem(p) ((Void_t*)((char*)(p) + 2 * SIZE_SZ))
#define mem2chunk(mem) ((mchunkptr)((char*)(mem)-2 * SIZE_SZ))

#define MIN_CHUNK_SIZE (sizeof(struct malloc_chunk))
#define MINSIZE (CHUNK_SIZE_T)(((MIN_CHUNK_SIZE + MALLOC_ALIGN_MASK) & ~MALLOC_ALIGN_MASK))

#define REQUEST_OUT_OF_RANGE(req) \
    ((CHUNK_SIZE_T)(req) >= (CHUNK_SIZE_T)(INTERNAL_SIZE_T)(-2 * MINSIZE))

#define request2size(req)                                         \
    (((req) + SIZE_SZ + MALLOC_ALIGN_MASK < MINSIZE) ? MINSIZE :  \
     ((req) + SIZE_SZ + MALLOC_ALIGN_MASK) & ~MALLOC_ALIGN_MASK)

#define checked_request2size(req, sz) \
    if (REQUEST_OUT_OF_RANGE(req)) {  \
        return 0;                     \
    }                                 \
    (sz) = request2size(req);

#define PREV_INUSE 0x1
#define prev_inuse(p) ((p)->size & PREV_INUSE)
#define IS_MMAPPED 0x2
#define chunk_is_mmapped(p) ((p)->size & IS_MMAPPED)
#define SIZE_BITS (PREV_INUSE | IS_MMAPPED)

#define chunksize(p) ((p)->size & ~(SIZE_BITS))
#define next_chunk(p) ((mchunkptr)(((char*)(p)) + ((p)->size & ~PREV_INUSE)))
#define prev_chunk(p) ((mchunkptr)(((char*)(p)) - ((p)->prev_size)))
#define chunk_at_offset(p, s) ((mchunkptr)(((char*)(p)) + (s)))

#define inuse(p) \
    ((((mchunkptr)(((char*)(p)) + ((p)->size & ~PREV_INUSE)))->size) & PREV_INUSE)
#define set_inuse(p) \
    ((mchunkptr)(((char*)(p)) + ((p)->size & ~PREV_INUSE)))->size |= PREV_INUSE
#define clear_inuse(p) \
    ((mchunkptr)(((char*)(p)) + ((p)->size & ~PREV_INUSE)))->size &= ~(PREV_INUSE)

#define inuse_bit_at_offset(p, s) (((mchunkptr)(((char*)(p)) + (s)))->size & PREV_INUSE)
#define set_inuse_bit_at_offset(p, s) (((mchunkptr)(((char*)(p)) + (s)))->size |= PREV_INUSE)
#define clear_inuse_bit_at_offset(p, s) (((mchunkptr)(((char*)(p)) + (s)))->size &= ~(PREV_INUSE))

#define set_head_size(p, s) ((p)->size = (((p)->size & PREV_INUSE) | (s)))
#define set_head(p, s) ((p)->size = (s))
#define set_foot(p, s) (((mchunkptr)((char*)(p) + (s)))->prev_size = (s))

typedef struct malloc_chunk* mbinptr;

#define bin_at(m, i) ((mbinptr)((char*)&((m)->bins[(i) << 1]) - (SIZE_SZ << 1)))
#define next_bin(b) ((mbinptr)((char*)(b) + (sizeof(mchunkptr) << 1)))
#define first(b) ((b)->fd)
#define last(b) ((b)->bk)

#define unlink(P, BK, FD) \
    {                     \
        FD = P->fd;       \
        BK = P->bk;       \
        FD->bk = BK;      \
        BK->fd = FD;      \
    }

#define NBINS 128
#define NSMALLBINS 64
#define SMALLBIN_WIDTH 8
#define MIN_LARGE_SIZE 512

#define in_smallbin_range(sz) ((CHUNK_SIZE_T)(sz) < (CHUNK_SIZE_T)MIN_LARGE_SIZE)
#define smallbin_index(sz) (((unsigned)(sz)) >> 3)

#define largebin_index(sz)                                                   \
    (((((CHUNK_SIZE_T)(sz)) >> 6) <= 32)  ? 56 + (((CHUNK_SIZE_T)(sz)) >> 6)  \
     : ((((CHUNK_SIZE_T)(sz)) >> 9) <= 20) ? 91 + (((CHUNK_SIZE_T)(sz)) >> 9)  \
     : ((((CHUNK_SIZE_T)(sz)) >> 12) <= 10) ? 110 + (((CHUNK_SIZE_T)(sz)) >> 12) \
     : ((((CHUNK_SIZE_T)(sz)) >> 15) <= 4) ? 119 + (((CHUNK_SIZE_T)(sz)) >> 15) \
     : ((((CHUNK_SIZE_T)(sz)) >> 18) <= 2) ? 124 + (((CHUNK_SIZE_T)(sz)) >> 18) \
                                           : 126)

#define bin_index(sz) ((in_smallbin_range(sz)) ? smallbin_index(sz) : largebin_index(sz))

#define unsorted_chunks(M) (bin_at(M, 1))
#define initial_top(M) (unsorted_chunks(M))

#define BINMAPSHIFT 5
#define BITSPERMAP (1U << BINMAPSHIFT)
#define BINMAPSIZE (NBINS / BITSPERMAP)

#define idx2block(i) ((i) >> BINMAPSHIFT)
#define idx2bit(i) ((1U << ((i) & ((1U << BINMAPSHIFT) - 1))))

#define mark_bin(m, i) ((m)->binmap[idx2block(i)] |= idx2bit(i))
#define unmark_bin(m, i) ((m)->binmap[idx2block(i)] &= ~(idx2bit(i)))
#define get_binmap(m, i) ((m)->binmap[idx2block(i)] & idx2bit(i))

typedef struct malloc_chunk* mfastbinptr;

#define fastbin_index(sz) ((((unsigned int)(sz)) >> 3) - 2)

#define MAX_FAST_SIZE 80
#define NFASTBINS (fastbin_index(request2size(MAX_FAST_SIZE)) + 1)

#define FASTBIN_CONSOLIDATION_THRESHOLD ((unsigned long)(65536UL))

#define FASTCHUNKS_BIT (1U)
#define have_fastchunks(M) (((M)->max_fast & FASTCHUNKS_BIT) == 0)
#define clear_fastchunks(M) ((M)->max_fast |= FASTCHUNKS_BIT)
#define set_fastchunks(M) ((M)->max_fast &= ~FASTCHUNKS_BIT)

#define NONCONTIGUOUS_BIT (2U)
#define contiguous(M) (((M)->max_fast & NONCONTIGUOUS_BIT) == 0)
#define noncontiguous(M) (((M)->max_fast & NONCONTIGUOUS_BIT) != 0)
#define set_noncontiguous(M) ((M)->max_fast |= NONCONTIGUOUS_BIT)
#define set_contiguous(M) ((M)->max_fast &= ~NONCONTIGUOUS_BIT)

#define set_max_fast(M, s) \
    (M)->max_fast = (((s) == 0) ? SMALLBIN_WIDTH : request2size(s)) | FASTCHUNKS_BIT | \
                    ((M)->max_fast & NONCONTIGUOUS_BIT)

#define DEFAULT_MXFAST 64
#define DEFAULT_TRIM_THRESHOLD (128 * 1024)
#define DEFAULT_TOP_PAD (0)
#define DEFAULT_MMAP_THRESHOLD (128 * 1024)
#define DEFAULT_MMAP_MAX (0)
#define malloc_getpagesize (4096)

struct malloc_state {
    INTERNAL_SIZE_T max_fast;       /* 0x000 low 2 bits used as flags */
    mfastbinptr fastbins[10];       /* 0x004 NFASTBINS */
    mchunkptr top;                  /* 0x02C */
    mchunkptr last_remainder;       /* 0x030 */
    mchunkptr bins[NBINS * 2];      /* 0x034 */
    unsigned int binmap[BINMAPSIZE]; /* 0x434 */
    CHUNK_SIZE_T trim_threshold;    /* 0x444 */
    INTERNAL_SIZE_T top_pad;        /* 0x448 */
    INTERNAL_SIZE_T mmap_threshold; /* 0x44C */
    int n_mmaps;                    /* 0x450 */
    int n_mmaps_max;                /* 0x454 */
    int max_n_mmaps;                /* 0x458 */
    unsigned int pagesize;          /* 0x45C */
    INTERNAL_SIZE_T mmapped_mem;    /* 0x460 */
    INTERNAL_SIZE_T sbrked_mem;     /* 0x464 */
    INTERNAL_SIZE_T max_sbrked_mem; /* 0x468 */
    INTERNAL_SIZE_T max_mmapped_mem; /* 0x46C */
    INTERNAL_SIZE_T max_total_mem;  /* 0x470 */
};

typedef struct malloc_state* mstate;

// @data 0x8027CE30 av_
static struct malloc_state av_;

#define get_malloc_state() (&(av_))

static void malloc_consolidate(mstate);

static inline void malloc_init_state(mstate av) {
    int i;
    mbinptr bin;

    /* Establish circular links for normal bins */
    for (i = 1; i < NBINS; ++i) {
        bin = bin_at(av, i);
        bin->fd = bin->bk = bin;
    }

    av->top_pad = DEFAULT_TOP_PAD;
    av->n_mmaps_max = DEFAULT_MMAP_MAX;
    av->mmap_threshold = DEFAULT_MMAP_THRESHOLD;
    av->trim_threshold = DEFAULT_TRIM_THRESHOLD;

    set_max_fast(av, DEFAULT_MXFAST);

    av->top = initial_top(av);
    av->pagesize = malloc_getpagesize;
}

extern "C" void dlfree(Void_t* mem);

// 0x800C5AE0
static Void_t* sYSMALLOc(INTERNAL_SIZE_T nb, mstate av) {
    mchunkptr old_top;        /* incoming value of av->top */
    INTERNAL_SIZE_T old_size; /* its size */
    char* old_end;            /* its end address */

    long size; /* arg to first MORECORE or mmap call */
    char* brk; /* return value from MORECORE */

    long correction; /* arg to 2nd MORECORE call */
    char* snd_brk;   /* 2nd return val */

    INTERNAL_SIZE_T front_misalign; /* unusable bytes at front of new space */
    INTERNAL_SIZE_T end_misalign;   /* partial page left at end of new space */
    char* aligned_brk;              /* aligned offset into brk */

    mchunkptr p;                 /* the allocated/returned chunk */
    mchunkptr remainder;         /* remainder from allocation */
    CHUNK_SIZE_T remainder_size; /* its size */

    CHUNK_SIZE_T sum; /* for updating stats */

    size_t pagemask = av->pagesize - 1;

    /* Record incoming configuration of top */

    old_top = av->top;
    old_size = chunksize(old_top);
    old_end = (char*)(chunk_at_offset(old_top, old_size));

    brk = snd_brk = (char*)(MORECORE_FAILURE);

    /* Request enough space for nb + pad + overhead */

    size = nb + av->top_pad + MINSIZE;

    /*
      If contiguous, we can subtract out existing space that we hope to
      combine with new space. We add it back later only if
      we don't actually get contiguous space.
    */

    if (contiguous(av)) size -= old_size;

    /* Round to a multiple of page size. */

    size = (size + pagemask) & ~pagemask;

    /* Don't try to call MORECORE if argument is so big as to appear
       negative. */

    if (size > 0) brk = (char*)(MORECORE(size));

    if (brk != (char*)(MORECORE_FAILURE)) {
        av->sbrked_mem += size;

        /* If MORECORE extends previous space, we can likewise extend top size. */

        if (brk == old_end && snd_brk == (char*)(MORECORE_FAILURE)) {
            set_head(old_top, (size + old_size) | PREV_INUSE);
        }

        /*
          Otherwise, make adjustments:
        */

        else {
            front_misalign = 0;
            end_misalign = 0;
            correction = 0;
            aligned_brk = brk;

            /* handle contiguous cases */
            if (contiguous(av)) {
                /* Guarantee alignment of first new chunk made from this space */

                front_misalign = (INTERNAL_SIZE_T)chunk2mem(brk) & MALLOC_ALIGN_MASK;
                if (front_misalign > 0) {
                    correction = MALLOC_ALIGNMENT - front_misalign;
                    aligned_brk += correction;
                }

                /*
                  If this isn't adjacent to existing space, then we will not
                  be able to merge with old_top space, so must add to 2nd request.
                */

                correction += old_size;

                /* Extend the end address to hit a page boundary */
                end_misalign = (INTERNAL_SIZE_T)(brk + size + correction);
                correction += ((end_misalign + pagemask) & ~pagemask) - end_misalign;

                snd_brk = (char*)(MORECORE(correction));

                if (snd_brk == (char*)(MORECORE_FAILURE)) {
                    /*
                      If can't allocate correction, try to at least find out current
                      brk.  It might be enough to proceed without failing.
                    */
                    correction = 0;
                    snd_brk = (char*)(MORECORE(0));
                }
            }

            /* handle non-contiguous cases */
            else {
                /* Find out current end of memory */
                if (snd_brk == (char*)(MORECORE_FAILURE)) {
                    snd_brk = (char*)(MORECORE(0));
                }
            }

            /* Adjust top based on results of second sbrk */
            if (snd_brk != (char*)(MORECORE_FAILURE)) {
                av->top = (mchunkptr)aligned_brk;
                set_head(av->top, (snd_brk - aligned_brk + correction) | PREV_INUSE);
                av->sbrked_mem += correction;

                /*
                  If not the first time through, we either have a
                  gap due to foreign sbrk or a non-contiguous region.  Insert a
                  double fencepost at old_top to prevent consolidation with space
                  we don't own. These fenceposts are artificial chunks that are
                  marked as inuse and are in any case too small to use.  We need
                  two to make sizes and alignments work out.
                */

                if (old_size != 0) {
                    /*
                       Shrink old_top to insert fenceposts, keeping size a
                       multiple of MALLOC_ALIGNMENT. We know there is at least
                       enough space in old_top to do this.
                    */
                    old_size = (old_size - 3 * SIZE_SZ) & ~MALLOC_ALIGN_MASK;
                    set_head(old_top, old_size | PREV_INUSE);

                    /*
                      Note that the following assignments completely overwrite
                      old_top when old_size was previously MINSIZE.  This is
                      intentional. We need the fencepost, even if old_top otherwise gets
                      lost.
                    */
                    chunk_at_offset(old_top, old_size)->size = SIZE_SZ | PREV_INUSE;

                    chunk_at_offset(old_top, old_size + SIZE_SZ)->size = SIZE_SZ | PREV_INUSE;

                    /* If possible, release the rest. */
                    if (old_size >= MINSIZE) {
                        dlfree(chunk2mem(old_top));
                    }
                }
            }
        }

        /* Update statistics */
        sum = av->sbrked_mem;
        if (sum > (CHUNK_SIZE_T)(av->max_sbrked_mem)) av->max_sbrked_mem = sum;

        sum += av->mmapped_mem;
        if (sum > (CHUNK_SIZE_T)(av->max_total_mem)) av->max_total_mem = sum;

        /* finally, do the allocation */

        p = av->top;
        size = chunksize(p);

        /* check that one of the above allocation paths succeeded */
        if ((CHUNK_SIZE_T)(size) >= (CHUNK_SIZE_T)(nb + MINSIZE)) {
            remainder_size = size - nb;
            remainder = chunk_at_offset(p, nb);
            av->top = remainder;
            set_head(p, nb | PREV_INUSE);
            set_head(remainder, remainder_size | PREV_INUSE);
            return chunk2mem(p);
        }
    }

    /* catch all failure paths */
    return 0;
}

// 0x800C5E84
extern "C" Void_t* dlmalloc(size_t bytes) {
    mstate av = get_malloc_state();

    INTERNAL_SIZE_T nb; /* normalized request size */
    unsigned int idx;   /* associated bin index */
    mbinptr bin;        /* associated bin */
    mfastbinptr* fb;    /* associated fastbin */

    mchunkptr victim; /* inspected/selected chunk */
    INTERNAL_SIZE_T size; /* its size */
    int victim_index;     /* its bin index */

    mchunkptr remainder;         /* remainder from a split */
    CHUNK_SIZE_T remainder_size; /* its size */

    unsigned int block; /* bit map traverser */
    unsigned int bit;   /* bit map traverser */
    unsigned int map;   /* current word of binmap */

    mchunkptr fwd; /* misc temp for linking */
    mchunkptr bck; /* misc temp for linking */

    /*
      Convert request size to internal form by adding SIZE_SZ bytes
      overhead plus possibly more to obtain necessary alignment and/or
      to obtain a size of at least MINSIZE, the smallest allocatable
      size. Also, checked_request2size traps (returning 0) request sizes
      that are so large that they wrap around zero when padded and
      aligned.
    */

    checked_request2size(bytes, nb);

    /*
      If the size qualifies as a fastbin, first check corresponding bin.
    */

    if ((CHUNK_SIZE_T)(nb) <= (CHUNK_SIZE_T)(av->max_fast)) {
        fb = &(av->fastbins[(fastbin_index(nb))]);
        if ((victim = *fb) != 0) {
            *fb = victim->fd;
            return chunk2mem(victim);
        }
    }

    /*
      If a small request, check regular bin.  Since these "smallbins"
      hold one size each, no searching within bins is necessary.
    */

    if (in_smallbin_range(nb)) {
        idx = smallbin_index(nb);
        bin = bin_at(av, idx);

        if ((victim = last(bin)) != bin) {
            if (victim == 0) /* initialization check */
                malloc_consolidate(av);
            else {
                bck = victim->bk;
                set_inuse_bit_at_offset(victim, nb);
                bin->bk = bck;
                bck->fd = bin;

                return chunk2mem(victim);
            }
        }
    }

    /*
       If this is a large request, consolidate fastbins before continuing.
    */

    else {
        idx = largebin_index(nb);
        if (have_fastchunks(av)) malloc_consolidate(av);
    }

    /*
      Process recently freed or remaindered chunks, taking one only if
      it is exact fit, or, if this a small request, the chunk is remainder from
      the most recent non-exact fit.  Place other traversed chunks in
      bins.
    */

    for (;;) {
        while ((victim = unsorted_chunks(av)->bk) != unsorted_chunks(av)) {
            bck = victim->bk;
            size = chunksize(victim);

            /*
               If a small request, try to use last remainder if it is the
               only chunk in unsorted bin.
            */

            if (in_smallbin_range(nb) && bck == unsorted_chunks(av) &&
                victim == av->last_remainder &&
                (CHUNK_SIZE_T)(size) > (CHUNK_SIZE_T)(nb + MINSIZE)) {
                /* split and reattach remainder */
                remainder_size = size - nb;
                remainder = chunk_at_offset(victim, nb);
                unsorted_chunks(av)->bk = unsorted_chunks(av)->fd = remainder;
                av->last_remainder = remainder;
                remainder->bk = remainder->fd = unsorted_chunks(av);

                set_head(victim, nb | PREV_INUSE);
                set_head(remainder, remainder_size | PREV_INUSE);
                set_foot(remainder, remainder_size);

                return chunk2mem(victim);
            }

            /* remove from unsorted list */
            unsorted_chunks(av)->bk = bck;
            bck->fd = unsorted_chunks(av);

            /* Take now instead of binning if exact fit */

            if (size == nb) {
                set_inuse_bit_at_offset(victim, size);
                return chunk2mem(victim);
            }

            /* place chunk in bin */

            if (in_smallbin_range(size)) {
                victim_index = smallbin_index(size);
                bck = bin_at(av, victim_index);
                fwd = bck->fd;
            } else {
                victim_index = largebin_index(size);
                bck = bin_at(av, victim_index);
                fwd = bck->fd;

                /* maintain large bins in sorted order */
                if (fwd != bck) {
                    size |= PREV_INUSE; /* Or with inuse bit to speed comparisons */
                    /* if smaller than smallest, bypass loop below */
                    if ((CHUNK_SIZE_T)(size) <= (CHUNK_SIZE_T)(bck->bk->size)) {
                        fwd = bck;
                        bck = bck->bk;
                    } else {
                        while ((CHUNK_SIZE_T)(size) < (CHUNK_SIZE_T)(fwd->size)) fwd = fwd->fd;
                        bck = fwd->bk;
                    }
                }
            }

            mark_bin(av, victim_index);
            victim->bk = bck;
            victim->fd = fwd;
            fwd->bk = victim;
            bck->fd = victim;
        }

        /*
          If a large request, scan through the chunks of current bin to
          find one that fits.  (It will be the first one that fits.)
        */

        if (!in_smallbin_range(nb)) {
            bin = bin_at(av, idx);

            /* skip scan if empty or largest chunk is too small */
            if ((victim = last(bin)) != bin &&
                (CHUNK_SIZE_T)(first(bin)->size) >= (CHUNK_SIZE_T)(nb)) {
                while (((CHUNK_SIZE_T)(size = chunksize(victim)) < (CHUNK_SIZE_T)(nb)))
                    victim = victim->bk;

                remainder_size = size - nb;
                unlink(victim, bck, fwd);

                /* Exhaust */
                if (remainder_size < MINSIZE) {
                    set_inuse_bit_at_offset(victim, size);
                    return chunk2mem(victim);
                }
                /* Split */
                else {
                    remainder = chunk_at_offset(victim, nb);
                    unsorted_chunks(av)->bk = unsorted_chunks(av)->fd = remainder;
                    remainder->bk = remainder->fd = unsorted_chunks(av);
                    set_head(victim, nb | PREV_INUSE);
                    set_head(remainder, remainder_size | PREV_INUSE);
                    set_foot(remainder, remainder_size);
                    return chunk2mem(victim);
                }
            }
        }

        /*
          Search for a chunk by scanning bins, starting with next largest
          bin. This search is strictly by best-fit; i.e., the smallest
          (with ties going to approximately the least recently used) chunk
          that fits is selected.

          The bitmap avoids needing to check that most blocks are nonempty.
        */

        ++idx;
        bin = bin_at(av, idx);
        block = idx2block(idx);
        map = av->binmap[block];
        bit = idx2bit(idx);

        for (;;) {
            /* Skip rest of block if there are no more set bits in this block.  */
            if (bit > map || bit == 0) {
                do {
                    if (++block >= BINMAPSIZE) /* out of bins */
                        goto use_top;
                } while ((map = av->binmap[block]) == 0);

                bin = bin_at(av, (block << BINMAPSHIFT));
                bit = 1;
            }

            /* Advance to bin with set bit. There must be one. */
            while ((bit & map) == 0) {
                bin = next_bin(bin);
                bit <<= 1;
            }

            /* Inspect the bin. It is likely to be non-empty */
            victim = last(bin);

            /*  If a false alarm (empty bin), clear the bit. */
            if (victim == bin) {
                av->binmap[block] = map &= ~bit; /* Write through */
                bin = next_bin(bin);
                bit <<= 1;
            }

            else {
                size = chunksize(victim);

                remainder_size = size - nb;

                /* unlink */
                bck = victim->bk;
                bin->bk = bck;
                bck->fd = bin;

                /* Exhaust */
                if (remainder_size < MINSIZE) {
                    set_inuse_bit_at_offset(victim, size);
                    return chunk2mem(victim);
                }

                /* Split */
                else {
                    remainder = chunk_at_offset(victim, nb);

                    unsorted_chunks(av)->bk = unsorted_chunks(av)->fd = remainder;
                    remainder->bk = remainder->fd = unsorted_chunks(av);
                    /* advertise as last remainder */
                    if (in_smallbin_range(nb)) av->last_remainder = remainder;

                    set_head(victim, nb | PREV_INUSE);
                    set_head(remainder, remainder_size | PREV_INUSE);
                    set_foot(remainder, remainder_size);
                    return chunk2mem(victim);
                }
            }
        }

    use_top:
        /*
          If large enough, split off the chunk bordering the end of memory
          (held in av->top).
        */

        victim = av->top;
        size = chunksize(victim);

        if ((CHUNK_SIZE_T)(size) >= (CHUNK_SIZE_T)(nb + MINSIZE)) {
            remainder_size = size - nb;
            remainder = chunk_at_offset(victim, nb);
            av->top = remainder;
            set_head(victim, nb | PREV_INUSE);
            set_head(remainder, remainder_size | PREV_INUSE);

            return chunk2mem(victim);
        }

        /*
          If there is space available in fastbins, consolidate and retry,
          to possibly avoid expanding memory. This can occur only if nb is
          in smallbin range so we didn't consolidate upon entry.
        */

        else if (have_fastchunks(av)) {
            malloc_consolidate(av);
            idx = smallbin_index(nb); /* restore original bin index */
        }

        /*
           Otherwise, relay to handle system-dependent cases
        */
        else
            return sYSMALLOc(nb, av);
    }
}

// 0x800C63E4
extern "C" void dlfree(Void_t* mem) {
    mstate av = get_malloc_state();

    mchunkptr p;              /* chunk corresponding to mem */
    INTERNAL_SIZE_T size;     /* its size */
    mfastbinptr* fb;          /* associated fastbin */
    mchunkptr nextchunk;      /* next contiguous chunk */
    INTERNAL_SIZE_T nextsize; /* its size */
    int nextinuse;            /* true if nextchunk is used */
    INTERNAL_SIZE_T prevsize; /* size of previous contiguous chunk */
    mchunkptr bck;            /* misc temp for linking */
    mchunkptr fwd;            /* misc temp for linking */

    /* free(0) has no effect */
    if (mem != 0) {
        p = mem2chunk(mem);
        size = chunksize(p);

        /*
          If eligible, place chunk on a fastbin so it can be found
          and used quickly in malloc.
        */

        if ((CHUNK_SIZE_T)(size) <= (CHUNK_SIZE_T)(av->max_fast)) {
            set_fastchunks(av);
            fb = &(av->fastbins[fastbin_index(size)]);
            p->fd = *fb;
            *fb = p;
        }

        /*
           Consolidate other non-mmapped chunks as they arrive.
        */

        else if (!chunk_is_mmapped(p)) {
            nextchunk = chunk_at_offset(p, size);
            nextsize = chunksize(nextchunk);

            /* consolidate backward */
            if (!prev_inuse(p)) {
                prevsize = p->prev_size;
                size += prevsize;
                p = chunk_at_offset(p, -((long)prevsize));
                unlink(p, bck, fwd);
            }

            if (nextchunk != av->top) {
                /* get and clear inuse bit */
                nextinuse = inuse_bit_at_offset(nextchunk, nextsize);
                set_head(nextchunk, nextsize);

                /* consolidate forward */
                if (!nextinuse) {
                    unlink(nextchunk, bck, fwd);
                    size += nextsize;
                }

                /*
                  Place the chunk in unsorted chunk list. Chunks are
                  not placed into regular bins until after they have
                  been given one chance to be used in malloc.
                */

                bck = unsorted_chunks(av);
                fwd = bck->fd;
                p->bk = bck;
                p->fd = fwd;
                bck->fd = p;
                fwd->bk = p;

                set_head(p, size | PREV_INUSE);
                set_foot(p, size);
            }

            /*
               If the chunk borders the current high end of memory,
               consolidate into top
            */

            else {
                size += nextsize;
                set_head(p, size | PREV_INUSE);
                av->top = p;
            }

            /*
              If freeing a large space, consolidate possibly-surrounding
              chunks. (MORECORE_CANNOT_TRIM: no trimming.)
            */

            if ((CHUNK_SIZE_T)(size) >= FASTBIN_CONSOLIDATION_THRESHOLD) {
                if (have_fastchunks(av)) malloc_consolidate(av);
            }
        }
    }
}

// 0x800C6520
static void malloc_consolidate(mstate av) {
    mfastbinptr* fb;           /* current fastbin being consolidated */
    mfastbinptr* maxfb;        /* last fastbin (for loop control) */
    mchunkptr p;               /* current chunk being consolidated */
    mchunkptr nextp;           /* next chunk to consolidate */
    mchunkptr unsorted_bin;    /* bin header */
    mchunkptr first_unsorted;  /* chunk to link to */

    /* These have same use as in free() */
    mchunkptr nextchunk;
    INTERNAL_SIZE_T size;
    INTERNAL_SIZE_T nextsize;
    INTERNAL_SIZE_T prevsize;
    int nextinuse;
    mchunkptr bck;
    mchunkptr fwd;

    /*
      If max_fast is 0, we know that av hasn't
      yet been initialized, in which case do so below
    */

    if (av->max_fast != 0) {
        clear_fastchunks(av);

        unsorted_bin = unsorted_chunks(av);

        /*
          Remove each chunk from fast bin and consolidate it, placing it
          then in unsorted bin. Among other reasons for doing this,
          placing in unsorted bin avoids needing to calculate actual bins
          until malloc is sure that chunks aren't immediately going to be
          reused anyway.
        */

        maxfb = &(av->fastbins[fastbin_index(av->max_fast)]);
        fb = &(av->fastbins[0]);
        do {
            if ((p = *fb) != 0) {
                *fb = 0;

                do {
                    nextp = p->fd;

                    /* Slightly streamlined version of consolidation code in free() */
                    size = p->size & ~PREV_INUSE;
                    nextchunk = chunk_at_offset(p, size);
                    nextsize = chunksize(nextchunk);

                    if (!prev_inuse(p)) {
                        prevsize = p->prev_size;
                        size += prevsize;
                        p = chunk_at_offset(p, -((long)prevsize));
                        unlink(p, bck, fwd);
                    }

                    if (nextchunk != av->top) {
                        nextinuse = inuse_bit_at_offset(nextchunk, nextsize);
                        set_head(nextchunk, nextsize);

                        if (!nextinuse) {
                            size += nextsize;
                            unlink(nextchunk, bck, fwd);
                        }

                        first_unsorted = unsorted_bin->fd;
                        unsorted_bin->fd = p;
                        first_unsorted->bk = p;

                        set_head(p, size | PREV_INUSE);
                        p->bk = unsorted_bin;
                        p->fd = first_unsorted;
                        set_foot(p, size);
                    }

                    else {
                        size += nextsize;
                        set_head(p, size | PREV_INUSE);
                        av->top = p;
                    }

                } while ((p = nextp) != 0);
            }
        } while (fb++ != maxfb);
    } else {
        malloc_init_state(av);
    }
}

// 0x800C6788
extern "C" struct mallinfo dlmallinfo() {
    mstate av = get_malloc_state();
    struct mallinfo mi;
    int i;
    mbinptr b;
    mchunkptr p;
    INTERNAL_SIZE_T avail;
    INTERNAL_SIZE_T fastavail;
    int nblocks;
    int nfastblocks;

    /* Ensure initialization */
    if (av->top == 0) malloc_consolidate(av);

    /* Account for top */
    avail = chunksize(av->top);
    nblocks = 1; /* top always exists */

    /* traverse fastbins */
    nfastblocks = 0;
    fastavail = 0;

    for (i = 0; i < NFASTBINS; ++i) {
        for (p = av->fastbins[i]; p != 0; p = p->fd) {
            ++nfastblocks;
            fastavail += chunksize(p);
        }
    }

    avail += fastavail;

    /* traverse regular bins */
    for (i = 1; i < NBINS; ++i) {
        b = bin_at(av, i);
        for (p = last(b); p != b; p = p->bk) {
            ++nblocks;
            avail += chunksize(p);
        }
    }

    mi.smblks = nfastblocks;
    mi.ordblks = nblocks;
    mi.fordblks = avail;
    mi.uordblks = av->sbrked_mem - avail;
    mi.arena = av->sbrked_mem;
    mi.hblks = av->n_mmaps;
    mi.hblkhd = av->mmapped_mem;
    mi.fsmblks = fastavail;
    mi.keepcost = chunksize(av->top);
    mi.usmblks = av->max_total_mem;
    return mi;
}

// End of malloc.c: drop its macros before the BootCheck TU includes headers.
#undef INTERNAL_SIZE_T
#undef CHUNK_SIZE_T
#undef Void_t
#undef SIZE_SZ
#undef MALLOC_ALIGNMENT
#undef MALLOC_ALIGN_MASK
#undef MORECORE_FAILURE
#undef MORECORE
#undef chunk2mem
#undef mem2chunk
#undef MIN_CHUNK_SIZE
#undef MINSIZE
#undef REQUEST_OUT_OF_RANGE
#undef request2size
#undef checked_request2size
#undef PREV_INUSE
#undef prev_inuse
#undef IS_MMAPPED
#undef chunk_is_mmapped
#undef SIZE_BITS
#undef chunksize
#undef next_chunk
#undef prev_chunk
#undef chunk_at_offset
#undef inuse
#undef set_inuse
#undef clear_inuse
#undef inuse_bit_at_offset
#undef set_inuse_bit_at_offset
#undef clear_inuse_bit_at_offset
#undef set_head_size
#undef set_head
#undef set_foot
#undef bin_at
#undef next_bin
#undef first
#undef last
#undef unlink
#undef NBINS
#undef NSMALLBINS
#undef SMALLBIN_WIDTH
#undef MIN_LARGE_SIZE
#undef in_smallbin_range
#undef smallbin_index
#undef largebin_index
#undef bin_index
#undef unsorted_chunks
#undef initial_top
#undef BINMAPSHIFT
#undef BITSPERMAP
#undef BINMAPSIZE
#undef idx2block
#undef idx2bit
#undef mark_bin
#undef unmark_bin
#undef get_binmap
#undef fastbin_index
#undef MAX_FAST_SIZE
#undef NFASTBINS
#undef FASTBIN_CONSOLIDATION_THRESHOLD
#undef FASTCHUNKS_BIT
#undef have_fastchunks
#undef clear_fastchunks
#undef set_fastchunks
#undef NONCONTIGUOUS_BIT
#undef contiguous
#undef noncontiguous
#undef set_noncontiguous
#undef set_contiguous
#undef set_max_fast
#undef DEFAULT_MXFAST
#undef DEFAULT_TRIM_THRESHOLD
#undef DEFAULT_TOP_PAD
#undef DEFAULT_MMAP_THRESHOLD
#undef DEFAULT_MMAP_MAX
#undef malloc_getpagesize
#undef get_malloc_state

