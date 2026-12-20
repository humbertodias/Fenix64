#include <stdlib.h>
#include <stdint.h>
#include <string.h>

/* Save initialized writable data after relocation. Zero-initialized storage
 * only needs clearing. Neither range includes libco or the libretro API. */
#ifdef __APPLE__
extern char data_begin[] __asm("section$start$__DATA$fxdata");
extern char data_end[] __asm("section$end$__DATA$fxdata");
extern char zero_begin[] __asm("section$start$__DATA$fxzero");
extern char zero_end[] __asm("section$end$__DATA$fxzero");
#else
extern char __start_fxdata[], __stop_fxdata[], __start_fxzero[], __stop_fxzero[];
#define data_begin __start_fxdata
#define data_end __stop_fxdata
#define zero_begin __start_fxzero
#define zero_end __stop_fxzero
#endif

/* FXI historically relies on process exit to reclaim game allocations. */
typedef struct block {
    struct block *prev, *next;
} block;
static block *head;
static void *initial;

int fenix_save_state(void)
{
    size_t size = data_end - data_begin;
    initial = malloc(size);
    if (!initial) return 0;
    memcpy(initial, data_begin, size);
    return 1;
}

void fenix_restore_state(void)
{
    while (head) {
        block *next = head->next;
        free(head);
        head = next;
    }
    memcpy(data_begin, initial, data_end - data_begin);
    memset(zero_begin, 0, zero_end - zero_begin);
    free(initial);
    initial = NULL;
}

void fx_free(void *ptr)
{
    block *b;
    if (!ptr) return;
    b = (block *)ptr - 1;
    if (b->next) b->next->prev = b->prev;
    if (b->prev) b->prev->next = b->next;
    else head = b->next;
    free(b);
}

void *fx_realloc(void *ptr, size_t size)
{
    block *b;
    if (size > SIZE_MAX - sizeof(block)) return NULL;
    if (ptr && !size) {
        fx_free(ptr);
        return NULL;
    }
    b = realloc(ptr ? (block *)ptr - 1 : NULL, sizeof(block) + size);
    if (!b) return NULL;
    if (!ptr) {
        b->prev = NULL;
        b->next = head;
    }
    if (b->next) b->next->prev = b;
    if (b->prev) b->prev->next = b;
    else head = b;
    return b + 1;
}

void *fx_malloc(size_t size) { return fx_realloc(NULL, size); }

void *fx_calloc(size_t count, size_t size)
{
    void *p;
    if (count && size > SIZE_MAX / count) return NULL;
    p = fx_malloc(count * size);
    return p ? memset(p, 0, count * size) : NULL;
}

char *fx_strdup(const char *s)
{
    size_t size = strlen(s) + 1;
    char *p = fx_malloc(size);
    return p ? memcpy(p, s, size) : NULL;
}
