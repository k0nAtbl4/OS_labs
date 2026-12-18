#include <sys/mman.h>
#include <stdio.h>
#include <stdlib.h>

#define MEM_SIZE (1024*1024)




int main(){
    
    void *memory = mmap(NULL, MEM_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED){
        perror("error map memory");
        return EXIT_FAILURE;
    }
    
    unsigned char *ptr = memory;

    ptr[0] = 42;
    ptr[1] = 100;
    
    return 0;
}

