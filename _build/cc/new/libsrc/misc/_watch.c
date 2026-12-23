// A loop has gone round four million times: the page looks at the clock.
__attribute__((import_module("js"), import_name("@tick"))) extern void js_tick(void);
void __tick(void) { js_tick(); }
