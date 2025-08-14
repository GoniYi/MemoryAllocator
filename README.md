```
 __  __       _ _
|  \/  | __ _| | | ___   ___
| |\/| |/ _` | | |/ _ \ / __|
| |  | | (_| | | | (_) | (__
|_|  |_|\__,_|_|_|\___/ \___|
```

Compaction:
In order to prevent my heap from turning into tiny blocks of memory, there are multiple areas where I check that if I am coalescing blocks or spliting them, I only do so when those blocks are at least the size of MINSBLOCKSIZE. 
This prevents us from having tiny unusable blocks of memory.
These checks happen in my malloc and relloc functionss. I think it would be possible to use a multiple of MINSBLOCKSIZE to achieve this as well, so we waste less space, but I think this may also cause issues in regards to allocating space. If we increase the amount of MINSBLOCKSIZE, then that means there are less opportunities to coalesce or split up blocks.
Additionally, for coalescing specifically, I have a helper function (resize) that specifically allows me to have a size of a block that is at least MINSBLOCKSIZE and a multiple of the ALIGMNET. This also helps preventing tiny blocks in the heap.

Realloc:
My realloc function followed this pipeline -> checking if the size and ptr are valid, checking if we can coalesce with adjacent blocks, then spliting free and allocated blocks.
Troughout implementing this design, used the ideas brought up in compaction for optimization. Most notably, I needed to check if adjacent blocks could be coalesced, and I needed to check if blocks that I wanted to split were atleast MINBLOCKSIZE. In doing so, I was able to optimize my code to preven tiny blocks of memory, and conscecutive free blocks of memory. Additionally, I was able to reuse blocks if the were the same size as what was needed. If existing blocks were large enough to use, I would simpy use those instead of having to use/split another block. I also had early exits in my fuction for base cases, so my program
could move on to other tasks. The reallocation itself occured when I called memmove to move my current blocks into another area of the heap.

Throughput:
Thorughput is the number of operations completed per second, and it depends on optimizations done in my code. This means that I have to limit the amount of unnecessary calls to mem_sbrk in my code. To get a good throughput score, I decided to have a minimum size that I would use on mem_sbrk to adjust my heap. I used ALLO_SIZE which is a large sized long that allows me to call mem_sbrk less frequently. This works since ALLO_SIZE gives me an area in the heap where my program can be used later on. Having ALLO_SIZE be its specific size allows me to not waste as much space in the heap either. Furthermore, whenever memory is reallocated, my program having an extra buffer from ALLO_SIZE allows my program to coalsece with adjacent blocks without having to call mem_sbrk too often. 

Optimization:
I mostly optimized whenever considering coalescing. In my realloc, I did not just check if there was free block of memory, I checked if the next block was also free so I could coalesce after I reallocated memory. This prevents me from creating non-merged adjacent free blocks. 

Bugs:
No noticable bugs.
