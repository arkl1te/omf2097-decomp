#include <libopenmpt/libopenmpt.h>
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) {
    for (int i = 1; i < c; i++) {
        FILE *f = fopen(v[i], "rb"); fseek(f, 0, 2); long n = ftell(f); fseek(f, 0, 0);
        char *b = malloc(n); fread(b, 1, n, f); fclose(f);
        openmpt_module *m = openmpt_module_create_from_memory2(b, n, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        if (!m) { printf("%s: FAILED\n", v[i]); continue; }
        short buf[2 * 4800]; size_t got = openmpt_module_read_interleaved_stereo(m, 48000, 4800, buf);
        long e = 0; for (size_t k = 0; k < 2 * got; k++) e += abs(buf[k]);
        printf("%s: %s, %.1fs, type=%s, sample energy %ld\n", v[i], openmpt_module_get_metadata(m, "title"),
               openmpt_module_get_duration_seconds(m), openmpt_module_get_metadata(m, "type_long"), e);
    }
}
