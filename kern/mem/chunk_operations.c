/*
 * chunk_operations.c
 *
 *  Created on: Oct 12, 2022
 *      Author: HP
 */

#include <kern/trap/fault_handler.h>
#include <kern/disk/pagefile_manager.h>
#include <kern/proc/user_environment.h>
#include "kheap.h"
#include "memory_manager.h"
#include <inc/queue.h>

//extern void inctst();

//
/*[1] RAM CHUNKS MANIPULATION */
//

//===============================
// 1) CUT-PASTE PAGES IN RAM:
//===============================
//This function should cut-paste the given number of pages from source_va to dest_va on the given page_directory
//	If the page table at any destination page in the range is not exist, it should create it
//	If ANY of the destination pages exists, deny the entire process and return -1. Otherwise, cut-paste the number of pages and return 0
//	ALL 12 permission bits of the destination should be TYPICAL to those of the source
//	The given addresses may be not aligned on 4 KB
int cut_paste_pages(uint32* page_directory, uint32 source_va, uint32 dest_va, uint32 num_of_pages)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("cut_paste_pages() is not implemented yet...!!");
}

//===============================
// 2) COPY-PASTE RANGE IN RAM:
//===============================
//This function should copy-paste the given size from source_va to dest_va on the given page_directory
//	Ranges DO NOT overlapped.
//	If ANY of the destination pages exists with READ ONLY permission, deny the entire process and return -1.
//	If the page table at any destination page in the range is not exist, it should create it
//	If ANY of the destination pages doesn't exist, create it with the following permissions then copy.
//	Otherwise, just copy!
//		1. WRITABLE permission
//		2. USER/SUPERVISOR permission must be SAME as the one of the source
//	The given range(s) may be not aligned on 4 KB
int copy_paste_chunk(uint32* page_directory, uint32 source_va, uint32 dest_va, uint32 size)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("copy_paste_chunk() is not implemented yet...!!");
}

//===============================
// 3) SHARE RANGE IN RAM:
//===============================
//This function should share the given size from source_va to dest_va on the given page_directory
//	Ranges DO NOT overlapped.
//	It should set the permissions of the second range by the given perms
//	If ANY of the destination pages exists, deny the entire process and return -1.
//	Otherwise, share the required range and return 0
//	During the share process:
//		1. If the page table at any destination page in the range is not exist, it should create it
//	The given range(s) may be not aligned on 4 KB
int share_chunk(uint32* page_directory, uint32 source_va,uint32 dest_va, uint32 size, uint32 perms)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("share_chunk() is not implemented yet...!!");
}

//===============================
// 4) ALLOCATE CHUNK IN RAM:
//===============================
//This function should allocate the given virtual range [<va>, <va> + <size>) in the given address space  <page_directory> with the given permissions <perms>.
//	If ANY of the destination pages exists, deny the entire process and return -1. Otherwise, allocate the required range and return 0
//	If the page table at any destination page in the range is not exist, it should create it
//	Allocation should be aligned on page boundary. However, the given range may be not aligned.
int allocate_chunk(uint32* page_directory, uint32 va, uint32 size, uint32 perms)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("allocate_chunk() is not implemented yet...!!");
}


//=====================================
// 5) CALCULATE FREE SPACE:
//=====================================
//It should count the number of free pages in the given range [va1, va2)
//(i.e. number of pages that are not mapped).
//Addresses may not be aligned on page boundaries
uint32 calculate_free_space(uint32* page_directory, uint32 sva, uint32 eva)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("calculate_free_space() is not implemented yet...!!");
}

//=====================================
// 6) CALCULATE ALLOCATED SPACE:
//=====================================
void calculate_allocated_space(uint32* page_directory, uint32 sva, uint32 eva, uint32 *num_tables, uint32 *num_pages)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("calculate_allocated_space() is not implemented yet...!!");
}

//=====================================
// 7) CALCULATE REQUIRED FRAMES IN RAM:
//=====================================
//This function should calculate the required number of pages for allocating and mapping the given range [start va, start va + size) (either for the pages themselves or for the page tables required for mapping)
//	Pages and/or page tables that are already exist in the range SHOULD NOT be counted.
//	The given range(s) may be not aligned on 4 KB
uint32 calculate_required_frames(uint32* page_directory, uint32 sva, uint32 size)
{
	//TODO: PRACTICE: fill this function.
	//Comment the following line
	panic("calculate_required_frames() is not implemented yet...!!");
}

//=================================================================================//
//===========================END RAM CHUNKS MANIPULATION ==========================//
//=================================================================================//



//======================================================
/// functions used for USER HEAP (malloc, free, ...)
//======================================================

//=====================================

//=====================================
/*2024*/
void* sys_sbrk(int numOfPages)
{
	panic("not implemented function");
}

//=====================================
// 1) ALLOCATE USER MEMORY:
//=====================================
void allocate_user_mem(struct Env* e, uint32 virtual_address, uint32 size)
{


	//TODO: [PROJECT'25.IM#2] USER HEAP - #2 allocate_user_mem
	//Your code is here
#if USE_KHEAP
	//m7tageen awl haga align size
		    uint32 bil_size=ROUNDUP(size,PAGE_SIZE);

		    //m7taggen bardo align va
		    uint32 bil_va=ROUNDDOWN(virtual_address,PAGE_SIZE);

			//3dd pages elly m7tagen n3mlha mark(bytes/page_size)
	       uint32 num_MarkedPages=bil_size/PAGE_SIZE;

	       //end va
			uint32 bil_End_va=bil_va+bil_size;

			for(uint32 n=0;n<num_MarkedPages;n++){

				uint32 bil_current_va=bil_va +n*PAGE_SIZE;
				 uint32 *nbl_page_table_ptr =NULL;
	              //n3rf kan mwgod table leh abl kda wala 3shan lw la n create wahed
				 uint32 Is_exist=get_page_table(e->env_page_directory,bil_current_va,&nbl_page_table_ptr);

	              // lw tl3 msh mogod
				 if(Is_exist==TABLE_NOT_EXIST){
					 create_page_table(e->env_page_directory,bil_current_va);
					 //update status of the page
					 Is_exist=get_page_table(e->env_page_directory,bil_current_va,&nbl_page_table_ptr);
				 }
				 // pits elly hn3ml leha set
				 uint32 nbl_set_bits=PERM_UHPAGE | PERM_USER | PERM_WRITEABLE;

				 pt_set_page_permissions(e->env_page_directory,bil_current_va,nbl_set_bits,0);

			}
#endif
	//Comment the following line
	//panic("allocate_user_mem() is not implemented yet...!!");
}

void free_user_mem(struct Env* e, uint32 virtual_address, uint32 size)
{
	//====================================//
	/*Remove this line before start coding*/
//		inctst();
//		return;
	//====================================//

	//TODO: [PROJECT'25.IM#2] USER HEAP - #4 free_user_mem
#if USE_KHEAP
	//Your code is here
	if (e == NULL)
		return;

	//n make sure 2n va  w size aligned
	uint32 nom_va = ROUNDDOWN(virtual_address, PAGE_SIZE);
	uint32 nom_size = ROUNDUP(size, PAGE_SIZE);
	//3dd pages elly m7tagen n3ml leha free
	uint32 nom_pages = nom_size / PAGE_SIZE;

	for (uint32 i = 0; i < nom_pages; i++)
	{
		uint32 cur = nom_va + i * PAGE_SIZE; //va l page
		uint32 perms = pt_get_page_permissions(e->env_page_directory, cur);
		if (perms & PERM_UHPAGE) {
			env_page_ws_invalidate(e, cur);
			pt_set_page_permissions(e->env_page_directory, cur, 0, PERM_UHPAGE);
		}
	}


	//nt2kd lw ws kant btshawer 3la freed page wala la
	if (e->page_last_WS_element != NULL) {
		int stillValid = 0;
		struct WorkingSetElement* check;
		LIST_FOREACH(check, &e->page_WS_list) {
			if (check == e->page_last_WS_element) {
				stillValid = 1; //kda hwa lsa valid f tmam
				break;
			}
		}
		if (!stillValid) {
			// lw kan byshawr 3la freed f reset bs
			e->page_last_WS_element = NULL;
		}
	}
#endif
	//Comment the following line
	//panic("free_user_mem() is not implemented yet...!!");
}
//=====================================
// 4) FREE USER MEMORY (BUFFERING):
//=====================================
void __free_user_mem_with_buffering(struct Env* e, uint32 virtual_address, uint32 size)
{
	// your code is here, remove the panic and write your code
	panic("__free_user_mem_with_buffering() is not implemented yet...!!");
}

//=====================================
// 3) MOVE USER MEMORY:
//=====================================
void move_user_mem(struct Env* e, uint32 src_virtual_address, uint32 dst_virtual_address, uint32 size)
{
	panic("move_user_mem() is not implemented yet...!!");
}

//=================================================================================//
//========================== END USER CHUNKS MANIPULATION =========================//
//=================================================================================//
