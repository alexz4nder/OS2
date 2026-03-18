//
// Created by aco on 07.01.26.
//

#ifndef PROJEKAT_SLAB_H
#define PROJEKAT_SLAB_H

#include "types.h"
#include "spinlock.h"
#define NO_NEXT_OBJECT (uint16)0xffffffff
typedef struct kmem_cache_header{
	struct kmem_cache_header *next_free_slab;
	uint64 used_objects;
	void* next_free_object;
}kmem_cache_header;

typedef struct kmem_cache_main_header{
	char name[32];
	uint32 obj_size;
	uint32 objects_per_slab;
	uint32 num_of_slabs;
	uint32 num_of_obj;
	struct spinlock cachelock;
	void (*ctor)(void *);
	void (*dtor)(void *);
	struct kmem_cache_header slab_header;
}kmem_cache_main_header;

typedef struct kmem_cache_main_header kmem_cache_t;
#define BLOCK_SIZE (4096)
typedef unsigned long size_t;
void kmem_init(void *space, int block_num);
uint64 kmem_map_to_userspace(void);
uint64 kmem_unmap_from_userspace(void);

kmem_cache_t *kmem_cache_create(const char *name, size_t size,
                                void (*ctor)(void *),
                                void (*dtor)(void *)); // Allocate cache
uint64 kmem_cache_create_syscall(void); // Allocate cache


int kmem_cache_shrink(kmem_cache_t *cachep); // Shrink cache
uint64 kmem_cache_shrink_syscall(void);
void *kmem_cache_alloc(kmem_cache_t *cachep); // Allocate one object from cache
void kmem_cache_free(kmem_cache_t *cachep, void *objp); // Deallocate one object from cache
uint64 kmem_cache_alloc_syscall(void);
uint64 kmem_cache_free_syscall(void);


void *kmalloc(size_t size); // Alloacate one small memory buffer
void k_free(const void *objp); // Deallocate one small memory buffer
uint64 kmalloc_syscall(void); // Alloacate one small memory buffer
uint64 k_free_syscall(void); // Deallocate one small memory buffer

void kmem_cache_destroy(kmem_cache_t *cachep); // Deallocate cache
uint64 kmem_cache_destroy_syscall(void);

void kmem_cache_info(kmem_cache_t *cachep); // Print cache info
uint64 kmem_cache_info_syscall(void);
int kmem_cache_error(kmem_cache_t *cachep); // Print error message

#endif //PROJEKAT_SLAB_H
