//
// Created by aco on 30.12.25.
//
//HOMEWORK
#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "buddy_allocator.h"
#include "types.h"

buddy_allocator budy;

void buddy_allocator_init(void *start,void *end){
	//check start and end are power of 2
	uint64 lenght = (uint64)(end-start);
	if(lenght<4096){
		//TODO error
	}
	int ones=0;
	while (lenght!=0){
		if(lenght&0b1){
			ones++;
		}
		if(ones>1){
			//TODO error
		}
		lenght=lenght>>1;
	}

	int num_of_blocks = (uint64)(end-start) >> 12;
	budy.num_of_blocks=num_of_blocks;

	for (int i = 0; i < 32; ++i) {
		budy.headers[i]=nullptr;
	}

	int largest_block_pos = -1;
	while (num_of_blocks!=0){
		largest_block_pos+=1;
		num_of_blocks=num_of_blocks>>1;
	}

	budy.headers[largest_block_pos] = start;
	budy.headers[largest_block_pos]->next = nullptr;
	budy.headers[largest_block_pos]->prev = nullptr;
	budy.headers[largest_block_pos]->arr_index=largest_block_pos;
	budy.start=start;
}

uint64 get_block_number(void* ptr,int arr_index){
	uint64 lenght=(uint64)(ptr-budy.start);
	if(lenght&0xfff){
		//TODO error
	}
	return lenght>>(12+arr_index);
}

void *alloc_budy(uint64 num_of_blocks){
	uint64 min_arr_index=0;
	while (num_of_blocks!=0){
		min_arr_index+=1;
		num_of_blocks>>=1;
	}
	min_arr_index-=1;
	//printf("\nminn_arr_index : %lu\n",min_arr_index);

	for (int i = min_arr_index; i < 32; ++i) {
		if(budy.headers[i]!=nullptr){
			//printf("i = %d\n",i);
			while (i>min_arr_index){
				//printf("loop:i = %d\n",i);
				buddy_header *block_to_split = budy.headers[i];
				block_to_split->arr_index-=1;
				budy.headers[i]=budy.headers[i]->next;
				if(budy.headers[i]!=nullptr) {
					budy.headers[i]->prev = (buddy_header *) nullptr;
				}
				budy.headers[i-1]=block_to_split;
				block_to_split->next= (buddy_header*)((uint64)block_to_split+(1<<(12+i-1)));
				//printf("block to split .next = %p",block_to_split->next);
				block_to_split->next->next=nullptr;
				block_to_split->next->prev=block_to_split;
				block_to_split->next->arr_index=block_to_split->arr_index;

				i-=1;
			}

			void *ret_val = budy.headers[min_arr_index];
			uint64 arr_index = budy.headers[min_arr_index]->arr_index;
			uint64* ptr = (uint64*)ret_val;
			*ptr=10;
			//ret_val = (void*)((uint64)ret_val | ((arr_index)<<59));
			//printf("asadas %lu\n",*((uint64*)ret_val));
			//printf("\nTAGGING POINTER original:%p arr_index:%lu tagged:%p\n",
				   //budy.headers[min_arr_index],arr_index,ret_val);


			budy.headers[min_arr_index]=budy.headers[min_arr_index]->next;
			if(budy.headers[min_arr_index]!=nullptr) {
				budy.headers[min_arr_index]->prev = nullptr;
			}
			//printf("\nBUDDY ALLOC\n");
			return ret_val;
		}
	}

	return nullptr;
}



void free_buddy(void *ptr,uint64 num_of_blocks){
	//uint64 arr_index =(((uint64)ptr) & (31ul<<59))>>59;
	uint64 arr_index =-1;
	while (num_of_blocks!=0){
		num_of_blocks/=2;
		arr_index+=1;
	}


	ptr=  (void*) (((uint64)ptr) & 0x07ffffffffffffff);
	//printf("buddy free arr_index = %lu  ptr = %p\n",arr_index,ptr);

	while(1) {
		if(budy.headers[arr_index]==nullptr){
			budy.headers[arr_index]=(buddy_header*)ptr;
			budy.headers[arr_index]->arr_index=arr_index;
			budy.headers[arr_index]->next=nullptr;
			budy.headers[arr_index]->prev=nullptr;
			return;
		}

		buddy_header *current = budy.headers[arr_index];
		while (current != nullptr) {
			uint64 current_bl_num = get_block_number((void *) current, arr_index);
			uint64 free_bl_num = get_block_number(ptr, arr_index);
			if ((current_bl_num + 1 == free_bl_num && current_bl_num % 2 == 0) ||
		        (free_bl_num + 1 == current_bl_num && free_bl_num % 2 == 0)) {
				if (current->next != nullptr) {
					current->next->prev = current->prev;
				}
				if (current->prev != nullptr) {
					current->prev->next = current->next;
				} else {
					budy.headers[arr_index] = current->next;
				}

				if ((void *) current < ptr) {
					ptr = (void *) current;
				}
				arr_index++;
				break;
			}

			current = current->next;
		}

		if(current==nullptr){
			budy.headers[arr_index]->prev=(buddy_header*)ptr;
			((buddy_header*)ptr)->next=budy.headers[arr_index];
			((buddy_header*)ptr)->prev=nullptr;
			((buddy_header*)ptr)->arr_index=arr_index;
			budy.headers[arr_index]=(buddy_header*)ptr;
			return;
		}

	}


}












void buddy_test(){
	printf("\nbuddy test\n");
	for (int i = 0; i < 32; ++i) {
		printf("headers %d:%p ",i,budy.headers[i]);
		if(budy.headers[i]!=nullptr){
			printf("arr_index = %lu",budy.headers[i]->arr_index);
		}
		printf("\n");
	}
	void* ptr1=alloc_budy(1);
	void* ptr2=alloc_budy(1);
	void* ptr3=alloc_budy(2);
	printf("\nptr3 = %p",ptr3);
	*((uint64*)ptr3)=123;
	printf("  *ptr3=%lu",*((uint64*)ptr3));
	free_buddy(alloc_budy(4),4);

	free_buddy(ptr1,1);
	free_buddy(ptr2,1);
	//free_buddy(ptr3);
	printf("\n");
	for (int i = 0; i < 32; ++i) {
		printf("headers %d:%p",i,budy.headers[i]);
		if(budy.headers[i]!=nullptr){
			printf("arr_index = %lu",budy.headers[i]->arr_index);
		}
		printf("\n");
	}
}