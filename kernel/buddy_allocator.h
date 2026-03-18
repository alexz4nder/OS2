//
// Created by aco on 30.12.25.
// HOMEWORK
#include "memlayout.h"

#ifndef PROJEKAT_BUDDY_ALLOCATOR_H
#define PROJEKAT_BUDDY_ALLOCATOR_H


#include "types.h"

#define nullptr (void*)0

typedef struct buddy_header{
	uint64 arr_index;
	struct buddy_header *next;
	struct buddy_header *prev;
} buddy_header;

typedef struct buddy_allocator{
	void *start;
	uint64 num_of_blocks;
	buddy_header* headers[32];
} buddy_allocator;

extern buddy_allocator budy;

void buddy_allocator_init(void *start,void *end);

void *alloc_budy(uint64 num_of_blocks);
void free_buddy(void *ptr,uint64 num_of_blocks);


void buddy_test();

#endif //PROJEKAT_BUDDY_ALLOCATOR_H