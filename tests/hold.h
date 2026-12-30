/* Test build only: slows the render thread in stages, fix off then on in each, and logs the order of
   events. C clock, E limiter exit, P update published, T taken by the renderer, R render work starts. */
static const int hold_ms[] = {11, 22, 0};
static volatile LONG stage, trace_n;
static struct { int64_t t; char c; } trace_buf[4096];
static void trace_add(char c) { LONG i = InterlockedIncrement(&trace_n) & 4095; trace_buf[i].t = qpc(); trace_buf[i].c = c; }
#define TRACE(c) trace_add(c)
static fn4 render_orig, publish_orig;
static uint64_t render_hook(void *a, void *b, void *c, void *d)
{
    static int64_t last;
    TRACE('R');
    while (qpc() - last < qpf * hold_ms[stage / 2 % 3] / 1000) Sleep(1);
    last = qpc();
    TRACE('r');
    return render_orig(a, b, c, d);
}
static uint64_t publish_hook(void *a, void *b, void *c, void *d) { uint64_t r = publish_orig(a, b, c, d); TRACE('P'); return r; }
static int hold_hooks(void)
{
    uint8_t *base = (uint8_t *)GetModuleHandleW(NULL);
    return MH_CreateHook(base + 0x142e050, (void *)render_hook, (void **)&render_orig) == MH_OK &&
           MH_CreateHook(base + 0x146a850, (void *)publish_hook, (void **)&publish_orig) == MH_OK;
}
static void hold_step(FILE *log)
{
    static int sec;
    static LONG looked;
    for (LONG end = trace_n - 30; looked < end; looked++) {
        if (trace_buf[looked & 4095].c != 'X' || looked < 30) continue;
        fprintf(log, "  gave up waiting:");
        for (LONG i = looked - 30; i < looked + 30; i++) fprintf(log, " %c%.1f", trace_buf[i & 4095].c, (trace_buf[i & 4095].t - trace_buf[looked & 4095].t) * 1000.0 / qpf);
        fputc('\n', log);
    }
    if (++sec % 8) return;
    LONG e = trace_n;
    fprintf(log, "  trace ms:");
    for (LONG i = e - 44; i < e - 4; i++) fprintf(log, " %c%.1f", trace_buf[i & 4095].c, (trace_buf[i & 4095].t - trace_buf[(e - 44) & 4095].t) * 1000.0 / qpf);
    fputc('\n', log);
    enabled = ++stage & 1;
}
