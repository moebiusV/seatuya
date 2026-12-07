int main(int argc, char **argv) {
    int bad = 0;
    for (int a = 1; a < argc; a++) {
        FILE *f = fopen(argv[a], "rb"); if (!f) { bad++; continue; }
        fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
        char *buf = malloc(n + 17); if (fread(buf, 1, n, f) != (size_t)n) {} fclose(f); memset(buf + n, 0, 17);
        char err[512]; size_t l = 0, c = 0; yaml_t v = 0;
        tape_n = 0;
        if (!parse_text(buf, &v, err, sizeof err, &l, &c)) { printf("FAIL %s:%zu:%zu: %s\n", argv[a], l, c, err); bad++; }
        free(buf);
    }
    printf("%d of %d failed\n", bad, argc - 1);
    return bad != 0;
}
