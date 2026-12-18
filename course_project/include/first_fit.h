#include <stddef.h>

typedef struct BlockHeader
{
    size_t size;
    struct BlockHeader *next;   
} BlockHeader;


typedef struct FirstFitAllocator
{
    void *memory;
    size_t memory_size;
    BlockHeader *free_list;
} FirstFitAllocator;

FirstFitAllocator *first_fit_create(void *memory, size_t memory_size);

void *first_fit_alloc(FirstFitAllocator *allocator, size_t new_size);

void first_fit_free(FirstFitAllocator *allocator, void *ptr);