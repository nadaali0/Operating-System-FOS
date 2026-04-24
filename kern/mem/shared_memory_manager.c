#include <inc/memlayout.h>
#include "shared_memory_manager.h"

#include <inc/mmu.h>
#include <inc/error.h>
#include <inc/string.h>
#include <inc/assert.h>
#include <inc/queue.h>
#include <inc/environment_definitions.h>

#include <kern/proc/user_environment.h>
#include <kern/trap/syscall.h>
#include "kheap.h"
#include "memory_manager.h"

//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//

//===========================
// [1] INITIALIZE SHARES:
//===========================
//Initialize the list and the corresponding lock
void sharing_init()
{
#if USE_KHEAP
	LIST_INIT(&AllShares.shares_list) ;
	init_kspinlock(&AllShares.shareslock, "shares lock");
	//init_sleeplock(&AllShares.sharessleeplock, "shares sleep lock");
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//=========================
// [2] Find Share Object:
//=========================
//Search for the given shared object in the "shares_list"
//Return:
//	a) if found: ptr to Share object
//	b) else: NULL
struct Share* find_share(int32 ownerID, char* name)
{
#if USE_KHEAP
	struct Share * ret = NULL;
	bool wasHeld = holding_kspinlock(&(AllShares.shareslock));
	if (!wasHeld)
	{
		acquire_kspinlock(&(AllShares.shareslock));
	}
	{
		struct Share * shr ;
		LIST_FOREACH(shr, &(AllShares.shares_list))
		{
			//cprintf("shared var name = %s compared with %s\n", name, shr->name);
			if(shr->ownerID == ownerID && strcmp(name, shr->name)==0)
			{
				//cprintf("%s found\n", name);
				ret = shr;
				break;
			}
		}
	}
	if (!wasHeld)
	{
		release_kspinlock(&(AllShares.shareslock));
	}
	return ret;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//==============================
// [3] Get Size of Share Object:
//==============================
int size_of_shared_object(int32 ownerID, char* shareName)
{
	// This function should return the size of the given shared object
	// RETURN:
	//	a) If found, return size of shared object
	//	b) Else, return E_SHARED_MEM_NOT_EXISTS
	//
	struct Share* ptr_share = find_share(ownerID, shareName);
	if (ptr_share == NULL)
		return E_SHARED_MEM_NOT_EXISTS;
	else
		return ptr_share->size;

	return 0;
}
//===========================================================


//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//=====================================
// [1] Alloc & Initialize Share Object:
//=====================================
//Allocates a new shared object and initialize its member
//It dynamically creates the "framesStorage"
//Return: allocatedObject (pointer to struct Share) passed by reference
struct Share* alloc_share(int32 ownerID, char* shareName, uint32 size, uint8 isWritable)
{
#if USE_KHEAP
	// n7seb num of pages needed at least 1
	uint32 numPages = ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE;
	//if (numPages == 0) numPages = 1;

	// allocate share
	struct Share *share = (struct Share*) kmalloc(sizeof(struct Share));
	if (!share)
		return NULL;

	//nmla el framesStorage array
	struct FrameInfo **framesStorage = (struct FrameInfo**) kmalloc(sizeof(struct FrameInfo*) * numPages);
	if (!framesStorage) {
		kfree(share);
		return NULL;
	}

	// initializeations
	memset(share, 0, sizeof(struct Share));
	strncpy(share->name, shareName, sizeof(share->name) - 1);
	share->name[sizeof(share->name) - 1] = '\0';
	share->ownerID = ownerID;
	share->ID = 0; // hayt3melo set ba3den fe create_shared_object
	share->size = size;
	share->isWritable = isWritable;
	share->references = 1;
	share->framesStorage = framesStorage;

	// initialize framesStorage pointers to NULL
	for (uint32 i = 0; i < numPages; i++) {
		framesStorage[i] = NULL;
	}

	return share;
#else
	return NULL;
#endif
}

//=========================
// [3] Create Share Object:
//=========================
int create_shared_object(int32 ownerID, char* shareName, uint32 size, uint8 isWritable, void* virtual_address)
{
#if USE_KHEAP
	struct Env* myenv = get_cpu_proc();
	if (!myenv)
		return E_NO_SHARE;

	// check law shared object mawgod
	struct Share* existing = find_share(ownerID, shareName);
	if (existing != NULL)
		return E_SHARED_MEM_EXISTS;

	// n7sb number of pages
	uint32 numPages = ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE;
	//if (numPages == 0) numPages = 1;

	// allocate w initialize el share object
	struct Share* share = alloc_share(ownerID, shareName, size, isWritable);
	if (!share)
		return E_NO_SHARE;

	// allocate el physical frames
	for (uint32 i = 0; i < numPages; i++) {
		if (allocate_frame(&share->framesStorage[i]) < 0) {

			return E_NO_SHARE;
		}
	}

	// map  el frames to virtual address
	uint32 va = ROUNDDOWN((uint32)virtual_address, PAGE_SIZE);
	int perm = PERM_USER | PERM_WRITEABLE;

	for (uint32 i = 0; i < numPages; i++) {
		uint32 pageVA = va + i * PAGE_SIZE;
		if (map_frame(myenv->env_page_directory, share->framesStorage[i], pageVA, perm) < 0) {

			return E_NO_SHARE;
		}
	}

	// set el share ID hn3ml mask va with MSB
	share->ID = ((int32)va) & 0x7FFFFFFF;

	// n7ot fe global shares list
	bool wasHeld = holding_kspinlock(&AllShares.shareslock);
	if (!wasHeld) {
		acquire_kspinlock(&AllShares.shareslock);
	}
	LIST_INSERT_HEAD(&AllShares.shares_list, share);
	if (!wasHeld) {
		release_kspinlock(&AllShares.shareslock);
	}

	return share->ID;
#else
	return E_NO_SHARE;
#endif
}

//======================
// [5] Get Share Object:
//======================
int get_shared_object(int32 ownerID, char* shareName, void* virtual_address)
{
#if USE_KHEAP
	struct Env* myenv = get_cpu_proc();
	if (!myenv)
		return E_NO_SHARE;


	struct Share *share = find_share(ownerID, shareName);
	if (!share)
		return E_SHARED_MEM_NOT_EXISTS;


	uint32 numPages = ROUNDUP(share->size, PAGE_SIZE) / PAGE_SIZE;
	//if (numPages == 0) numPages = 1;

	// n5ali va 3la page boundary
	uint32 va = ROUNDDOWN((uint32)virtual_address, PAGE_SIZE);

	// set permissions 3la isWritable
	int perm = PERM_USER;
	if (share->isWritable) {
		perm |= PERM_WRITEABLE;
	}

	// map shared frames to the currr env
	for (uint32 i = 0; i < numPages; i++) {
		uint32 pageVA = va + i * PAGE_SIZE;
		if (map_frame(myenv->env_page_directory, share->framesStorage[i], pageVA, perm) < 0) {
			// unmap already mapped frames

			return E_NO_SHARE;
		}
	}

	//nezawd
	share->references++;

	return share->ID;
#else
	return E_NO_SHARE;
#endif
}

//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//
//=========================
// [1] Delete Share Object:
//=========================
//delete the given shared object from the "shares_list"
//it should free its framesStorage and the share object itself
void free_share(struct Share* ptrShare)
{
	//TODO: [PROJECT'25.BONUS#5] EXIT #2 - free_share
	//Your code is here
	//Comment the following line
	panic("free_share() is not implemented yet...!!");
}


//=========================
// [2] Free Share Object:
//=========================
int delete_shared_object(int32 sharedObjectID, void *startVA)
{
	//TODO: [PROJECT'25.BONUS#5] EXIT #2 - delete_shared_object
	//Your code is here
	//Comment the following line
	panic("delete_shared_object() is not implemented yet...!!");

	struct Env* myenv = get_cpu_proc(); //The calling environment

	// This function should free (delete) the shared object from the User Heapof the current environment
	// If this is the last shared env, then the "frames_store" should be cleared and the shared object should be deleted
	// RETURN:
	//	a) 0 if success
	//	b) E_SHARED_MEM_NOT_EXISTS if the shared object is not exists

	// Steps:
	//	1) Get the shared object from the "shares" array (use get_share_object_ID())
	//	2) Unmap it from the current environment "myenv"
	//	3) If one or more table becomes empty, remove it
	//	4) Update references
	//	5) If this is the last share, delete the share object (use free_share())
	//	6) Flush the cache "tlbflush()"

}
