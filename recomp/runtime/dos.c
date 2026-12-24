/* DOS (int 21h, DOS/4GW flavour), BIOS (10h, 16h, 1Ah, 33h) and DPMI (31h) services. */
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "runtime.h"

uint32_t pm_vec[256];
uint16_t pm_vec_sel[256];
int log_dos;

static char game_dir[1024];
static uint32_t dta_addr = PSP_BASE + 0x80;

static uint32_t dosmem_next = DOSMEM_BASE;
static int exit_code_last;

#define DS_EDX (SEGBASE_DS + EDX)
#define SET_CF() (cpu.cf = 1)
#define CLR_CF() (cpu.cf = 0)

static void dos_error(int code) {
    AX = (uint16_t)code;
    SET_CF();
}

/* ---- paths ------------------------------------------------------------- */
static void guest_str(uint32_t a, char *out, size_t n) {
    size_t i = 0;
    for (; i + 1 < n && RD8(a + i); i++) out[i] = (char)RD8(a + i);
    out[i] = 0;
}

/* Map a DOS path onto the game directory, matching each component case-insensitively. */
void host_path(const char *dos, char *out, size_t n) {
    char tmp[512];
    snprintf(tmp, sizeof tmp, "%s", dos);
    char *p = tmp;
    if (isalpha((unsigned char)p[0]) && p[1] == ':') p += 2;
    for (char *q = p; *q; q++)
        if (*q == '\\') *q = '/';
    while (*p == '/') p++;
    /* Absolute DOS paths like \OMF\FOO.DAT: drop a leading directory named like the game dir. */
    snprintf(out, n, "%s", game_dir);
    char *save, *comp = strtok_r(p, "/", &save);
    while (comp) {
        if (!strcmp(comp, ".")) { comp = strtok_r(NULL, "/", &save); continue; }
        char found[256] = "";
        DIR *d = opendir(out);
        if (d) {
            struct dirent *e;
            while ((e = readdir(d)))
                if (!strcasecmp(e->d_name, comp)) { snprintf(found, sizeof found, "%s", e->d_name); break; }
            closedir(d);
        }
        if (!found[0]) {
            snprintf(found, sizeof found, "%s", comp);
            for (char *c = found; *c; c++) *c = (char)toupper((unsigned char)*c);
        }
        size_t len = strlen(out);
        snprintf(out + len, n - len, "/%s", found);
        comp = strtok_r(NULL, "/", &save);
    }
}

/* Files SETUP.EXE would have written. Served from memory when the game folder lacks them,
   so the folder is never modified just to make the game start. */
static int virtual_file(const char *dos_name) {
    const char *base = strrchr(dos_name, '\\');
    base = base ? base + 1 : dos_name;
    const char *content = NULL;
    size_t len = 0;
    if (!strcasecmp(base, "SETUP.INI")) { content = "LANG=\"1\"\r\n"; len = strlen(content); }
    else if (!strcasecmp(base, "SOUNDCRD.INF")) { content = "MASINOSNDCRD\0"; len = 13; }
    if (!content) return -1;
    int fd = memfd_create(base, 0);
    if (fd < 0) return -1;
    if (write(fd, content, len) != (ssize_t)len) { close(fd); return -1; }
    lseek(fd, 0, SEEK_SET);
    logmsg("%s not found, using built-in default", base);
    return fd;
}

/* ---- file handles ------------------------------------------------------- */
#define MAX_HANDLES 20           /* as in DOS, and the size of the C library's own table */
static int handles[MAX_HANDLES];

static int handle_new(int fd) {
    for (int h = 5; h < MAX_HANDLES; h++)
        if (handles[h] < 0) { handles[h] = fd; return h; }
    return -1;
}

/* Open files, one bit per handle. */
uint32_t dos_open_files(void) {
    uint32_t mask = 0;
    for (int h = 5; h < MAX_HANDLES; h++) mask |= (uint32_t)(handles[h] >= 0) << h;
    return mask;
}

void dos_close_others(uint32_t keep) {
    for (int h = 5; h < MAX_HANDLES; h++)
        if (handles[h] >= 0 && !(keep >> h & 1)) { close(handles[h]); handles[h] = -1; }
}

static int handle_fd(int h) { return (h >= 0 && h < MAX_HANDLES) ? handles[h] : -1; }
int dos_host_file(int handle) { return handle_fd(handle); }

/* ---- find first / next -------------------------------------------------- */
static struct {
    char dir[1024];
    char pattern[16];
    DIR *d;
    int attrs;
    char last[256];             /* self-test: the name returned last */
} find;

/* The next file of the folder. In a self-test they come by name, as it puts back what a run has deleted, which
   changes their order. */
static struct dirent *find_next_file(void) {
    static struct dirent next;
    struct dirent *e;
    if (!SELFTEST) return readdir(find.d);
    bool found = false;
    rewinddir(find.d);
    while ((e = readdir(find.d)))
        if (strcmp(e->d_name, find.last) > 0 && (!found || strcmp(e->d_name, next.d_name) < 0)) next = *e, found = true;
    if (!found) return NULL;
    snprintf(find.last, sizeof find.last, "%s", next.d_name);
    return &next;
}

static int dos_match(const char *pat, const char *name) {
    /* DOS 8.3 wildcard match: '*' matches to end of the name or extension part. */
    char pn[9] = "", pe[4] = "", nn[9] = "", ne[4] = "";
    const char *dot = strchr(pat, '.');
    snprintf(pn, sizeof pn, "%.*s", (int)(dot ? dot - pat : (long)strlen(pat)), pat);
    if (dot) snprintf(pe, sizeof pe, "%s", dot + 1);
    dot = strchr(name, '.');
    if (dot && strchr(dot + 1, '.')) return 0;
    if (strlen(name) > 12) return 0;
    snprintf(nn, sizeof nn, "%.*s", (int)(dot ? dot - name : (long)strlen(name)), name);
    if (dot) snprintf(ne, sizeof ne, "%s", dot + 1);
    if (!strchr(pat, '.')) snprintf(pe, sizeof pe, "%s", "");
    for (int part = 0; part < 2; part++) {
        const char *p = part ? pe : pn, *s = part ? ne : nn;
        int len = part ? 3 : 8;
        for (int i = 0; i < len; i++) {
            char pc = p[0] ? p[0] : ' ', sc = s[0] ? (char)toupper((unsigned char)s[0]) : ' ';
            if (pc == '*') break;
            if (pc != '?' && toupper((unsigned char)pc) != sc) return 0;
            if (p[0]) p++;
            if (s[0]) s++;
        }
    }
    if (!strchr(pat, '.') && ne[0] && !strchr(pat, '*')) return 0;
    return 1;
}

static int find_next_entry(void) {
    struct dirent *e;
    while (find.d && (e = find_next_file())) {
        if (e->d_name[0] == '.') continue;
        if (!dos_match(find.pattern, e->d_name)) continue;
        char full[1400];
        snprintf(full, sizeof full, "%s/%s", find.dir, e->d_name);
        struct stat st;
        if (stat(full, &st)) continue;
        int is_dir = S_ISDIR(st.st_mode);
        if (is_dir && !(find.attrs & 0x10)) continue;
        memset(mem + dta_addr, 0, 0x15);                /* DOS's own notes, which we don't need */
        WR8(dta_addr + 0x15, is_dir ? 0x10 : 0x20);
        struct tm tm;
        time_t changed = SELFTEST ? 1000000000 : st.st_mtime;           /* the same for both runs of a test */
        localtime_r(&changed, &tm);
        WR16(dta_addr + 0x16, (tm.tm_hour << 11) | (tm.tm_min << 5) | (tm.tm_sec / 2));
        WR16(dta_addr + 0x18, ((tm.tm_year - 80) << 9) | ((tm.tm_mon + 1) << 5) | tm.tm_mday);
        WR32(dta_addr + 0x1A, (uint32_t)st.st_size);
        for (int i = 0; i < 13; i++) {
            char c = i < (int)strlen(e->d_name) ? (char)toupper((unsigned char)e->d_name[i]) : 0;
            WR8(dta_addr + 0x1E + i, c);
        }
        note_write(dta_addr, 0x2B);
        if (SELFTEST) WR16(dta_addr + 0x2B, 0);         /* the C library copies these two bytes too, from a stack nobody set */
        return 1;
    }
    return 0;
}

/* ---- memory --------------------------------------------------------------- */
/* DPMI memory: whole pages from HEAP_BASE up to heap_next, which only rises. Every page below it
   belongs to one entry of this list, kept in address order; freed ones are handed out again. */
static struct heap_block { uint32_t addr, size; int used; } *heap_blocks;
static size_t heap_block_count, heap_block_max;
static uint32_t heap_next = HEAP_BASE;
static uint64_t heap_changed;

static void heap_insert(size_t i, uint32_t addr, uint32_t size, int used) {
    if (heap_block_count == heap_block_max) {
        heap_block_max = heap_block_max ? 2 * heap_block_max : 256;
        heap_blocks = realloc(heap_blocks, heap_block_max * sizeof *heap_blocks);
        if (!heap_blocks) { fprintf(stderr, "out of memory\n"); abort(); }
    }
    memmove(heap_blocks + i + 1, heap_blocks + i, (heap_block_count - i) * sizeof *heap_blocks);
    heap_blocks[i] = (struct heap_block){addr, size, used};
    heap_block_count++;
}

static void heap_remove(size_t i) {
    heap_block_count--;
    memmove(heap_blocks + i, heap_blocks + i + 1, (heap_block_count - i) * sizeof *heap_blocks);
}

static struct heap_block *heap_find(uint32_t addr) {
    for (size_t i = 0; i < heap_block_count; i++)
        if (heap_blocks[i].used && heap_blocks[i].addr == addr) return &heap_blocks[i];
    return NULL;
}

/* Zeroed memory: the smallest freed block that fits, or new memory. 0 when there is none. */
uint32_t heap_alloc(uint32_t size) {
    if (size > HEAP_END - HEAP_BASE) return 0;
    uint32_t pages = size ? (size + 0xFFF) & ~0xFFFu : 0x1000;
    size_t best = heap_block_count;
    for (size_t i = 0; i < heap_block_count; i++)
        if (!heap_blocks[i].used && heap_blocks[i].size >= pages &&
            (best == heap_block_count || heap_blocks[i].size < heap_blocks[best].size)) best = i;
    uint32_t a;
    if (best < heap_block_count) {
        uint32_t rest = heap_blocks[best].size - pages;
        a = heap_blocks[best].addr;
        heap_blocks[best].size = pages;
        heap_blocks[best].used = 1;
        if (rest) heap_insert(best + 1, a + pages, rest, 0);
    } else {
        /* new memory, starting with the last block if that is free */
        struct heap_block *last = heap_block_count ? &heap_blocks[heap_block_count - 1] : NULL;
        a = last && !last->used ? last->addr : heap_next;
        if (pages > HEAP_END - a) return 0;
        heap_next = a + pages;
        if (last && !last->used) *last = (struct heap_block){a, pages, 1};
        else heap_insert(heap_block_count, a, pages, 1);
    }
    heap_changed++;
    memset(mem + a, 0, pages);
    note_write(a, pages);
    return a;
}

/* Give back a block from heap_alloc(). Its contents stay until it is handed out again. */
int heap_free(uint32_t addr) {
    struct heap_block *b = heap_find(addr);
    if (!b) return 0;
    size_t i = (size_t)(b - heap_blocks);
    b->used = 0;
    if (i + 1 < heap_block_count && !heap_blocks[i + 1].used) {
        heap_blocks[i].size += heap_blocks[i + 1].size;
        heap_remove(i + 1);
    }
    if (i > 0 && !heap_blocks[i - 1].used) {
        heap_blocks[i - 1].size += heap_blocks[i].size;
        heap_remove(i);
    }
    heap_changed++;
    return 1;
}

/* A block of another size with the same contents, usually elsewhere. 0 (old block kept) when
   there is no memory for it or `addr` is not a block. */
static uint32_t heap_resize(uint32_t addr, uint32_t size) {
    struct heap_block *b = heap_find(addr);
    if (!b) return 0;
    uint32_t old_size = b->size;
    uint32_t a = heap_alloc(size);
    if (!a) return 0;
    uint32_t n = size < old_size ? size : old_size;
    memcpy(mem + a, mem + addr, n);
    note_write(a, n);
    heap_free(addr);
    return a;
}

uint32_t heap_top(void) { return heap_next; }

uint64_t heap_changes(void) { return heap_changed; }

/* Memory in use, for the exit report of long test runs. */
uint32_t heap_used(void) {
    uint32_t n = 0;
    for (size_t i = 0; i < heap_block_count; i++)
        if (heap_blocks[i].used) n += heap_blocks[i].size;
    return n;
}

/* ---- int 21h -------------------------------------------------------------- */
static void int21(void) {
    uint8_t fn = AH;
    char name[512], path[1400];
    if (log_dos) logmsg("int21 AX=%04x BX=%04x CX=%04x EDX=%08x", AX, BX, CX, EDX);
    switch (fn) {
    case 0x01: /* read char with echo */
    case 0x07:
    case 0x08: {
        cpu_int(0x16, 0);
        break;
    }
    case 0x02: putchar(DL); fflush(stdout); break;
    case 0x09: {
        for (uint32_t a = DS_EDX; RD8(a) != '$'; a++) putchar(RD8(a));
        fflush(stdout);
        break;
    }
    case 0x0B: AL = 0; break;
    case 0x0E: AL = 26; break;
    case 0x19: AL = 2; break;
    case 0x1A: dta_addr = DS_EDX; break;
    case 0x25: pm_vec[AL] = EDX; pm_vec_sel[AL] = cpu.ds;
        if (log_dos || 1) logmsg("set vector %02x -> %04x:%08x", AL, cpu.ds, EDX);
        break;
    case 0x2A: {
        time_t t = time(NULL); struct tm tm; localtime_r(&t, &tm);
        CX = (uint16_t)(tm.tm_year + 1900); DH = (uint8_t)(tm.tm_mon + 1); DL = (uint8_t)tm.tm_mday;
        AL = (uint8_t)tm.tm_wday;
        break;
    }
    case 0x2C: {
        struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
        struct tm tm; localtime_r(&ts.tv_sec, &tm);
        CH = (uint8_t)tm.tm_hour; CL = (uint8_t)tm.tm_min; DH = (uint8_t)tm.tm_sec;
        DL = (uint8_t)(ts.tv_nsec / 10000000);
        break;
    }
    case 0x2F: seg_load(SEG_ES, cpu.ds); EBX = dta_addr - SEGBASE_DS; break;
    case 0x30: EAX = 0x0005; EBX = 0; ECX = 0; break;     /* DOS 5.0, no foreign extender signature */
    case 0x35: EBX = pm_vec[AL]; seg_load(SEG_ES, pm_vec_sel[AL]); break;
    case 0x37: DL = '/'; AL = 0; break;
    case 0x3B: CLR_CF(); break;
    case 0x3C:
    case 0x3D:
    case 0x5B: {
        guest_str(DS_EDX, name, sizeof name);
        host_path(name, path, sizeof path);
        int flags;
        if (fn == 0x3D) {
            int m = AL & 3;
            flags = m == 0 ? O_RDONLY : m == 1 ? O_WRONLY : O_RDWR;
        } else {
            flags = O_RDWR | O_CREAT | O_TRUNC | (fn == 0x5B ? O_EXCL : 0);
        }
        /* DOS opens no directories. A blank name (the tournament of a pilot who is in none) would be
           the game folder itself. */
        struct stat st;
        if (SELFTEST && selftest_open_fails()) { dos_error(2); break; }
        if (!name[0] || (!stat(path, &st) && S_ISDIR(st.st_mode))) {
            logmsg("open(%s) refused: not a file", name);
            dos_error(name[0] ? 5 : 2);
            break;
        }
        if (SELFTEST && flags != O_RDONLY) selftest_keep_file(path);
        int fd = open(path, flags, 0644);
        if (fd < 0 && fn == 0x3D) fd = virtual_file(name);
        if (log_dos || 1) logmsg("open(%s, %s) -> %d", name, fn == 0x3D ? "open" : "create", fd);
        if (fd < 0) { dos_error(errno == ENOENT ? 2 : 5); break; }
        int h = handle_new(fd);
        if (h < 0) { close(fd); dos_error(4); break; }
        EAX = (uint32_t)h; CLR_CF();
        break;
    }
    case 0x3E: {
        int fd = handle_fd(BX);
        if (BX < 5) { CLR_CF(); break; }
        if (fd < 0) { dos_error(6); break; }
        close(fd); handles[BX] = -1; CLR_CF();
        break;
    }
    case 0x3F: {
        if (BX == 0) { EAX = 0; CLR_CF(); break; }
        int fd = handle_fd(BX);
        if (fd < 0) { dos_error(6); break; }
        ssize_t r = read(fd, mem + DS_EDX, ECX);
        if (r < 0) { dos_error(5); break; }
        note_write(DS_EDX, (uint32_t)r);
        EAX = (uint32_t)r; CLR_CF();
        break;
    }
    case 0x40: {
        if (BX == 1 || BX == 2) {
            fwrite(mem + DS_EDX, 1, ECX, BX == 1 ? stdout : stderr);
            fflush(BX == 1 ? stdout : stderr);
            EAX = ECX; CLR_CF();
            break;
        }
        int fd = handle_fd(BX);
        if (fd < 0) { dos_error(6); break; }
        ssize_t r = ECX ? write(fd, mem + DS_EDX, ECX) : (ftruncate(fd, lseek(fd, 0, SEEK_CUR)), 0);
        if (r < 0) { dos_error(5); break; }
        EAX = (uint32_t)r; CLR_CF();
        break;
    }
    case 0x41: {
        guest_str(DS_EDX, name, sizeof name);
        host_path(name, path, sizeof path);
        if (SELFTEST) selftest_keep_file(path);
        if (unlink(path)) dos_error(2); else CLR_CF();
        break;
    }
    case 0x42: {
        int fd = handle_fd(BX);
        if (fd < 0) { dos_error(6); break; }
        off_t off = (off_t)(int32_t)(((uint32_t)CX << 16) | DX);
        off_t r = lseek(fd, off, AL == 0 ? SEEK_SET : AL == 1 ? SEEK_CUR : SEEK_END);
        if (r < 0) { dos_error(25); break; }
        AX = (uint16_t)r; DX = (uint16_t)(r >> 16); EAX = (uint32_t)r & 0xFFFF; CLR_CF();
        break;
    }
    case 0x43: {
        guest_str(DS_EDX, name, sizeof name);
        host_path(name, path, sizeof path);
        struct stat st;
        if (stat(path, &st)) { dos_error(2); break; }
        CX = S_ISDIR(st.st_mode) ? 0x10 : 0x20; CLR_CF();
        break;
    }
    case 0x44:
        if (AL == 0) { DX = BX < 3 ? 0x80D3 : 0x0002; CLR_CF(); }
        else if (AL == 8) { AX = 1; CLR_CF(); }
        else { DX = 0; CLR_CF(); }
        break;
    case 0x47: WR8(SEGBASE_DS + ESI, 0); CLR_CF(); break;
    case 0x48: {
        uint32_t size = (uint32_t)BX * 16;
        uint32_t a = (dosmem_next + 15) & ~15u;
        if (a + size > DOSMEM_END) { dos_error(8); BX = (uint16_t)((DOSMEM_END - a) / 16); break; }
        dosmem_next = a + size;
        AX = sel_alloc(a, size - 1); CLR_CF();
        break;
    }
    case 0x49: CLR_CF(); break;
    case 0x4A: CLR_CF(); break;
    case 0x4B: dos_error(2); break;
    case 0x4C: logmsg("program exit, code %d", AL); exit_code_last = AL; exit(AL);
    case 0x4D: AX = 0; break;
    case 0x4E: {
        guest_str(DS_EDX, name, sizeof name);
        char *slash = strrchr(name, '\\');
        if (!slash) slash = strrchr(name, '/');
        if (!slash && name[1] == ':') slash = name + 1;
        char dirpart[512] = "";
        if (slash) { snprintf(dirpart, sizeof dirpart, "%.*s", (int)(slash - name), name); }
        snprintf(find.pattern, sizeof find.pattern, "%s", slash ? slash + 1 : name);
        host_path(dirpart, find.dir, sizeof find.dir);
        if (find.d) closedir(find.d);
        find.d = opendir(find.dir);
        find.last[0] = 0;
        find.attrs = CX;
        if (find_next_entry()) CLR_CF(); else dos_error(18);
        break;
    }
    case 0x4F: if (find_next_entry()) CLR_CF(); else dos_error(18); break;
    case 0x56: {
        char n2[512], p2[1400];
        guest_str(DS_EDX, name, sizeof name);
        guest_str(SEGBASE_ES + EDI, n2, sizeof n2);
        host_path(name, path, sizeof path);
        host_path(n2, p2, sizeof p2);
        if (SELFTEST) selftest_keep_file(path), selftest_keep_file(p2);
        if (rename(path, p2)) dos_error(5); else CLR_CF();
        break;
    }
    case 0x57:
        if (AL == 0) { CX = 0; DX = 0x21; }
        CLR_CF();
        break;
    case 0x62: BX = SEL_PSP; break;
    case 0xFF:
        if (AL == 0x00 && DX == 0x78) { AL = 1; break; }   /* DOS/4G presence check */
        /* fallthrough */
    default:
        logmsg("unhandled int21 AX=%04x BX=%04x CX=%04x DX=%04x", AX, BX, CX, DX);
        SET_CF();
        break;
    }
}

/* ---- BIOS keyboard (int 16h) on the BDA ring buffer --------------------- */
static int kbuf_peek(uint16_t *key) {
    uint16_t head = RD16(BDA_BASE + 0x1A), tail = RD16(BDA_BASE + 0x1C);
    if (head == tail) return 0;
    *key = RD16(BDA_BASE + head);
    return 1;
}

static void kbuf_pop(void) {
    uint16_t head = RD16(BDA_BASE + 0x1A);
    head += 2;
    if (head >= RD16(BDA_BASE + 0x82)) head = RD16(BDA_BASE + 0x80);
    WR16(BDA_BASE + 0x1A, head);
}

static void int16(void) {
    uint16_t key;
    int typed = selftest_active && (AH & 0xEE) == 0 ? selftest_key(!(AH & 1), &key) : -1;
    if (typed >= 0) {
        if (AH & 1) cpu.zf = !typed;
        if (typed) AX = key;
        return;
    }
    switch (AH) {
    case 0x00:
    case 0x10:
        while (!kbuf_peek(&key)) { irq_check(); host_idle_wait(); }
        kbuf_pop();
        AX = key;
        break;
    case 0x01:
    case 0x11:
        irq_check();
        if (kbuf_peek(&key)) { AX = key; cpu.zf = 0; }
        else cpu.zf = 1;
        break;
    case 0x02:
    case 0x12:
        AL = RD8(BDA_BASE + 0x17);
        if (AH == 0x12) AH = RD8(BDA_BASE + 0x18);
        break;
    case 0x05: {
        uint16_t tail = RD16(BDA_BASE + 0x1C), nt = tail + 2;
        if (nt >= RD16(BDA_BASE + 0x82)) nt = RD16(BDA_BASE + 0x80);
        if (nt == RD16(BDA_BASE + 0x1A)) { AL = 1; break; }
        WR16(BDA_BASE + tail, CX); WR16(BDA_BASE + 0x1C, nt); AL = 0;
        break;
    }
    default:
        logmsg("unhandled int16 AH=%02x", AH);
    }
}

/* ---- video BIOS (int 10h) ------------------------------------------------ */
static void int10(void) {
    if (log_dos) logmsg("int10 AX=%04x BX=%04x", AX, BX);
    switch (AH) {
    case 0x00: vga_set_mode(AL & 0x7F); break;
    case 0x0F: AL = (uint8_t)vga_mode(); AH = 80; BH = 0; break;
    case 0x10:
        if (AL == 0x10) vga_palette_set(BX, DH, CH, CL);
        else if (AL == 0x12) {
            for (int i = 0; i < CX; i++) {
                uint32_t a = SEGBASE_ES + EDX + 3 * i;
                vga_palette_set(BX + i, RD8(a), RD8(a + 1), RD8(a + 2));
            }
        } else if (AL == 0x15) vga_palette_get(BL, &DH, &CH, &CL);
        else if (AL == 0x17) {
            for (int i = 0; i < CX; i++) {
                uint32_t a = SEGBASE_ES + EDX + 3 * i;
                uint8_t r, g, b;
                vga_palette_get(BX + i, &r, &g, &b);
                WR8(a, r); WR8(a + 1, g); WR8(a + 2, b);
            }
        }
        break;
    case 0x01: case 0x02: case 0x03: case 0x05: case 0x06: case 0x09: case 0x0B: case 0x0E: case 0x11: case 0x12:
        break;
    case 0x1A: AL = 0x1A; BL = 0x08; break;   /* VGA with colour display */
    default:
        logmsg("unhandled int10 AX=%04x", AX);
    }
}

/* ---- DPMI (int 31h) ------------------------------------------------------- */
static void int31(void) {
    if (log_dos) logmsg("int31 AX=%04x BX=%04x CX=%04x DX=%04x", AX, BX, CX, DX);
    CLR_CF();
    switch (AX) {
    case 0x0000: {
        uint16_t first = sel_alloc(0, 0xFFFFFFFF);
        for (int i = 1; i < CX; i++) sel_alloc(0, 0xFFFFFFFF);
        AX = first;
        break;
    }
    case 0x0001: sel_free(BX); break;
    case 0x0003: AX = 8; break;
    case 0x0006: {
        uint32_t b;
        if (!sel_base(BX, &b)) { SET_CF(); break; }
        CX = (uint16_t)(b >> 16); DX = (uint16_t)b;
        break;
    }
    case 0x0007: if (!sel_set_base(BX, ((uint32_t)CX << 16) | DX)) SET_CF(); break;
    case 0x0008: if (!sel_set_limit(BX, ((uint32_t)CX << 16) | DX)) SET_CF(); break;
    case 0x0009: break;
    case 0x000A: {
        uint32_t b;
        if (!sel_base(BX, &b)) { SET_CF(); break; }
        AX = sel_alloc(b, 0xFFFFFFFF);
        break;
    }
    case 0x0100: {
        uint32_t size = (uint32_t)BX * 16;
        uint32_t a = (dosmem_next + 15) & ~15u;
        if (a + size > DOSMEM_END) { SET_CF(); AX = 8; BX = (uint16_t)((DOSMEM_END - a) / 16); break; }
        dosmem_next = a + size;
        AX = (uint16_t)(a >> 4);
        DX = sel_alloc(a, size - 1);
        break;
    }
    case 0x0101: break;
    case 0x0200: CX = 0xF000; DX = (uint16_t)(BL * 4); break;
    case 0x0201: break;
    case 0x0202: case 0x0203: break;
    case 0x0204: CX = pm_vec_sel[BL]; EDX = pm_vec[BL]; break;
    case 0x0205: pm_vec[BL] = EDX; pm_vec_sel[BL] = CX;
        logmsg("dpmi set vector %02x -> %04x:%08x", BL, CX, EDX);
        break;
    case 0x0300: case 0x0301: case 0x0302: {
        /* Simulate real-mode interrupt: ES:EDI -> DPMI real-mode call structure. */
        uint32_t rm = SEGBASE_ES + EDI;
        if (AX == 0x0300 && BL == MASI_VECTOR) {
            masi_hle_call(RD8(MASI_BLOCK + 1));
            note_write(MASI_BLOCK, 0x200);
            break;
        }
        logmsg("dpmi %04x int=%02x  rmEAX=%08x EBX=%08x ECX=%08x EDX=%08x ES=%04x", AX, BL, RD32(rm + 0x1C),
               RD32(rm + 0x10), RD32(rm + 0x18), RD32(rm + 0x14), RD16(rm + 0x22));
        SET_CF();
        break;
    }
    case 0x0400: AX = 0x005A; BX = 0x0005; CL = 4; DX = 0x0870; break;
    case 0x0500: {
        uint32_t a = SEGBASE_ES + EDI;
        uint32_t free_bytes = HEAP_END - heap_next;
        WR32(a, free_bytes);
        note_write(a, 0x30);
        for (int i = 4; i < 0x30; i += 4) WR32(a + i, free_bytes / 4096);
        break;
    }
    case 0x0501: {
        uint32_t size = ((uint32_t)BX << 16) | CX;
        uint32_t a = heap_alloc(size);
        if (!a) { SET_CF(); AX = 0x8013; break; }
        BX = (uint16_t)(a >> 16); CX = (uint16_t)a;
        SI = (uint16_t)(a >> 16); DI = (uint16_t)a;
        break;
    }
    case 0x0502:
        if (!heap_free((uint32_t)SI << 16 | DI)) { SET_CF(); AX = 0x8023; }
        break;
    case 0x0503: {
        uint32_t size = ((uint32_t)BX << 16) | CX;
        uint32_t old = ((uint32_t)SI << 16) | DI;
        if (!heap_find(old)) { SET_CF(); AX = 0x8023; break; }
        uint32_t a = heap_resize(old, size);
        if (!a) { SET_CF(); AX = 0x8013; break; }
        BX = (uint16_t)(a >> 16); CX = (uint16_t)a;
        SI = BX; DI = CX;
        break;
    }
    case 0x0600: case 0x0601: case 0x0702: case 0x0703: break;
    case 0x0800: BX = (uint16_t)(((uint32_t)BX << 16 | CX) >> 16); break;   /* physical == linear */
    case 0x0900: AL = cpu.iflag; cpu.iflag = 0; break;
    case 0x0901: AL = cpu.iflag; cpu.iflag = 1; break;
    case 0x0902: AL = cpu.iflag; break;
    default:
        logmsg("unhandled int31 AX=%04x BX=%04x", AX, BX);
        SET_CF();
    }
}

/* ---- dispatch -------------------------------------------------------------- */
static void bios_timer_tick(void) {
    uint32_t t = RD32(BDA_BASE + 0x6C) + 1;
    if (t >= 0x1800B0) { t = 0; WR8(BDA_BASE + 0x70, 1); }
    WR32(BDA_BASE + 0x6C, t);
}

/* Default action of a hardware/software interrupt nobody hooked. */
static void note_service(int vec) {
    if (vec == 0x21) {
        if (AH == 0x3D || AH == 0x3C || AH == 0x5B || AH == 0x41)
            selftest_note("int21 file", AX, 0, mem + DS_EDX, (uint32_t)strnlen((char *)mem + DS_EDX, 512));
        else if (AH == 0x40) selftest_note("int21 write", BX, ECX, mem + DS_EDX, ECX);
        else if (AH == 0x3F) selftest_note("int21 read", BX, ECX, NULL, 0);
        else if (AH == 0x42) selftest_note("int21 seek", (uint32_t)AX << 16 | BX, (uint32_t)CX << 16 | DX, NULL, 0);
        else if (AH == 0x25) selftest_note("int21 set vector", AL, EDX, NULL, 0);
        else if (AH == 0x3E) selftest_note("int21 close", BX, 0, NULL, 0);
        else selftest_note("int21", AH, 0, NULL, 0);
    } else if (vec == 0x31) {
        selftest_note("int31", AX, AX == 0x0205 ? EDX : 0, NULL, 0);
    } else if (vec == 0x10) {
        selftest_note("int10", AX, 0, NULL, 0);
    } else {
        selftest_note("int", (uint32_t)vec, vec == 0x16 || vec == 0x1A ? AH : 0, NULL, 0);
    }
}

static void default_handler(int vec) {
    if (SELFTEST) note_service(vec);
    switch (vec) {
    case 0x08: bios_timer_tick(); raise_interrupt(0x1C); break;
    case 0x09: {
        extern void bios_kbd_irq(void);
        bios_kbd_irq();
        break;
    }
    case 0x10: int10(); break;
    case 0x16: int16(); break;
    case 0x1A:
        if (AH == 0) { uint32_t t = RD32(BDA_BASE + 0x6C);
                       if (SELFTEST) selftest_clock(&t);
                       CX = (uint16_t)(t >> 16); DX = (uint16_t)t;
                       AL = RD8(BDA_BASE + 0x70); WR8(BDA_BASE + 0x70, 0); }
        break;
    case 0x1C: case 0x23: case 0x24: break;
    case 0x21: int21(); break;
    case 0x31: int31(); break;
    case 0x33: AX = 0; BX = 0; break;              /* no mouse driver */
    case NET_VECTOR: net_driver_call(); break;
    default:
        if (vec >= 0x08 && vec <= 0x0F) break;
        if (vec >= 0x70 && vec <= 0x77) break;
        logmsg("unhandled int %02x AX=%04x", vec, AX);
        cpu.cf = 1;
    }
}

int host_vector_target(uint32_t t) {
    if (t < HOST_VEC_BASE || t >= HOST_VEC_BASE + 256 * 16) return 0;
    int vec = (t - HOST_VEC_BASE) / 16;
    /* Reached by a guest handler chaining to the previous handler: run it and emulate iretd. */
    default_handler(vec);
    cpu.ret = POP32();
    cpu.cs = (uint16_t)POP32();
    uint32_t f = POP32();
    uint32_t keep_cf = cpu.cf, keep_zf = cpu.zf;
    set_eflags(f);
    if (vec >= 0x20) { cpu.cf = keep_cf; cpu.zf = keep_zf; }
    return 1;
}

/* Software interrupt from guest code: the guest may have hooked the vector. */
/* Memory a service wrote, so a snapshot replay can reproduce it. */
static uint32_t int_wr[16][2];
static unsigned int_wr_n;
void note_write(uint32_t a, uint32_t n) {
    if (n && int_wr_n < 16) { int_wr[int_wr_n][0] = a; int_wr[int_wr_n][1] = n; int_wr_n++; }
}

void cpu_int(int n, uint32_t next) {
    (void)next;
    uint32_t h = pm_vec[n];
    if (h >= HOST_VEC_BASE && h < HOST_VEC_BASE + 256 * 16) {
        int_wr_n = 0;
#ifdef OMF_TRACE
        uint32_t pre[8] = {EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI};
#endif
        default_handler(n);
#ifdef OMF_TRACE
        if (snap_active()) snap_int_end(n, int_wr, int_wr_n, pre);
#endif
        return;
    }
    uint32_t saved_ret = cpu.ret;
    PUSH32(get_eflags());
    PUSH32(cpu.cs);
    PUSH32(IRQ_RET_MARK);
    cpu.iflag = 0;
    jump_indirect(h);
    if (cpu.ret != IRQ_RET_MARK) fatal("interrupt %02x handler returned to 0x%x", n, cpu.ret);
    cpu.ret = saved_ret;
}

/* Hardware interrupt: delivered between guest instructions (at IRQ_POLL points). */
void raise_interrupt(int vec) {
    uint32_t h = pm_vec[vec];
    if (h >= HOST_VEC_BASE && h < HOST_VEC_BASE + 256 * 16) { default_handler(vec); return; }
    struct cpu saved = cpu;   /* flags/registers are restored by the handler's iretd/pops */
    PUSH32(get_eflags());
    PUSH32(cpu.cs);
    PUSH32(IRQ_RET_MARK);
    cpu.iflag = 0;
    jump_indirect(h);
    if (cpu.ret != IRQ_RET_MARK) fatal("irq vector %02x handler returned to 0x%x", vec, cpu.ret);
    cpu.ret = saved.ret;
    if (ESP != saved.sp.d) fatal("irq vector %02x handler unbalanced stack", vec);
}

void dos_init(const char *dir, const char *cmdline) {
    snprintf(game_dir, sizeof game_dir, "%s", dir);
    for (int i = 0; i < MAX_HANDLES; i++) handles[i] = -1;
    for (int i = 0; i < 5; i++) handles[i] = i < 3 ? i : -1;
    for (int v = 0; v < 256; v++) { pm_vec[v] = HOST_VEC_BASE + v * 16; pm_vec_sel[v] = SEL_CODE; }

    /* BIOS data area */
    WR16(BDA_BASE + 0x1A, 0x1E); WR16(BDA_BASE + 0x1C, 0x1E);
    WR16(BDA_BASE + 0x80, 0x1E); WR16(BDA_BASE + 0x82, 0x3E);
    WR8(BDA_BASE + 0x49, 3); WR16(BDA_BASE + 0x4A, 80); WR8(BDA_BASE + 0x84, 24);
    WR16(BDA_BASE + 0x63, 0x3D4);
    time_t t = time(NULL); struct tm tm; localtime_r(&t, &tm);
    WR32(BDA_BASE + 0x6C, (uint32_t)((tm.tm_hour * 3600 + tm.tm_min * 60 + tm.tm_sec) * 18.2065));

    /* PSP */
    WR16(PSP_BASE, 0x20CD);
    WR16(PSP_BASE + 2, 0x9FFF);
    WR16(PSP_BASE + 0x2C, SEL_ENV);
    size_t n = strlen(cmdline);
    if (n > 126) n = 126;
    WR8(PSP_BASE + 0x80, (uint8_t)n);
    memcpy(mem + PSP_BASE + 0x81, cmdline, n);
    WR8(PSP_BASE + 0x81 + n, '\r');

    /* environment: variables, then the program path */
    const char *env[] = {"COMSPEC=C:\\COMMAND.COM", "PATH=C:\\", "DOS4G=QUIET", NULL};
    uint32_t a = ENV_BASE;
    for (int i = 0; env[i]; i++) { strcpy((char *)mem + a, env[i]); a += strlen(env[i]) + 1; }
    WR8(a++, 0);
    WR16(a, 1); a += 2;
    strcpy((char *)mem + a, "C:\\OMF\\MASTER.DAT");

    sel_define(SEL_CODE, 0, 0xFFFFFFFF);
    sel_define(SEL_DATA, 0, 0xFFFFFFFF);
    sel_define(SEL_PSP, PSP_BASE, 0xFF);
    sel_define(SEL_ENV, ENV_BASE, 0x7FF);
}
