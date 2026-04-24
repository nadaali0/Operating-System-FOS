#include "kheap.h"

#include <inc/memlayout.h>
#include <inc/dynamic_allocator.h>
#include <kern/conc/sleeplock.h>
#include <kern/proc/user_environment.h>
#include <kern/mem/memory_manager.h>
#include "../conc/kspinlock.h"

#define FRAME_MAP_SIZE 200000
uint32 mnfr_to_va[FRAME_MAP_SIZE];// for kvirtual


//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//

//==============================================
// [1] INITIALIZE KERNEL HEAP:

//==============================================
//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #0 kheap_init [GIVEN]
//Remember to initialize locks (if any)
struct kspinlock kmnlock;
void kheap_init()
{
	init_kspinlock(&kmnlock, "kmnh");

	for (int i = 0; i < FRAME_MAP_SIZE; i++)// initialize(mafesh frame mtsgelo va)
	    {mnfr_to_va[i] = 0;}

	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		initialize_dynamic_allocator(KERNEL_HEAP_START, KERNEL_HEAP_START + DYN_ALLOC_MAX_SIZE);
		set_kheap_strategy(KHP_PLACE_CUSTOMFIT);
		kheapPageAllocStart = dynAllocEnd + PAGE_SIZE;
		kheapPageAllocBreak = kheapPageAllocStart;

	}
	//==================================================================================
	//==================================================================================
}

//==============================================
// [2] GET A PAGE FROM THE KERNEL FOR DA:
//==============================================
int get_page(void* va)
{
    uint32 mn_base = ROUNDDOWN((uint32)va, PAGE_SIZE);//3mlan rounddown 3shan page boundry
    int ret = alloc_page(ptr_page_directory, mn_base, PERM_WRITEABLE, 1);
    if (ret < 0)
        panic("get_page() in kern: failed to allocate page from the kernel");

    uint32 mn_pa = kheap_physical_address(mn_base);
    uint32 mnfr = mn_pa / PAGE_SIZE;//frame number bta3 aray(index)

    if (mnfr < FRAME_MAP_SIZE)
        mnfr_to_va[mnfr] = mn_base;

    return 0;
}


//==============================================
// [3] RETURN A PAGE FROM THE DA TO KERNEL:
//==============================================
void return_page(void* va)
{
    uint32 mn_base = ROUNDDOWN((uint32)va, PAGE_SIZE);
    uint32 mn_pa = kheap_physical_address(mn_base);
    uint32 mnfr = mn_pa / PAGE_SIZE;

    if (mnfr < FRAME_MAP_SIZE)
        mnfr_to_va[mnfr] = 0;//nms7

    unmap_frame(ptr_page_directory, mn_base);
}


//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//
//===================================
// [1] ALLOCATE SPACE IN KERNEL HEAP:
//===================================
void* kmalloc(unsigned int size)
{
#if USE_KHEAP
	//acquire_kspinlock(&kmnlock);
	if(size == 0){
		//release_kspinlock(&kmnlock);
		return NULL;
	}
	else if (size <= DYN_ALLOC_MAX_BLOCK_SIZE) {
		acquire_kspinlock(&kmnlock);
		void * mano=alloc_block(size);
		release_kspinlock(&kmnlock);
		return mano ;
		//release_kspinlock(&kmnlock);
	}
	else{
		acquire_kspinlock(&kmnlock);

		uint32 pageneed = ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE;
		uint32 rsize = pageneed * PAGE_SIZE;

		uint32 max_gap = 0;
		uint32 f_va = -1;
		uint32 crnt_count = 0;
		uint32 gap_strt = -1;

		for (uint32 vaa = kheapPageAllocStart; vaa < kheapPageAllocBreak; vaa += PAGE_SIZE)
		{
			uint32 *mnpt = NULL;
			struct FrameInfo *manoframe  = get_frame_info(ptr_page_directory, vaa, &mnpt);
			// check law el page f3lan free
			int is_free = 0;
			if (manoframe != NULL) {
				is_free = 0;
			} else {
				is_free = 1;
			}

			if (is_free) {
				crnt_count++;
				if (crnt_count == 1) {
					gap_strt = vaa;
				}
			} else {
				if (crnt_count == pageneed) {
					f_va = gap_strt;
					break;
				}
				crnt_count = 0;
			}
		}

		// check law exact fit mawgod fe el 25er
		if (f_va == -1 && crnt_count == pageneed) {
			f_va = gap_strt;
		}

		if (f_va != -1) {
			// allocate frames 3shan exact fit
			for (uint32 i = 0; i < pageneed; i++) {
				uint32 manova = f_va + (i * PAGE_SIZE);
				get_page((void*)manova);
				uint32 *mnpt = NULL;
				struct FrameInfo *manofr  = get_frame_info(ptr_page_directory, manova, &mnpt);
				manofr->mano_base_va = f_va;
				if (i == 0) {
					manofr->manoalc_size = pageneed;
				} else {
					manofr->manoalc_size = 0;
				}
			}
	         release_kspinlock(&kmnlock);

			return (void*) f_va;
		}

		// hndwar 3la wrst fit
		max_gap = 0;
		f_va = -1;
		crnt_count = 0;
		gap_strt = -1;

		for (uint32 vaa = kheapPageAllocStart; vaa < kheapPageAllocBreak; vaa += PAGE_SIZE)
		{
			uint32 *mnpt = NULL;
			struct FrameInfo *manoframe  = get_frame_info(ptr_page_directory, vaa, &mnpt);
			// check law page f3lan fadya
			int is_free = 0;
			if (manoframe != NULL) {
				is_free = 0;
			} else {
				is_free = 1;
			}

			if (is_free) {
				crnt_count++;
				if (crnt_count == 1) {
					gap_strt = vaa;
				}
			} else {
				if (crnt_count > pageneed) {
					if (max_gap < crnt_count) {
						f_va = gap_strt;
						max_gap = crnt_count;
					}
				}
				crnt_count = 0;
				//gap_strt=-1;
			}
		}

		//  hena Chk last gap 3nd worst fit
		if (crnt_count > pageneed) {
			if (max_gap < crnt_count) {
				f_va = gap_strt;
				max_gap = crnt_count;
			}
		}

		if (f_va != -1) {
			// allocate for worst
			for (uint32 i = 0; i < pageneed; i++) {
				uint32 manova = f_va + (i * PAGE_SIZE);
				get_page((void*)manova);
				uint32 *mnpt = NULL;
				struct FrameInfo *manofr  = get_frame_info(ptr_page_directory, manova, &mnpt);
				manofr->mano_base_va = f_va;
				if (i == 0) {
					manofr->manoalc_size = pageneed;
				} else {
					manofr->manoalc_size = 0;
				}
			}
	         release_kspinlock(&kmnlock);
			return (void*) f_va;
		}
           // nwasa3 el break
		if (rsize <= KERNEL_HEAP_MAX - kheapPageAllocBreak) {
			f_va = kheapPageAllocBreak;
			kheapPageAllocBreak += rsize;
			for (uint32 i = 0; i < pageneed; i++) {
				uint32 manova = f_va + (i * PAGE_SIZE);
				get_page((void*)manova);
				uint32 *mnpt = NULL;
				struct FrameInfo *manofr  = get_frame_info(ptr_page_directory, manova, &mnpt);
				manofr->mano_base_va = f_va;
				if (i == 0) {
					manofr->manoalc_size = pageneed;
				} else {
					manofr->manoalc_size = 0;
				}
			}
			release_kspinlock(&kmnlock);
			return (void*) f_va;
		}
		release_kspinlock(&kmnlock);
		return NULL;
	}
#else
    panic("invaliv");
#endif
}
//=================================
// [2] FREE SPACE FROM KERNEL HEAP:
//=================================
void kfree(void* virtual_address)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #2 kfree
	//Your code is here
	//Comment the following line
	//panic("kfree() is not implemented yet...!!");
	if(virtual_address == NULL ){
		return;
	}
	uint32 freeva = ROUNDDOWN((uint32)virtual_address,PAGE_SIZE);
	if(freeva >= dynAllocStart && freeva < dynAllocEnd){
		 acquire_kspinlock(&kmnlock);
		free_block( (void*) freeva);
		 release_kspinlock(&kmnlock);
		// dah hngrbha
		return;
	}
	else if ( freeva >= kheapPageAllocStart && freeva < kheapPageAllocBreak){
		acquire_kspinlock(&kmnlock);
		uint32 vadr= ROUNDDOWN(freeva,PAGE_SIZE);
		uint32 *manoptr = NULL;
		struct FrameInfo *manofree = get_frame_info(ptr_page_directory,vadr,&manoptr);
		if (manofree == NULL){
			panic("invalid virtual address");
		}
		uint32 alloc_start = manofree ->mano_base_va;
		uint32 alloc_pages = manofree ->manoalc_size;
		if (alloc_pages == 0 || alloc_start != vadr){
			panic ("kfree : not valid kmalloc allocation");
		}
		for(uint32 i = 0 ; i < alloc_pages ; i++){// loop el free
			uint32 curva = alloc_start + i*PAGE_SIZE;
			return_page((void*)curva);
		}
            //mergingg
	        uint32 merge_start = alloc_start ;
	        uint32 merge_pages = alloc_pages ;

	        // nshof ely 2ably
	        while(merge_start> kheapPageAllocStart){
	        	uint32 back = merge_start - PAGE_SIZE;
	        	uint32 *bpt = NULL;
	        	struct FrameInfo *bf = get_frame_info(ptr_page_directory,back, &bpt);
	        	if(bf == NULL){
	        		merge_start = merge_start - PAGE_SIZE;
	        		merge_pages++;
	        	}
	        	else{
	        		break;
	        	}

	        }

	        // nshof ely ba3dy
	        while(1){
	        	uint32 next = merge_start + merge_pages * PAGE_SIZE;
	        	if(next >= kheapPageAllocBreak){
	        		break;
	        	}
	        		uint32 *npt = NULL;
	        		struct FrameInfo *nf = get_frame_info(ptr_page_directory ,next , &npt);
	        		if(nf == NULL ){
	        			merge_pages ++ ;
	        		}
	        		else{
	        			break;
	        		}


	        }

              // nnazel el break
			while(kheapPageAllocBreak > kheapPageAllocStart){
				uint32 prev = kheapPageAllocBreak-PAGE_SIZE;
				uint32 *ppt= NULL;
				struct FrameInfo *fr = get_frame_info(ptr_page_directory ,prev, &ppt);
				int mano_isfree=0;
				if( fr != NULL){
					mano_isfree= 0;
					//kheapPageAllocBreak= kheapPageAllocBreak-PAGE_SIZE;
				}
				else{
					mano_isfree = 1;

				}
				if( mano_isfree){

					kheapPageAllocBreak= prev;
				}
				else
				{
					break;

			 }

			}
			release_kspinlock(&kmnlock);
			return;

	 }
#else
    panic("kfree");
#endif
}
//=================================
// [3] FIND VA OF GIVEN PA:
//=================================


// hena 3aiza tt3adel l o(1)
unsigned int kheap_virtual_address(unsigned int physical_address)
{
#if USE_KHEAP

    uint32 mnframe = physical_address / PAGE_SIZE;
    uint32 offset = physical_address & 0xFFF;

    if (mnframe >= FRAME_MAP_SIZE)
        return 0;

    uint32 base = mnfr_to_va[mnframe];
    if (base == 0)
        return 0;

    return base + offset;
#else
    panic("invaliv");
#endif
}

//=================================
// [4] FIND PA OF GIVEN VA:
//=================================
unsigned int kheap_physical_address(unsigned int virtual_address)
{
#if USE_KHEAP

    uint32 mano_pte = vpt[PPN(virtual_address)];

    if (!(mano_pte & PERM_PRESENT))//law msh mapped
        return 0;

    return (EXTRACT_ADDRESS(mano_pte) | PGOFF(virtual_address));//concatenate m3 offset
#else
    panic("invaliv");
#endif
}

//=================================================================================//
//============================== BONUS FUNCTION ===================================//
//=================================================================================//
// krealloc():

//	Attempts to resize the allocated space at "virtual_address" to "new_size" bytes,
//	possibly moving it in the heap.
//	If successful, returns the new virtual_address, in which case the old virtual_address must no longer be accessed.
//	On failure, returns a null pointer, and the old virtual_address remains valid.

//	A call with virtual_address = null is equivalent to kmalloc().
//	A call with new_size = zero is equivalent to kfree().

extern __inline__ uint32 get_block_size(void *va);

void *krealloc(void *virtual_address, uint32 new_size)
{
	//TODO: [PROJECT'25.BONUS#2] KERNEL REALLOC - krealloc
	//Your code is here
	//Comment the following line
	panic("krealloc() is not implemented yet...!!");
}
