/*
 * fault_handler.c
 *
 *  Created on: Oct 12, 2022
 *      Author: HP
 */

#include "trap.h"
#include <kern/proc/user_environment.h>
#include <kern/cpu/sched.h>
#include <kern/cpu/cpu.h>
#include <kern/disk/pagefile_manager.h>
#include <kern/mem/memory_manager.h>
#include <kern/mem/kheap.h>

//2014 Test Free(): Set it to bypass the PAGE FAULT on an instruction with this length and continue executing the next one
// 0 means don't bypass the PAGE FAULT
uint8 bypassInstrLength = 0;

//===============================
// REPLACEMENT STRATEGIES
//===============================
//2020
void setPageReplacmentAlgorithmLRU(int LRU_TYPE) {
	assert(
			LRU_TYPE == PG_REP_LRU_TIME_APPROX || LRU_TYPE == PG_REP_LRU_LISTS_APPROX);
	_PageRepAlgoType = LRU_TYPE;
}
void setPageReplacmentAlgorithmCLOCK() {
	_PageRepAlgoType = PG_REP_CLOCK;
}
void setPageReplacmentAlgorithmFIFO() {
	_PageRepAlgoType = PG_REP_FIFO;
}
void setPageReplacmentAlgorithmModifiedCLOCK() {
	_PageRepAlgoType = PG_REP_MODIFIEDCLOCK;
}
/*2018*/void setPageReplacmentAlgorithmDynamicLocal() {
	_PageRepAlgoType = PG_REP_DYNAMIC_LOCAL;
}
/*2021*/void setPageReplacmentAlgorithmNchanceCLOCK(int PageWSMaxSweeps) {
	_PageRepAlgoType = PG_REP_NchanceCLOCK;
	page_WS_max_sweeps = PageWSMaxSweeps;
}
/*2024*/void setFASTNchanceCLOCK(bool fast) {
	FASTNchanceCLOCK = fast;
}
;
/*2025*/void setPageReplacmentAlgorithmOPTIMAL() {
	_PageRepAlgoType = PG_REP_OPTIMAL;
}
;

//2020
uint32 isPageReplacmentAlgorithmLRU(int LRU_TYPE) {
	return _PageRepAlgoType == LRU_TYPE ? 1 : 0;
}
uint32 isPageReplacmentAlgorithmCLOCK() {
	if (_PageRepAlgoType == PG_REP_CLOCK)
		return 1;
	return 0;
}
uint32 isPageReplacmentAlgorithmFIFO() {
	if (_PageRepAlgoType == PG_REP_FIFO)
		return 1;
	return 0;
}
uint32 isPageReplacmentAlgorithmModifiedCLOCK() {
	if (_PageRepAlgoType == PG_REP_MODIFIEDCLOCK)
		return 1;
	return 0;
}
/*2018*/uint32 isPageReplacmentAlgorithmDynamicLocal() {
	if (_PageRepAlgoType == PG_REP_DYNAMIC_LOCAL)
		return 1;
	return 0;
}
/*2021*/uint32 isPageReplacmentAlgorithmNchanceCLOCK() {
	if (_PageRepAlgoType == PG_REP_NchanceCLOCK)
		return 1;
	return 0;
}
/*2021*/uint32 isPageReplacmentAlgorithmOPTIMAL() {
	if (_PageRepAlgoType == PG_REP_OPTIMAL)
		return 1;
	return 0;
}

//===============================
// PAGE BUFFERING
//===============================
void enableModifiedBuffer(uint32 enableIt) {
	_EnableModifiedBuffer = enableIt;
}
uint8 isModifiedBufferEnabled() {
	return _EnableModifiedBuffer;
}

void enableBuffering(uint32 enableIt) {
	_EnableBuffering = enableIt;
}
uint8 isBufferingEnabled() {
	return _EnableBuffering;
}

void setModifiedBufferLength(uint32 length) {
	_ModifiedBufferLength = length;
}
uint32 getModifiedBufferLength() {
	return _ModifiedBufferLength;
}

//===============================
// FAULT HANDLERS
//===============================

//==================
// [0] INIT HANDLER:
//==================
void fault_handler_init() {
	//setPageReplacmentAlgorithmLRU(PG_REP_LRU_TIME_APPROX);
	//setPageReplacmentAlgorithmOPTIMAL();
	setPageReplacmentAlgorithmCLOCK();
	//setPageReplacmentAlgorithmModifiedCLOCK();
	enableBuffering(0);
	enableModifiedBuffer(0);
	setModifiedBufferLength(1000);
}
//==================
// [1] MAIN HANDLER:
//==================
/*2022*/
uint32 last_eip = 0;
uint32 before_last_eip = 0;
uint32 last_fault_va = 0;
uint32 before_last_fault_va = 0;
int8 num_repeated_fault = 0;
extern uint32 sys_calculate_free_frames();

struct Env* last_faulted_env = NULL;
void fault_handler(struct Trapframe *tf) {
	/******************************************************/
	// Read processor's CR2 register to find the faulting address
	uint32 fault_va = rcr2();
	//cprintf("************Faulted VA = %x************\n", fault_va);
	//	print_trapframe(tf);
	/******************************************************/

	//If same fault va for 3 times, then panic
	//UPDATE: 3 FAULTS MUST come from the same environment (or the kernel)
	struct Env* cur_env = get_cpu_proc();
	if (last_fault_va == fault_va && last_faulted_env == cur_env) {
		num_repeated_fault++;
		if (num_repeated_fault == 3) {
			print_trapframe(tf);
			panic(
					"Failed to handle fault! fault @ at va = %x from eip = %x causes va (%x) to be faulted for 3 successive times\n",
					before_last_fault_va, before_last_eip, fault_va);
		}
	} else {
		before_last_fault_va = last_fault_va;
		before_last_eip = last_eip;
		num_repeated_fault = 0;
	}
	last_eip = (uint32) tf->tf_eip;
	last_fault_va = fault_va;
	last_faulted_env = cur_env;
	/******************************************************/
	//2017: Check stack overflow for Kernel
	int userTrap = 0;
	if ((tf->tf_cs & 3) == 3) {
		userTrap = 1;
	}
	if (!userTrap) {
		struct cpu* c = mycpu();
		//cprintf("trap from KERNEL\n");
		if (cur_env
				&& fault_va
						>= (uint32) cur_env->kstack&& fault_va < (uint32)cur_env->kstack + PAGE_SIZE)
			panic("User Kernel Stack: overflow exception!");
		else if (fault_va
				>= (uint32) c->stack&& fault_va < (uint32)c->stack + PAGE_SIZE)
			panic("Sched Kernel Stack of CPU #%d: overflow exception!",
					c - CPUS);
#if USE_KHEAP
		if (fault_va >= KERNEL_HEAP_MAX)
			panic("Kernel: heap overflow exception!");
#endif
	}
	//2017: Check stack underflow for User
	else {
		//cprintf("trap from USER\n");
		if (fault_va >= USTACKTOP && fault_va < USER_TOP)
			panic("User: stack underflow exception!");
	}

	//get a pointer to the environment that caused the fault at runtime
	//cprintf("curenv = %x\n", curenv);
	struct Env* faulted_env = cur_env;
	if (faulted_env == NULL) {
		cprintf("\nFaulted VA = %x\n", fault_va);
		print_trapframe(tf);
		panic("faulted env == NULL!");
	}
	//check the faulted address, is it a table or not ?
	//If the directory entry of the faulted address is NOT PRESENT then
	if ((faulted_env->env_page_directory[PDX(fault_va)] & PERM_PRESENT)
			!= PERM_PRESENT) {
		faulted_env->tableFaultsCounter++;
		table_fault_handler(faulted_env, fault_va);
	} else {
		if (userTrap) {
            #if USE_KHEAP
			/*============================================================================================*/
			//TODO: [PROJECT'25.GM#3] FAULT HANDLER I - #2 Check for invalid pointers
			//(e.g. pointing to unmarked user heap page, kernel or wrong access rights),
			//your code is here
			/*============================================================================================*/
			fault_va = ROUNDDOWN(fault_va, PAGE_SIZE);
			//============================================================================================//
			//TODO: [PROJECT'25.GM#3] FAULT HANDLER I - #2 Check for invalid pointers
			//(e.g. pointing to unmarked user heap page, kernel or wrong access rights),
			//your code is here

			// 1) kernel access  illegal

			// 2) invalid heap access (not marked)
			if (fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX) {
				uint32 perms = pt_get_page_permissions(
						faulted_env->env_page_directory, fault_va);

				if (!(perms & PERM_UHPAGE)) {
					cprintf("heap");

					env_exit();
				}

			}
			if (fault_va >= USTACKTOP) {
				cprintf("kernel'/n'");
				env_exit();
			}
			// 3) write on read-only
			uint32 perms = pt_get_page_permissions(
					faulted_env->env_page_directory, fault_va);

			if ((perms & PERM_PRESENT) && !(perms & PERM_WRITEABLE)) {
				cprintf("read");

				env_exit();
			}
#else
	panic("panic");
#endif
		}

		/*2022: Check if fault due to Access Rights */
		int perms = pt_get_page_permissions(faulted_env->env_page_directory,
				fault_va);
		if (perms & PERM_PRESENT)
			panic("Page @va=%x is exist! page fault due to violation of ACCESS RIGHTS\n", fault_va);
		/*============================================================================================*/

		// we have normal page fault =============================================================
		faulted_env->pageFaultsCounter++;

//				cprintf("[%08s] user PAGE fault va %08x\n", faulted_env->prog_name, fault_va);
//				cprintf("\nPage working set BEFORE fault handler...\n");
//				env_page_ws_print(faulted_env);
		//int ffb = sys_calculate_free_frames();

		if (isBufferingEnabled()) {
			__page_fault_handler_with_buffering(faulted_env, fault_va);
		} else {
			page_fault_handler(faulted_env, fault_va);
		}

		//		cprintf("\nPage working set AFTER fault handler...\n");
		//		env_page_ws_print(faulted_env);
		//		int ffa = sys_calculate_free_frames();
		//		cprintf("fault handling @%x: difference in free frames (after - before = %d)\n", fault_va, ffa - ffb);
	}

	/*************************************************************/
	//Refresh the TLB cache
	tlbflush();
	/*************************************************************/
}

//=========================
// [2] TABLE FAULT HANDLER:
//=========================
void table_fault_handler(struct Env * curenv, uint32 fault_va) {
	//panic("table_fault_handler() is not implemented yet...!!");
	//Check if it's a stack page
	uint32* ptr_table;
#if USE_KHEAP
	{
		ptr_table = create_page_table(curenv->env_page_directory,
				(uint32) fault_va);
	}
#else
	{
		__static_cpt(curenv->env_page_directory, (uint32)fault_va, &ptr_table);
	}
#endif
}

//=========================
// [3] PAGE FAULT HANDLER:
//=========================
/* Calculate the number of page faults according th the OPTIMAL replacement strategy
 * Given:
 * 	1. Initial Working Set List (that the process started with)
 * 	2. Max Working Set Size
 * 	3. Page References List (contains the stream of referenced VAs till the process finished)
 *
 * 	IMPORTANT: This function SHOULD NOT change any of the given lists
 */
int get_optimal_num_faults(struct WS_List *initWorkingSet, int maxWSSize,
		struct PageRef_List *pageReferences) {
	//TODO: [PROJECT'25.IM#1] FAULT HANDLER II - #2 get_optimal_num_faults
	//Your code is here
	if (maxWSSize <= 0)
			return 0;

		int numRefs = 0; //ba7sb kam refrence fi el stream
		struct PageRefElement *r;
		LIST_FOREACH(r, pageReferences)
			numRefs++;

		if (numRefs == 0)
			return 0;

		static uint32 wsPages[6000];//arrays static llpages
		static uint8 wsValid[6000];//flag
		static uint32 refs[20000];//el refrence stream zat nafso

		if (maxWSSize > 6000)
			maxWSSize = 6000;
		if (numRefs > 20000)
			numRefs = 20000;
// copy llinitial ws fi el local arrays
		int i = 0;
		struct WorkingSetElement *w;
		LIST_FOREACH(w, initWorkingSet) {
			if (i >= maxWSSize)
				break;
			if (w->empty) {
				wsValid[i] = 0;
				wsPages[i] = 0;
			} else {
				wsValid[i] = 1;
				wsPages[i] = w->virtual_address;
			}
			i++;
		}
		//el amakn el fadya h3mlha invalid
		for (; i < maxWSSize; i++) {
			wsValid[i] = 0;
			wsPages[i] = 0;
		}
// an2el el reference fi array
		i = 0;
		LIST_FOREACH(r, pageReferences) {
			if (i >= numRefs)
				break;
			refs[i++] = r->virtual_address;
		}
		numRefs = i;

		int faults = 0;
// hashof lw el page mawgoda fel ws
		for (int t = 0; t < numRefs; t++) {
			uint32 va = refs[t];
			int hit = -1;

			for (i = 0; i < maxWSSize; i++) {
				if (wsValid[i] && wsPages[i] == va) {
					hit = i;
					break;
				}
			}
			// hit yb2a no fault
			if (hit != -1)
				continue;
// miss yb2a fault
			faults++;
//adwr 3la slot fadi
			int freeIdx = -1;
			for (i = 0; i < maxWSSize; i++) {
				if (!wsValid[i]) {
					freeIdx = i;
					break;
				}
			}

			if (freeIdx != -1) {
				wsValid[freeIdx] = 1;
				wsPages[freeIdx] = va;
				continue;
			}
// ws full fa ha5tar victim bl optimal
			int victim = -1;
			int farDist = -1;

			for (i = 0; i < maxWSSize; i++) {
				int d = 0, f = 0;
				//habos 2odam ashof el page hayt3mlha refrence emta tani
				for (int k = t + 1; k < numRefs; k++) {
					if (refs[k] == wsPages[i]) {
						d = k - t;
						f = 1;
						break;
					}
				}
				// lw msh hyt3mlha refrence tani fa di a7sn victim
				if (!f)
					d = numRefs + 1;
				if (d > farDist) {
					farDist = d;
					victim = i;
				}
			}
//h3ml replace ll victim bl page el gedida
			wsPages[victim] = va;
			wsValid[victim] = 1;
		}

		return faults;
	//Comment the following line
	//panic("get_optimal_num_faults() is not implemented yet...!!");
}

void page_fault_handler(struct Env * faulted_env, uint32 fault_va) {
#if USE_KHEAP
	if (isPageReplacmentAlgorithmOPTIMAL()) {
		//TODO: [PROJECT'25.IM#1] FAULT HANDLER II - #1 Optimal Reference Stream
		//Your code is here
		//msh ba8yr el initial ws
		static struct Env *opt_env = NULL;
				static uint32 opt_pages[6000];
				static uint8 opt_valid[6000];
				static int opt_size = 0;
				static int opt_max = 0;

				fault_va = ROUNDDOWN(fault_va, PAGE_SIZE);
				//lw awl mara el env hay3ml optimal, fa h3ml reset
				if (opt_env != faulted_env) {
				    opt_env = faulted_env;

				    opt_max = faulted_env->page_WS_max_size;
				    if (opt_max > 6000)
				        opt_max = 6000;

				    opt_size = 0;
				    for (int i = 0; i < opt_max; i++)
				        opt_valid[i] = 0;
// ha3ml llprepaged pages invalid 34an kol wa7d te3ml fault awl mara
				    if (faulted_env->prepagedVAs != NULL && faulted_env->numOfPrepagedVAs > 0) {
				        for (uint32 i = 0; i < faulted_env->numOfPrepagedVAs; i++) {
				            uint32 va = faulted_env->prepagedVAs[i];
				            pt_set_page_permissions(faulted_env->env_page_directory,
				                    va, 0, PERM_PRESENT);
				        }
				    }
//empty el refrence stream el adeem lw mwgod
				    struct PageRefElement *x;
				    while ((x = LIST_FIRST(&(faulted_env->referenceStreamList))) != NULL) {
				        LIST_REMOVE(&(faulted_env->referenceStreamList), x);
				        kfree(x);
				    }
				}
//bt2kd en el page mapped
				uint32 *pt = NULL;
				struct FrameInfo *fr =
						get_frame_info(faulted_env->env_page_directory, fault_va, &pt);
				if (fr == NULL) {
					struct FrameInfo *nf = NULL;
					if (allocate_frame(&nf) != 0)
						env_exit();
					map_frame(faulted_env->env_page_directory, nf, fault_va,
							PERM_PRESENT | PERM_USER | PERM_WRITEABLE);
					int ret = pf_read_env_page(faulted_env, (void *) fault_va);
					if (ret == E_PAGE_NOT_EXIST_IN_PF) {
						if (!((fault_va >= USTACKBOTTOM && fault_va < USTACKTOP)
								|| (fault_va >= USER_HEAP_START
										&& fault_va < USER_HEAP_MAX)))
							env_exit();
					}
				} else {
					pt_set_page_permissions(faulted_env->env_page_directory, fault_va,
							PERM_PRESENT | PERM_USER | PERM_WRITEABLE, 0);
				}

				int found = 0;
				for (int i = 0; i < opt_size; i++) {
					if (opt_valid[i] && opt_pages[i] == fault_va) {
						found = 1;
						break;
					}
				}

				if (!found) {
				            if (opt_size == opt_max) {
				                for (int j = 0; j < opt_size; j++) {
				                    if (opt_valid[j]) {
				                        pt_set_page_permissions(faulted_env->env_page_directory,
				                                opt_pages[j], 0, PERM_PRESENT);
				                        opt_valid[j] = 0;
				                    }
				                }
				                opt_size = 0;
				            }
				            if (opt_size < opt_max) {
				                opt_pages[opt_size] = fault_va;
				                opt_valid[opt_size] = 1;
				                opt_size++;
				            }
				        }

				struct PageRefElement *r =
						(struct PageRefElement *) kmalloc(sizeof(struct PageRefElement));
				r->virtual_address = fault_va;
				LIST_INSERT_TAIL(&(faulted_env->referenceStreamList), r);
// kda 5alas el fault ethandel fi el optimal
				return;
		//Comment the following line
		//panic("page_fault_handler().REPLACEMENT is not implemented yet...!!");
	}

	else {
		struct WorkingSetElement *victimWSElement = NULL;
		uint32 wsSize = LIST_SIZE(&(faulted_env->page_WS_list));
		if (wsSize < (faulted_env->page_WS_max_size))

		{
			fault_va = ROUNDDOWN(fault_va, PAGE_SIZE);
			//cprintf("###########################start of the placement##############################");
			//TODO: [PROJECT'25.GM#3] FAULT HANDLER I - #3 placement
			//Your code is here
			//Comment the following line

			//	panic("page_fault_handler().PLACEMENT is not implemented yet...!!");

			//awl haga bnehgez frame w ne3mloh map by alloc_page w nshof lw fe memory fadya wla la

			uint32 perms = PERM_PRESENT | PERM_USER | PERM_WRITEABLE;

			struct FrameInfo *frame = NULL;
			if (allocate_frame(&frame) != 0)
				panic("not allocated");
			//env_exit();

			map_frame(faulted_env->env_page_directory, frame, fault_va, perms);

			int ret = pf_read_env_page(faulted_env, (void*) fault_va);

			if (ret == E_PAGE_NOT_EXIST_IN_PF) {
				if (!((fault_va >= USTACKBOTTOM && fault_va < USTACKTOP)
						|| (fault_va >= USER_HEAP_START
								&& fault_va < USER_HEAP_MAX))) {
					env_exit();
				}
			}

			struct WorkingSetElement *w = env_page_ws_list_create_element(
					faulted_env, fault_va);
			//men awl hena
		if (faulted_env->page_last_WS_element != NULL) {
			LIST_INSERT_BEFORE(&(faulted_env->page_WS_list),
					faulted_env->page_last_WS_element, w);
			} else {
				LIST_INSERT_TAIL(&(faulted_env->page_WS_list), w);
		           }

			uint32 wsSize = LIST_SIZE(&(faulted_env->page_WS_list));
			if (wsSize
					== faulted_env->page_WS_max_size&& faulted_env->page_last_WS_element == NULL) {
				faulted_env->page_last_WS_element = LIST_FIRST(
						&(faulted_env->page_WS_list));
			}
//			 else {
//				faulted_env->page_last_WS_element = NULL;
//
//			}

		} else {
			if (isPageReplacmentAlgorithmCLOCK()) {
				//TODO: [PROJECT'25.IM#1] FAULT HANDLER II - #3 Clock Replacement
				//Your code is here
				fault_va = ROUNDDOWN(fault_va, PAGE_SIZE);

					struct WorkingSetElement *hand = faulted_env->page_last_WS_element;
					if (hand == NULL)
						hand = LIST_FIRST(&(faulted_env->page_WS_list));
					if (hand == NULL)
						panic("CLOCK: empty WS while full");

					struct WorkingSetElement *victim = NULL;
//loop 3la el ws l7ad ma 23rf anhy page
					while (1) {
						uint32 perms = pt_get_page_permissions(faulted_env->env_page_directory,
								hand->virtual_address);
						if ((perms & PERM_USED) == 0) {
							victim = hand;
							break;
						} else {
							pt_set_page_permissions(faulted_env->env_page_directory,
									hand->virtual_address, 0, PERM_USED);
							hand = LIST_NEXT(hand);
							if (hand == NULL)
								hand = LIST_FIRST(&(faulted_env->page_WS_list));
						}
					}

					if (victim == NULL)
						panic("CLOCK: no victim");

					uint32 victim_va = victim->virtual_address;
					//el next pointer b3d el victim 34an a7dd page last ws elems
					struct WorkingSetElement *next = LIST_NEXT(victim);
					if (next == NULL)
						next = LIST_FIRST(&(faulted_env->page_WS_list));

					uint32 *ptr_page_table = NULL;
					int perms = pt_get_page_permissions(faulted_env->env_page_directory,
							victim_va);
					int dirty = (perms & PERM_MODIFIED) ? 1 : 0;
// bageb frame el victim
					struct FrameInfo *victim_frame = get_frame_info(
							faulted_env->env_page_directory, victim_va, &ptr_page_table);
					if (victim_frame == NULL)
						panic("CLOCK: victim frame not found");

					if (dirty) {
						int ret = pf_update_env_page(faulted_env, victim_va, victim_frame);
						if (ret != 0)
							panic("CLOCK: pf_update_env_page failed");
						pt_set_page_permissions(faulted_env->env_page_directory, victim_va, 0,
								PERM_MODIFIED);
					}

					env_page_ws_invalidate(faulted_env, victim_va);
// allocate frame llpage el gedida
					struct FrameInfo *newFrame = NULL;
					if (allocate_frame(&newFrame) != 0)
						panic("CLOCK: allocate_frame failed");

					map_frame(faulted_env->env_page_directory, newFrame, fault_va,
							PERM_PRESENT | PERM_WRITEABLE | PERM_USER);

					int ret = pf_read_env_page(faulted_env, (void *) fault_va);
					if (ret == E_PAGE_NOT_EXIST_IN_PF) {
						if (!((fault_va >= USTACKBOTTOM && fault_va < USTACKTOP)
								|| (fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX)))
							env_exit();
					}
// create ws elem gedid llpage eli ma3molha map
					struct WorkingSetElement *newElem =
							env_page_ws_list_create_element(faulted_env, fault_va);
//ha7ot el elem el gedid abl el next 34an a7afz 3la el order
					if (next != NULL)
						LIST_INSERT_BEFORE(&(faulted_env->page_WS_list), next, newElem);
					else
						LIST_INSERT_TAIL(&(faulted_env->page_WS_list), newElem);

					faulted_env->page_last_WS_element = next;
				//Comment the following line
				//panic(	"page_fault_handler().REPLACEMENT is not implemented yet...!!");
			} else if (isPageReplacmentAlgorithmLRU(PG_REP_LRU_TIME_APPROX)) {
				//TODO: [PROJECT'25.IM#6] FAULT HANDLER II - #2 LRU Aging Replacement
				//Your code is here
				//Comment the following line
				//panic("page_fault_handler().REPLACEMENT is not implemented yet...!!");

				struct WorkingSetElement* workingSetElement = NULL;
				unsigned int maxTimeStamp = 0xFFFFFFFF;
				struct WorkingSetElement* Vic = NULL;
//				struct Env* faulted_env = get_cpu_proc();
//				fault_va = ROUNDDOWN(fault_va, PAGE_SIZE);
				//env_page_ws_print(faulted_env);

				LIST_FOREACH(workingSetElement, &(faulted_env->page_WS_list))
				{
					if (workingSetElement->empty)
						continue;

					if (workingSetElement->time_stamp < maxTimeStamp) {
						maxTimeStamp = workingSetElement->time_stamp;
						Vic = workingSetElement;

					}
				}
//				if (Vic == NULL)
//			panic("No victim found!");

				//cprintf("victim =%x\n",Vic->virtual_address);

				int perms = pt_get_page_permissions(
						faulted_env->env_page_directory, Vic->virtual_address);
				//cprintf("perms =%x", perms);

				int dirty = (perms & PERM_MODIFIED) ? 1 : 0;

				uint32 *ptr_page_table = NULL;
				struct FrameInfo* enfVic = get_frame_info(
						faulted_env->env_page_directory, Vic->virtual_address,
						&ptr_page_table);

				if (enfVic == 0)
					panic("Victim frame not found!");

				if (dirty) {
					int ret = pf_update_env_page(faulted_env,
							(uint32) Vic->virtual_address, enfVic);
					if (ret != 0)
						panic("Disk write failed");

//lw etktb 3la el disk 5las hn5ly el perm_modified b 1
					//********************??????
					pt_set_page_permissions(faulted_env->env_page_directory,
							Vic->virtual_address, 0,
							PERM_MODIFIED);
				}

				env_page_ws_invalidate(faulted_env, Vic->virtual_address);

/////////////////////
				struct FrameInfo* newFrame = NULL;
				if (allocate_frame(&newFrame) != 0)
					panic("Cannot allocate frame!");

				map_frame(faulted_env->env_page_directory, newFrame, fault_va,
				PERM_PRESENT | PERM_WRITEABLE | PERM_USER);

//read from disk
				int ret = pf_read_env_page(faulted_env, (void*) fault_va);

				if (ret == E_PAGE_NOT_EXIST_IN_PF) {

					if (!((fault_va >= USTACKBOTTOM && fault_va < USTACKTOP)
							|| (fault_va >= USER_HEAP_START
									&& fault_va < USER_HEAP_MAX))) {
						panic("Page not in page file and not allowed new page");
					}

				}

				struct WorkingSetElement* fElement =
						env_page_ws_list_create_element(faulted_env, fault_va);

				LIST_INSERT_TAIL(&faulted_env->page_WS_list, fElement);
				//env_page_ws_print(faulted_env);

			} else if (isPageReplacmentAlgorithmModifiedCLOCK()) {
				//TODO: [PROJECT'25.IM#6] FAULT HANDLER II - #3 Modified Clock Replacement
				//Your code is here
				//Comment the following line
				//panic("page_fault_handler().REPLACEMENT is not implemented yet...!!");


			struct WorkingSetElement* Vic = NULL;

			uint32 wsSize = faulted_env->page_WS_max_size;
			bool foundVictim = 0;
			//env_page_ws_print(faulted_env);

			while (!foundVictim) {
				//trial 1
				uint32 iter = 0;
				while (iter < wsSize) {

					uint32 perms = pt_get_page_permissions(
							faulted_env->env_page_directory,
							faulted_env->page_last_WS_element->virtual_address);

					uint32 used = (perms & PERM_USED) ? 1 : 0;
					uint32 modified = (perms & PERM_MODIFIED) ? 1 : 0;

					if (used == 0 && modified == 0) {
						// Found victim: not used, not modified
						Vic = faulted_env->page_last_WS_element;
						foundVictim = 1;
						//faulted_env->page_last_WS_element = LIST_NEXT(Curr);
						struct WorkingSetElement* Next = LIST_NEXT(faulted_env->page_last_WS_element);
						if (Next == NULL)
							faulted_env->page_last_WS_element = LIST_FIRST(&faulted_env->page_WS_list);
						else
							faulted_env->page_last_WS_element = LIST_NEXT(faulted_env->page_last_WS_element);
						//env_page_ws_print(faulted_env);

						break;
					}
					struct WorkingSetElement* Next = LIST_NEXT(faulted_env->page_last_WS_element);
					if (Next == NULL)
						faulted_env->page_last_WS_element = LIST_FIRST(&faulted_env->page_WS_list);
					else
						faulted_env->page_last_WS_element = LIST_NEXT(faulted_env->page_last_WS_element);
					iter++;

					//env_page_ws_print(faulted_env);

				}

				if (foundVictim)
					break;//by3ml break mn el while loop el kberah aw ma yl2y el victim

				iter = 0;
				while (iter < wsSize)

				{

					//trial 2
					uint32 perms = pt_get_page_permissions(
							faulted_env->env_page_directory,
							faulted_env->page_last_WS_element->virtual_address);

					uint32 used = (perms & PERM_USED) ? 1 : 0;

					if (used == 0) {

						Vic = faulted_env->page_last_WS_element;
						foundVictim = 1;
						//faulted_env->page_last_WS_element = LIST_NEXT(Curr);

						uint32 modified = (perms & PERM_MODIFIED) ? 1 : 0;
						if (modified) {
							uint32 *ptr_page_table = NULL;
							struct FrameInfo* victimFrame = get_frame_info(
									faulted_env->env_page_directory,
									Vic->virtual_address, &ptr_page_table);

							int ret = pf_update_env_page(faulted_env,
									Vic->virtual_address, victimFrame);
							if (ret != 0)
								panic("Disk write failed");
						}
						//ben7rak el pointer
						struct WorkingSetElement* Next = LIST_NEXT(faulted_env->page_last_WS_element);
						if (Next == NULL)
							faulted_env->page_last_WS_element = LIST_FIRST(&faulted_env->page_WS_list);
						else
							faulted_env->page_last_WS_element = LIST_NEXT(faulted_env->page_last_WS_element);
						//env_page_ws_print(faulted_env);
						break;
					} else {

						pt_set_page_permissions(
								faulted_env->env_page_directory,
								faulted_env->page_last_WS_element->virtual_address, 0, PERM_USED);
						//env_page_ws_print(faulted_env);
					}

					struct WorkingSetElement* Next = LIST_NEXT(faulted_env->page_last_WS_element);
					if (Next == NULL)
						faulted_env->page_last_WS_element = LIST_FIRST(&faulted_env->page_WS_list);
					else
						faulted_env->page_last_WS_element = LIST_NEXT(faulted_env->page_last_WS_element);
					iter++;
					//env_page_ws_print(faulted_env);

				}

			}

//						struct WorkingSetElement* Next = LIST_NEXT(faulted_env->page_last_WS_element);
//						if (Next == NULL)
//							faulted_env->page_last_WS_element = LIST_FIRST(&faulted_env->page_WS_list);
//						else
//							faulted_env->page_last_WS_element = LIST_NEXT(faulted_env->page_last_WS_element);

			//cprintf("Victim =%x\n", Vic->virtual_address);
			//cprintf("fautlted value =%x\n", fault_va);
			//cprintf("The pointer is pointing to: %x\n", faulted_env->page_last_WS_element);
			//hena awl ma yla2y el victim yd5ol 3la el placement part

			env_page_ws_invalidate(faulted_env, Vic->virtual_address);//byshel mn el ws list

			struct FrameInfo* newFrame = NULL;
			if (allocate_frame(&newFrame) != 0)
				panic("Cannot allocate frame!");

			map_frame(faulted_env->env_page_directory, newFrame, fault_va,
			PERM_PRESENT | PERM_WRITEABLE | PERM_USER);

			int ret = pf_read_env_page(faulted_env, (void*) fault_va);

			if (ret == E_PAGE_NOT_EXIST_IN_PF) {

				if (!((fault_va >= USTACKBOTTOM && fault_va < USTACKTOP)
						|| (fault_va >= USER_HEAP_START
								&& fault_va < USER_HEAP_MAX))) {
					panic("Page not in page file and not allowed new page");
				}
			}

			struct WorkingSetElement* fElement =
					env_page_ws_list_create_element(faulted_env, fault_va);

			//hna byshof abl ma y3ml insert befor bysho flw el pointer byshawer 3la 25er 7age el hya b null
			//yb2a kda el victim 2bleh fa y3ml insert fe el tail 3ady aw lw brdo byshawer 3la awl element fa kda el 2blo aybaa b null

			if (LIST_FIRST(&faulted_env->page_WS_list)
							== faulted_env->page_last_WS_element) {
				LIST_INSERT_TAIL(&faulted_env->page_WS_list, fElement);
			} else {
				//8er kda hy3ml insert 3ady
				LIST_INSERT_BEFORE(&(faulted_env->page_WS_list),
						faulted_env->page_last_WS_element, fElement);
			}
			//env_page_ws_print(faulted_env);


				///////////////********************************///////////////////////////////

			}

		}
	}
#endif
}
void __page_fault_handler_with_buffering(struct Env * curenv, uint32 fault_va) {
	panic("this function is not required...!!");
}

