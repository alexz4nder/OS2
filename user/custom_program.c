#include "../kernel/types.h"
#include "../kernel/stat.h"
#include "user.h"

char *name ="userspace cache test";

int adasads = 123;

void a(void *ptr){
	static int i =123;
	*((int *)ptr)=adasads++;
}

void constructor(void* objp){
	*((int*)objp)=123;
}

void zz(){

}

void *ptr[512];
int main(){
	kmem_map_to_userspace();
	printf("\nname:%p\n",name);
	kmem_cache_handle cache = kmem_cache_create(name,8,
	                                        a, nullptr);
	printf("\nuser cache:%p\n",cache.cache);
	kmem_cache_info(cache);

	for (int i = 0; i < 512; ++i) {
		ptr[i]= kmem_cache_alloc(cache);
	}

	kmem_cache_info(cache);
	for (int i = 500; i < 512; ++i) {
		kmem_cache_free(cache,ptr[i]);
	}
	kmem_cache_info(cache);
	kmem_cache_shrink(cache);
	kmem_cache_info(cache);


	kmem_unmap_from_userspace();

	return 0;
}