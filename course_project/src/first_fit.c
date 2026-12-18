#include "first_fit.h"
#include <stdint.h>

static size_t align_up(size_t size){ //размещение данных по адресам, кратным определённому числу байт (выравнивание)
    size_t alignment = 16;
    size_t result = ((size+alignment-1)/alignment)*alignment;
    return result;
}



FirstFitAllocator *first_fit_create(void *memory, size_t memory_size){
    
    size_t header_size = align_up(sizeof(BlockHeader));
    size_t alloc_size = align_up(sizeof(FirstFitAllocator));
    if(memory == NULL || alloc_size + header_size + _Alignof(max_align_t) > memory_size){
        return NULL;
    }

    FirstFitAllocator *allocator = memory;
    allocator->memory = memory;
    allocator->memory_size = memory_size;

    BlockHeader *first_block = (BlockHeader *)((unsigned char *)memory + alloc_size);
    first_block->size = memory_size - header_size - alloc_size;
    first_block->next=NULL;
    
    allocator->free_list = first_block;

    return allocator;
}

// указатель предыдущего хедера должен указывать на *current + new_size; это будет некст хедер после занятого блока. вернуть надо *ptr - конец current'a

void *first_fit_alloc(FirstFitAllocator *allocator, size_t new_size){
    if(allocator == NULL || new_size == 0 || allocator->free_list == NULL){
        return NULL;
    }

    size_t aligned_size = align_up(new_size);
    size_t header_size = align_up(sizeof(BlockHeader));
    size_t alignment = 16;

    if(new_size > SIZE_MAX - (alignment - 1)){
        return NULL;
    }
    BlockHeader *prev_block = NULL;
    BlockHeader *current_block = allocator->free_list;
    
    while(current_block != NULL){
        if(current_block->size >= aligned_size){

            if(current_block->size - aligned_size >= header_size + alignment){
            void *result = (unsigned char *)current_block + header_size;
            BlockHeader *new_block = (BlockHeader *)((unsigned char *)current_block + header_size + aligned_size);
            new_block->next=current_block->next;
            new_block->size=current_block->size-aligned_size-header_size;
            current_block->size=aligned_size;

            if(prev_block != NULL){
                prev_block->next = new_block;
            }else{
                allocator->free_list = new_block;
            }
            return result; 
            }else{
            void *result = (unsigned char *)current_block + header_size;
            if(prev_block!= NULL){
                prev_block->next=current_block->next;
            }else{
                allocator->free_list=current_block->next;
            }

            return result;
        }}else{
            prev_block = current_block;
            current_block = current_block->next;
        }
    }
    return NULL;
}

void first_fit_free(FirstFitAllocator *allocator, void *ptr){
    if(allocator == NULL || ptr == NULL){
        return NULL;
    }

    
}

// 32 64 128 256 