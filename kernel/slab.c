//
// Created by aco on 07.01.26.
//


#include "slab.h"
#include "buddy_allocator.h"
#include "riscv.h"
#include "types.h"
#include "defs.h"
#define PGROUNDUP(sz)  (((sz)+PGSIZE-1) & ~(PGSIZE-1))
pagetable_t get_pte(struct proc *pr);

struct size_n_cache{
	void *start;
	void *free_buffers[18];
	void *free_buffer_start[18];
}size_n_cache;

kmem_cache_main_header header_cache;


void kmem_init(void *space, int block_num){
	header_cache.ctor=nullptr;
	header_cache.dtor=nullptr;
	header_cache.obj_size=sizeof (kmem_cache_main_header);
	header_cache.slab_header.next_free_slab=nullptr;
	header_cache.slab_header.used_objects=0;
	header_cache.slab_header.next_free_object=nullptr;
	strncpy("main header cache",header_cache.name,32);
	initlock(&header_cache.cachelock,header_cache.name);

	buddy_allocator_init(space,space+block_num*BLOCK_SIZE);

	//init size_n caches
	uint64 size_n_table[18]={
			[5] 16,
			[6] 16,
			[7] 16,
			[8] 16,
			[9] 16,
			[10] 64,
			[11] 16,
			[12] 16,
			[13] 16,
			[14] 16,
			[15] 16,
			[16] 16,
			[17] 16,
	};

	uint64 size_n_cahe_size=0;
	for (int i=17;i>=5;i--){
		size_n_cahe_size+= (1<<i)*size_n_table[i];
	}

	uint64 highest_1=1;
	for (int i = 0; i < 64; ++i) {
		if((1<<i) & size_n_cahe_size){
			highest_1 = 1<<i;
		}
	}
	//circle to closest power of 2
	if((~highest_1)&size_n_cahe_size){
		highest_1<<=1;
	}
	uint64 size_n_cache_num_of_blocks=highest_1>>12;
	size_n_cache.start= alloc_budy(size_n_cache_num_of_blocks);
	//printf("\nsize_n_cache_size:%lx\n"
	//	   "size_n_cache_blocks:%lx\n",size_n_cahe_size,size_n_cache_num_of_blocks);

	//size_n_cache array of pointers
	char *current=size_n_cache.start;
	for (int i=17;i>=5;i--){
		size_n_cache.free_buffers[i]=(void *)current;
		size_n_cache.free_buffer_start[i]=(void*)current;
		for (int j=0;j<size_n_table[i];j++){
			if(j==size_n_table[i]-1){
				*((void **)current)=nullptr;
				current+=1<<i;
				break;
			}
			*((void **)current)=(void*)(current+(1<<i));
			current+=1<<i;
		}
	}




	/*for (int i = 0; i < 32; ++i) {
		printf("headers %d:%p ",i,budy.headers[i]);
		if(budy.headers[i]!=nullptr){
			printf("arr_index = %lu",budy.headers[i]->arr_index);
		}
		printf("\n");
	}

	kmem_cache_t *test = kmem_cache_create("asdasd",7,nullptr,nullptr);
	for (int i = 0; i < 600; ++i) {
		kmem_cache_alloc(test);
	}
	kmem_cache_destroy(test);

	for (int i = 0; i < 32; ++i) {
		printf("headers %d:%p ",i,budy.headers[i]);
		if(budy.headers[i]!=nullptr){
			printf("arr_index = %lu",budy.headers[i]->arr_index);
		}
		printf("\n");
	}



	void *buffer_test[16];
	int sizen=6;
	for (int i = 0; i < size_n_table[sizen]; ++i) {
		buffer_test[i]= kmalloc(1<<sizen);
		printf("buffer[%d]:%p\n",i,buffer_test[i]);
	}
	void *ptr= kmalloc(1<<sizen);
	if(ptr!=nullptr){
		panic("\nbuffer allocation not working\n");
	}
	for (int i = 0; i < size_n_table[sizen]; ++i) {
		k_free(buffer_test[i]);
	}
	printf("\nfree buffers:%p\n",size_n_cache.free_buffers[sizen]);*/

}

kmem_cache_t *kmem_cache_create(const char *name, size_t size,
                                void (*ctor)(void *),
                                void (*dtor)(void *)){

	void *block = kmem_cache_alloc(&header_cache);
	kmem_cache_main_header *main_header = (kmem_cache_main_header*)block;
	if(size<sizeof(void*)){
		size=sizeof(void*);
	}
	main_header->obj_size=size;
	main_header->ctor=ctor;
	main_header->dtor=dtor;
	if(strlen(name)>31 ){
		return nullptr;
	}
	memmove((void*)main_header->name,(void*)name, strlen(name));

	/*main_header->slab_header.next_free_object= (void*)(main_header+1)  ;
	char *next_free=(char*) (main_header+1);
	while (next_free+size<((char *)block)+BLOCK_SIZE){
		*((void **)next_free)=(void*)(next_free+size);
		next_free+=size;
	}
	*((void **)next_free)=nullptr;
	main_header->slab_header.used_objects=0;*/

	main_header->slab_header.next_free_slab= alloc_budy(1);
	if(main_header->slab_header.next_free_slab==nullptr){

		kmem_cache_free(&header_cache, main_header);
		return nullptr;
	}
	main_header->num_of_slabs=1;
	main_header->slab_header.next_free_object=nullptr;

	kmem_cache_header *header = main_header->slab_header.next_free_slab;
	header->next_free_slab=nullptr;
	header->used_objects=0;
	header->next_free_object=(void*)(header+1);

	main_header->objects_per_slab=0;
	char *next_free=(char*) (header+1);
	while (next_free+size<((char *)header)+BLOCK_SIZE){
		*((void **)next_free)=(void*)(next_free+size);
		next_free+=size;
		main_header->objects_per_slab+=1;
	}
	*((void **)next_free)=nullptr;


	initlock(&main_header->cachelock,main_header->name);

	return (kmem_cache_t*)main_header;
}
uint64 kmem_cache_create_syscall(void){
	size_t size;
	argint(1,(int*)&size);
	char physname[32];
	argstr(0,physname,32);

	return (uint64)kmem_cache_create(physname,size,nullptr,nullptr);
}

void *kmem_cache_alloc(kmem_cache_t *cachep) {
	kmem_cache_main_header *main_header = (kmem_cache_main_header*)cachep;
	void *obj=nullptr;

	acquire(&main_header->cachelock);


	kmem_cache_header *header = &main_header->slab_header;
	while (header->next_free_object==nullptr && header->next_free_slab!=nullptr){
		header=header->next_free_slab;
	}
	if(header->next_free_object!=nullptr){
		obj= (void*)(header->next_free_object);
		header->next_free_object= *((void**)obj);
		if(main_header->ctor!=nullptr){
			main_header->ctor(obj);
		}
		main_header->num_of_obj+=1;
		header->used_objects+=1;
		release(&main_header->cachelock);
		return obj;

	}
	header->next_free_slab= alloc_budy(1);
	if(header->next_free_slab==nullptr){
		printf("ERRROR BUDDY DIDNT ALLOCATE BLOCK");
		release(&main_header->cachelock);
		return nullptr;
	}
	main_header->num_of_slabs+=1;
	header=header->next_free_slab;
	header->next_free_slab= nullptr;
	uint32 size = main_header->obj_size;
	obj= (void*)(header+1);
	header->next_free_object= (void*)(((char*)(header+1))+size);

	char *next_free= ((char*)(header+1)) +size;
	while (next_free+size<((char *)header)+BLOCK_SIZE){
		*((void **)next_free)=(void*)(next_free+size);
		next_free+=size;
	}
	*((void**)next_free)=nullptr;

	if(main_header->ctor!=nullptr){
		main_header->ctor(obj);
	}
	main_header->num_of_obj+=1;
	header->used_objects=1;
	release(&main_header->cachelock);
	return obj;
}

uint64 kmem_cache_alloc_syscall(void){
	kmem_cache_t *cachep;
	argaddr(0,(uint64*)&cachep);
	uint64 res =(uint64) kmem_cache_alloc(cachep);
	return res;
}

void kmem_cache_free(kmem_cache_t *cachep, void *objp) {
	acquire(&cachep->cachelock);
	kmem_cache_header *header;

	if( (((uint64)objp)& (~(uint64)0xfff)) == (uint64)cachep){
		header=&cachep->slab_header;
	}else{
		header=(void *)(((uint64)objp)& (~0xfff));
	}

	if(cachep->dtor!=nullptr){
		cachep->dtor(objp);
	}

	*((void**)objp)=header->next_free_object;
	header->next_free_object=objp;
	header->used_objects-=1;
	cachep->num_of_obj-=1;
	release(&cachep->cachelock);
}

uint64 kmem_cache_free_syscall(void){
	kmem_cache_t *cachep;
	argaddr(0,(uint64*)&cachep);
	void *objp;
	argaddr(1,(uint64*)&objp);

	kmem_cache_free(cachep, objp);
	return 0;
}


void kmem_cache_destroy(kmem_cache_t *cachep) {// Deallocate cache
	kmem_cache_header *current=cachep->slab_header.next_free_slab;
	if(current!=nullptr){
		kmem_cache_header *for_deleting=current;
		current=current->next_free_slab;
		free_buddy(for_deleting,1);
	}

	//free_buddy(cachep,1);
	kmem_cache_free(&header_cache, cachep);
}
uint64 kmem_cache_destroy_syscall(void){
	kmem_cache_t *cachep;
	argaddr(0,(uint64*)&cachep);
	kmem_cache_destroy(cachep);
	return 0;
}


void kmem_cache_info(kmem_cache_t *cachep){
	kmem_cache_main_header *main_header=(kmem_cache_main_header*)cachep;
	printf("\ncache name:%s\n"
		   "obj_size:%u\n"
		   "objects_per_slab:%u\n"
		   "num_of_slabs:%u\n"
		   "used_objects/allocated_objects  %u/%u\n"
		   "usage:%u%%\n"
		   "ctor:%p\n"
		   "dtor:%p\n",main_header->name,main_header->obj_size,main_header->objects_per_slab,
		   main_header->num_of_slabs,main_header->num_of_obj,main_header->objects_per_slab*main_header->num_of_slabs,
		   (100*main_header->num_of_obj)/(main_header->num_of_slabs*main_header->objects_per_slab),main_header->ctor,main_header->dtor);
	printf("next_free_slab:%p\n",main_header->slab_header.next_free_slab);
}
uint64 kmem_cache_info_syscall(void){
	kmem_cache_t *cache;
	argaddr(0,(uint64*)&cache);
	kmem_cache_info(cache);
	return 0;
}


void *kmalloc(size_t size){
	if(size< 1<<5 || size> 1<<17){
		panic("wrong size");
	}

	uint64 max_bit=0;
	for (int i =0;i<17;i++){
		if( (1<<i) & size){
			max_bit=i;
		}
	}
	if( (~(1<<max_bit)  & size) ){
		max_bit+=1;
	}

	if(size_n_cache.free_buffers[max_bit] == nullptr){
		return nullptr;
	}

	void *ret_val = size_n_cache.free_buffers[max_bit];
	size_n_cache.free_buffers[max_bit]=*((void **)ret_val);

	return ret_val;
}
void k_free(const void *objp){
	int index =5;
	for (int i = 17; i > 5; --i) {
		if(objp >= size_n_cache.free_buffer_start[i] && objp<size_n_cache.free_buffer_start[i-1]){
			index=i;
			break;
		}
	}

	*((void**)objp)=size_n_cache.free_buffers[index];
	size_n_cache.free_buffers[index]=(void*)objp;
}

uint64 kmalloc_syscall(void){
	int size;
	argint(0,&size);
	return (uint64)kmalloc((size_t)size);
}
uint64 k_free_syscall(void){
	void *objp;
	argaddr(0,(uint64*)&objp);
	k_free(objp);
	return 0;
}

extern char etext[];
uint64 kmem_map_to_userspace(void){
	struct proc *proc = myproc();
	pagetable_t pt = get_pte(proc);

	printf("\n[kmem]mapping kmem to userspace budy.start:%p  budy.num_of_blocks:%lu\n",budy.start,budy.num_of_blocks);
	//if(mappages(pt,(uint64)budy.start ,budy.num_of_blocks*BLOCK_SIZE,(uint64)budy.start,PTE_R|PTE_W|PTE_U|PTE_V)!=0){
	//	panic("COULDNT MAP MEMORY");
	//}
	if(mappages(pt,(uint64)BUDDYSTART,BUDDYEND - (uint64)BUDDYSTART,(uint64)BUDDYSTART,PTE_R|PTE_W|PTE_U|PTE_V)!=0){
		panic("COULDNT MAP MEMORY");
	}
	return 0;
}

uint64 kmem_unmap_from_userspace(void){
	struct proc *pr = myproc();
	pagetable_t pt = get_pte(pr);
	//uvmunmap(pt,BUDDYSTART,budy.num_of_blocks,0);
	uvmunmap(pt,(uint64)BUDDYSTART, PGROUNDUP(BUDDYEND-(uint64)BUDDYSTART)>>12,0  );

	return 0;
}


int kmem_cache_shrink(kmem_cache_t *cachep){
	acquire(&cachep->cachelock);
	kmem_cache_header *h = &cachep->slab_header;
	while (h!=nullptr ){
		if(h->next_free_slab!=nullptr) {
			if (h->next_free_slab->used_objects == 0) {
				void *to_delete = h->next_free_slab;
				h->next_free_slab = h->next_free_slab->next_free_slab;
				free_buddy(to_delete, 1);
				cachep->num_of_slabs -= 1;
			} else {
				h = h->next_free_slab;
			}
		} else{
			h=h->next_free_slab;
		}

	}
	release(&cachep->cachelock);
	return 0;
}

uint64 kmem_cache_shrink_syscall(void){
	uint64 cache;
	argaddr(0,&cache);
	return kmem_cache_shrink((kmem_cache_t*)cache);
}