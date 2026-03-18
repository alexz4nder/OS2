//
// Created by aco on 01.02.26.
//
#include "user.h"
#include "../kernel/types.h"



kmem_cache_t *kmem_cache_create_syscall(const char *name, size_t size);
kmem_cache_handle kmem_cache_create(const char *name, size_t size,
                                    void (*ctor)(void *),
                                    void (*dtor)(void *)){
	kmem_cache_handle handle;
	handle.dtor=dtor;
	handle.ctor=ctor;
	handle.cache=kmem_cache_create_syscall(name,size);
	return handle;
}

void *kmem_cache_alloc_syscall(kmem_cache_t *cachep); // Allocate one object from cache
void *kmem_cache_alloc(kmem_cache_handle cacheh){
	void *objp = kmem_cache_alloc_syscall(cacheh.cache);
	if (cacheh.ctor!= nullptr) {
		cacheh.ctor(objp);
	}

	return objp;
}

void kmem_cache_free_syscall(kmem_cache_t *cache,void *objp);
void kmem_cache_free(kmem_cache_handle cacheh,void *objp){
	if( cacheh.dtor!= nullptr ){
		cacheh.dtor(objp);
	}
	kmem_cache_free_syscall(cacheh.cache,objp);
}

void kmem_cache_destroy_syscall(kmem_cache_t *);
void kmem_cache_destroy(kmem_cache_handle cacheh){
	kmem_cache_destroy_syscall(cacheh.cache);
}

void kmem_cache_shrink_syscall(kmem_cache_t *);
void kmem_cache_shrink(kmem_cache_handle cacheh){
	kmem_cache_shrink_syscall(cacheh.cache);
}

void kmem_cache_info_syscall(kmem_cache_t *);
void kmem_cache_info(kmem_cache_handle cacheh){
	kmem_cache_info_syscall(cacheh.cache);
}