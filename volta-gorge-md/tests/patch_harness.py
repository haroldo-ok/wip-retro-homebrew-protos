"""Adds audio capture and SDRAM peek/poke/until to this project's copy of the harness."""
import os
p = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'harness.c')
s = open(p).read()
a = 'static void cb_audio(int16_t l, int16_t r) { (void)l; (void)r; }'
b = 'static size_t cb_audio_batch(const int16_t *d, size_t f) { (void)d; return f; }'
assert a in s and b in s
s = s.replace(a, 'static FILE *af;\nstatic void cb_audio(int16_t l, int16_t r) { int16_t v[2] = {l, r}; if (af) fwrite(v, 2, 2, af); }')
s = s.replace(b, 'static size_t cb_audio_batch(const int16_t *d, size_t f) { if (af) fwrite(d, 4, f, af); return f; }')
r = '''        if (!strcmp(cmd, "run") && k >= 2) {'''
assert r in s
s = s.replace(r, r'''        if (!strcmp(cmd, "poke") || !strcmp(cmd, "peek") || !strcmp(cmd, "until")) {
            /* SDRAM, 32-bit: poke ADDR VAL / peek ADDR / until ADDR VAL MAXFRAMES (>=) */
            unsigned ad, m = 0; int v = 0; sscanf(line, "%*s %x %d %u", &ad, &v, &m);
            uint16_t *w = (uint16_t *)(*(char **)load_sym(h, "Pico32xMem") + (ad & 0x3FFFF));
            if (cmd[1] == 'o') { w[0] = (unsigned)v >> 16; w[1] = v; }
            else if (cmd[0] == 'p') printf("%08x = %d\n", ad, (int)((unsigned)w[0] << 16 | w[1]));
            else {
                unsigned i = 0;
                while ((int)((unsigned)w[0] << 16 | w[1]) < v && i < m) { retro_run(); i++; }
                printf("until %08x>=%d: %s after %u frames\n", ad, v, i < m ? "ok" : "TIMEOUT", i);
                if (i >= m) return 5;
            }
        } else if (!strcmp(cmd, "savewrite") || !strcmp(cmd, "saveload")) { /* battery RAM to / from a file */
            void *(*gm)(unsigned) = load_sym(h, "retro_get_memory_data"); size_t (*gs)(unsigned) = load_sym(h, "retro_get_memory_size");
            char q[1024]; snprintf(q, sizeof q, "%s/%s", outdir, arg); FILE *g = fopen(q, cmd[4] == 'w' ? "wb" : "rb"); size_t z = gs(0);
            if (!g || !z || !gm(0)) { fprintf(stderr, "no save memory (%zu)\n", z); return 6; }
            z = cmd[4] == 'w' ? fwrite(gm(0), 1, z, g) : fread(gm(0), 1, z, g); fclose(g); printf("%s %zu bytes\n", cmd, z);
        } else if (!strcmp(cmd, "prof") && k >= 2) { /* sample both SH-2 program counters once per frame */
            char *c = load_sym(h, "sh2s"); size_t st = 0x1C40; /* sizeof(SH2) in this core build */
            for (int i = 0; i < atoi(arg); i++) { retro_run(); printf("PC %08x %08x\n", *(uint32_t *)(c + 64), *(uint32_t *)(c + st + 64)); }
        } else if (!strcmp(cmd, "reset")) { void (*rs)(void) = load_sym(h, "retro_reset"); rs();
        } else if (!strcmp(cmd, "video") && k >= 2) { /* 60 fps lossless capture through ffmpeg; "video off" ends it */
            char q[1400]; if (vf) { pclose(vf); vf = NULL; }
            if (strcmp(arg, "off")) { snprintf(q, sizeof q, "ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 320x224 -r 60 -i - -c:v libx264rgb -qp 0 -preset ultrafast %s/%s.mkv", outdir, arg); vf = popen(q, "w"); }
        } else if (!strcmp(cmd, "audio") && k >= 2) {
            char q[1024]; if (af) fclose(af); snprintf(q, sizeof q, "%s/%s.raw", outdir, arg);
            af = strcmp(arg, "off") ? fopen(q, "wb") : NULL;
        } else if (!strcmp(cmd, "run") && k >= 2) {''')
s = s.replace('static void write_ppm(', 'static FILE *vf; static void (*core_run)(void);\nstatic void step(void) { core_run(); if (vf && have_frame) fwrite(rgb, 1, (size_t)fw * fh * 3, vf); }\n\nstatic void write_ppm(', 1)
s = s.replace('retro_run           = load_sym(h, "retro_run");', 'core_run            = load_sym(h, "retro_run"); retro_run = step;')
open(p, 'w').write(s)
