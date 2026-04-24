#include <inc/lib.h>
#include <inc/memlayout.h>

//3ayzeen max size 3shan array malloc
#define nabil_mx_pages ((USER_HEAP_MAX - USER_HEAP_START)/PAGE_SIZE)
#define nabil_mx_userAlloc nabil_mx_pages

//3mlna struct 3shan save data fih
struct Nabil_PgeInfo{
	uint32 nbl_va;
	uint32 nbl_size;
	uint32 nbl_state; //1 lw kan free  0 lw la
};

struct Nabil_PgeInfo NBL_PageInfo[nabil_mx_userAlloc];

//falg bs 3shan n3rf kan initiated wala la
uint32 nabil_flagInit=0;





//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//

//==============================================
// [1] INITIALIZE USER HEAP:
//==============================================
int __firstTimeFlag = 1;
void uheap_init()
{
	if(__firstTimeFlag)
	{
		initialize_dynamic_allocator(USER_HEAP_START, USER_HEAP_START + DYN_ALLOC_MAX_SIZE);
		uheapPlaceStrategy = sys_get_uheap_strategy();
		uheapPageAllocStart = dynAllocEnd + PAGE_SIZE;
		uheapPageAllocBreak = uheapPageAllocStart;

		__firstTimeFlag = 0;
	}
}

//==============================================
// [2] GET A PAGE FROM THE KERNEL FOR DA:
//==============================================
int get_page(void* va)
{
	int ret = __sys_allocate_page(ROUNDDOWN(va, PAGE_SIZE), PERM_USER|PERM_WRITEABLE|PERM_UHPAGE);
	if (ret < 0)
		panic("get_page() in user: failed to allocate page from the kernel");
	return 0;
}

//==============================================
// [3] RETURN A PAGE FROM THE DA TO KERNEL:
//==============================================
void return_page(void* va)
{
	int ret = __sys_unmap_frame(ROUNDDOWN((uint32)va, PAGE_SIZE));
	if (ret < 0)
		panic("return_page() in user: failed to return a page to the kernel");
}

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//=================================
// [1] ALLOCATE SPACE IN USER HEAP:
//=================================
void* malloc(uint32 size)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================
	//TODO: [PROJECT'25.IM#2] USER HEAP - #1 malloc
	//Your code is here


#if USE_KHEAP

	// awl haga check hwa f range dynamic wala la
    if (size <= DYN_ALLOC_MAX_BLOCK_SIZE)
        return alloc_block(size);

	// hn3ml initialization l page list lw msh m3mol
     if(!nabil_flagInit){
    	 for(uint32 nb=0;nb<nabil_mx_userAlloc;nb++){
    		 NBL_PageInfo[nb].nbl_va=uheapPageAllocStart + nb*PAGE_SIZE;
    		 NBL_PageInfo[nb].nbl_state=1; // kda free
    		 NBL_PageInfo[nb].nbl_size=0;
    	 }

    	 //n8ir flag eno kda b2a initialized
    	 nabil_flagInit=1;

     }

 	//dlw align total bytes  w pages el matloba
     uint32 NBL_bytes=ROUNDUP(size, PAGE_SIZE);
     uint32 nbl_numOfPAGES=NBL_bytes / PAGE_SIZE;

	//total pages elly 3ndy lh break
     uint32 nbil_totalPages=(uheapPageAllocBreak - uheapPageAllocStart) / PAGE_SIZE;

     //CASE EXACTFIT
      for(uint32 n=0;n<nbil_totalPages;n++){
    	  //nshof lw page free wala la w size nfs el size elly 3ayzeeno
    	  if(NBL_PageInfo[n].nbl_state==1&&NBL_PageInfo[n].nbl_size==NBL_bytes){
    		  uint32 ny_va=uheapPageAllocStart + n* PAGE_SIZE;
    	  for(uint32 ni=0;ni<nbl_numOfPAGES;ni++){
    		  NBL_PageInfo[n+ni].nbl_size=0;
    		  NBL_PageInfo[n+ni].nbl_state=0; // kda not free
    	  }
    	  NBL_PageInfo[n].nbl_size=NBL_bytes; // total size elly 7gznah
    	  sys_allocate_user_mem(ny_va, NBL_bytes);
    	   return(void*)ny_va;
    	  }
      }

	//CASE WORSTFIT
     uint32 nabil_wrstlnt=0;
     int wrst_index=-1;
     for(int b=0;b<nbil_totalPages;b++){
    	 //iterate w ndwr 3la akbr size ykfyny
    	 if(NBL_PageInfo[b].nbl_state==1 &&NBL_PageInfo[b].nbl_size>0){
    		 if (NBL_PageInfo[b].nbl_size >= NBL_bytes && NBL_PageInfo[b].nbl_size >nabil_wrstlnt){
    			 nabil_wrstlnt=NBL_PageInfo[b].nbl_size;
    			 wrst_index=b;
    		 }
    	 }
     }

    //lw l2ena f3ln akbr size n7gz size elly 3ayzeeno w nseeb ba2y
     if(wrst_index!=-1){

    	 uint32 nb_va= uheapPageAllocStart +wrst_index * PAGE_SIZE;
     uint32 nb_allocatedsz=NBL_PageInfo[wrst_index].nbl_size;
     uint32 nb_allocatepg = nb_allocatedsz / PAGE_SIZE;

     //update page list bta3tna
     for(uint32 v=0;v<nbl_numOfPAGES;v++){
    	 NBL_PageInfo[wrst_index + v].nbl_size = 0;
    	 NBL_PageInfo[wrst_index + v].nbl_state = 0;
     }

     NBL_PageInfo[wrst_index].nbl_size = NBL_bytes;



     //nrg3 ba2y size 3shan nst5dmo b3d kda
     if(nb_allocatedsz>NBL_bytes){
    	 uint32 ba2y_size=nb_allocatedsz-NBL_bytes;
    	 uint32 ba2y_pages=ba2y_size/PAGE_SIZE;
    	 uint32 index_ba2y=wrst_index+nbl_numOfPAGES;
    	 if(index_ba2y<nabil_mx_userAlloc){
    		 NBL_PageInfo[index_ba2y].nbl_size = ba2y_size;
    		 NBL_PageInfo[index_ba2y].nbl_state = 1; //free 3shan nst5dmo tany


    	 for(uint32 h = 1; h < ba2y_pages;h++){
    		 NBL_PageInfo[h+index_ba2y].nbl_state = 1;
    		 NBL_PageInfo[h+index_ba2y].nbl_size = 0;
    	 }
    	 }

     }
     sys_allocate_user_mem(nb_va, NBL_bytes);
        return (void*)nb_va;
     }

   //CASE EXTEND BREAK
     uint32 brk_va=uheapPageAllocBreak;
     uint64 brk_New_va_1= (uint64)uheapPageAllocBreak+(uint64)NBL_bytes;
      //nt2kd en break msh ht3dy user max
     if(brk_New_va_1>(uint64)USER_HEAP_MAX){
    	 return NULL;
     }

     uint32 brk_New_va=(uint32)brk_New_va_1;


      uint32 new_numpgs=(brk_New_va-uheapPageAllocStart)/PAGE_SIZE;
      uint32 old_numpgs=nbil_totalPages;


      //m7tageen itialize goz2 gdid f page list
     if(new_numpgs>old_numpgs){
    	 for (uint32 i = old_numpgs; i < new_numpgs ; i++){
    		 NBL_PageInfo[i].nbl_va= uheapPageAllocStart + i * PAGE_SIZE;
    		 NBL_PageInfo[i].nbl_state = 1;
    		 NBL_PageInfo[i].nbl_size=0;
    	 }
     }

	//dlw n7rk break
     uheapPageAllocBreak=brk_New_va;

	//update page list b pages elly 7gznaha
     for(uint32 j=0;j<nbl_numOfPAGES;j++){
    	 uint32 my_index=old_numpgs+j;
    	 if(my_index<nabil_mx_userAlloc){
    		 NBL_PageInfo[my_index].nbl_size = 0;
    		 NBL_PageInfo[my_index].nbl_state= 0;
    	 }
     }

     NBL_PageInfo[old_numpgs].nbl_size = NBL_bytes;

     sys_allocate_user_mem(brk_va, NBL_bytes);
      return (void*)brk_va;
#endif
	//Comment the following line
	//panic("malloc() is not implemented yet...!!");



}

//=================================
// [2] FREE SPACE FROM USER HEAP:
//=================================
void free(void* virtual_address)
{

	uheap_init();
	if (virtual_address == NULL) return;

	//TODO: [PROJECT'25.IM#2] USER HEAP - #3 free
	//Your code is here
#if USE_KHEAP
	  //check lw va f dynamic allocator bounds
	uint32 bil_va=(uint32)virtual_address;


	if(bil_va>=dynAllocStart&&bil_va<dynAllocEnd){
		free_block(virtual_address);
		return;
	}
 // lazm n align va
	uint32 bil_algVA=ROUNDDOWN(bil_va, PAGE_SIZE);

	//nt2kd 2no f range user heap
	 if (bil_algVA < uheapPageAllocStart || bil_algVA >= uheapPageAllocBreak){
		 return;
	 }

//3shan n3rf size lazm n3rf index va f page list
	 uint32 bil_index=(bil_algVA - uheapPageAllocStart) / PAGE_SIZE;
//added
	 if (bil_index >= nabil_mx_userAlloc)
	     return;


	//size for that va/index
	 uint32 bil_bytesSize=NBL_PageInfo[bil_index].nbl_size;
	 //nt2kd eno f3ln mknsh free aw size msh b zero
	 if(NBL_PageInfo[bil_index].nbl_state==1||bil_bytesSize==0){
		 return;
	 }
	 sys_free_user_mem(bil_algVA, bil_bytesSize);

	 //m7tageen n3rf 3dd pages 3shan update page list
	uint32 bil_Pgsnum=bil_bytesSize/PAGE_SIZE;

	//updating
	for(uint32 n=0;n<bil_Pgsnum;n++){
		 NBL_PageInfo[n+bil_index].nbl_state = 1;
		 NBL_PageInfo[n+bil_index].nbl_size = 0;
	}

	//merging free spaces
	uint32 bil_mrg_strt=bil_index;//dh start bta3tna
	uint32 bil_mrg_end=bil_index+bil_Pgsnum-1;
	uint32 totPAGES=(uheapPageAllocBreak - uheapPageAllocStart) / PAGE_SIZE;

	//n3rf lw free pages left (hnbd2 mn index w nt7rk left tol ma page free n2f awl ma nla2eeha not free

	while(bil_mrg_strt > 0 && NBL_PageInfo[bil_mrg_strt - 1].nbl_state == 1){
		bil_mrg_strt--;
	}

	//dlw n3rf right free pages
	uint32 end_limit=bil_mrg_end+1;
	while(bil_mrg_end + 1 < (int)totPAGES && NBL_PageInfo[bil_mrg_end + 1].nbl_state == 1){
		bil_mrg_end++;
	}

	//merge now
	for(uint32 m=bil_mrg_strt;m<=bil_mrg_end;m++){
		 NBL_PageInfo[m].nbl_size = 0;
	     NBL_PageInfo[m].nbl_state = 1;
	}

	//dlw 3ayzeen asign size of total merged pages for that index of merged part
	uint32 bil_totalmrgpg=bil_mrg_end-bil_mrg_strt+1;
	uint32 bil_totalmrgbytes=bil_totalmrgpg*PAGE_SIZE;
	 NBL_PageInfo[bil_mrg_strt].nbl_size = bil_totalmrgbytes;

	//NRG3 BREAK ZY MA KAN
	 int bil_lst=-1;
	 for (int nb = totPAGES - 1; nb >= 0; --nb) {
	     if (NBL_PageInfo[nb].nbl_state == 0) {
	         bil_lst = nb;
	         break;
	     }
	 }

	 if (bil_lst == -1) {
	     uheapPageAllocBreak = uheapPageAllocStart;
	 } else {
	     uheapPageAllocBreak = uheapPageAllocStart + (bil_lst + 1) * PAGE_SIZE;
	 }


	//Comment the following line
	//panic("free() is not implemented yet...!!");
# endif
}


//=================================
// [3] ALLOCATE SHARED VARIABLE:
//=================================
void* smalloc(char *sharedVarName, uint32 size, uint8 isWritable)
{


	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================

	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #2 smalloc
#if USE_KHEAP
	if (sharedVarName == NULL)
		return NULL;

	// shared memory tsht8l 3la page alloc
	uint32 NBL_bytes = ROUNDUP(size, PAGE_SIZE);
	uint32 nbl_numOfPAGES = NBL_bytes / PAGE_SIZE;

	// hn3ml initialization l page list lw msh m3mol
	if (!nabil_flagInit) {
		for (uint32 nb = 0; nb < nabil_mx_userAlloc; nb++) {
			NBL_PageInfo[nb].nbl_va = uheapPageAllocStart + nb * PAGE_SIZE;
			NBL_PageInfo[nb].nbl_state = 1; // free
			NBL_PageInfo[nb].nbl_size = 0;
		}
   	 //n8ir flag eno kda b2a initialized
		nabil_flagInit = 1;
	}

	uint32 nbil_totalPages = (uheapPageAllocBreak - uheapPageAllocStart) / PAGE_SIZE;

	for (uint32 n = 0; n < nbil_totalPages; n++) {
		if (NBL_PageInfo[n].nbl_state == 1 && NBL_PageInfo[n].nbl_size == NBL_bytes) {
			uint32 ny_va = uheapPageAllocStart + n * PAGE_SIZE;

			for (uint32 ni = 0; ni < nbl_numOfPAGES; ni++) {
				NBL_PageInfo[n + ni].nbl_size = 0;
				NBL_PageInfo[n + ni].nbl_state = 0; // not free
			}
			NBL_PageInfo[n].nbl_size = NBL_bytes;

			// calls sys 3shan creat el object for exact
			int result = sys_create_shared_object( sharedVarName, size, isWritable, (void*)ny_va);
			if (result < 0) {
				return NULL;
			}

			return (void*)ny_va;
		}
	}

	// CASE 2: WORST FIT
	uint32 nabil_wrstlnt = 0;
	int wrst_index = -1;
	for (int b = 0; b < nbil_totalPages; b++) {
		if (NBL_PageInfo[b].nbl_state == 1 && NBL_PageInfo[b].nbl_size > 0) {
			if (NBL_PageInfo[b].nbl_size >= NBL_bytes && NBL_PageInfo[b].nbl_size > nabil_wrstlnt) {
				nabil_wrstlnt = NBL_PageInfo[b].nbl_size;
				wrst_index = b;
			}
		}
	}

	if (wrst_index != -1) {
		uint32 nb_va = uheapPageAllocStart + wrst_index * PAGE_SIZE;
		uint32 nb_allocatedsz = NBL_PageInfo[wrst_index].nbl_size;

		// Update page list
		for (uint32 v = 0; v < nbl_numOfPAGES; v++) {
			NBL_PageInfo[wrst_index + v].nbl_size = 0;
			NBL_PageInfo[wrst_index + v].nbl_state = 0;
		}
		NBL_PageInfo[wrst_index].nbl_size = NBL_bytes;

		if (nb_allocatedsz > NBL_bytes) {
			uint32 ba2y_size = nb_allocatedsz - NBL_bytes;
			uint32 ba2y_pages = ba2y_size / PAGE_SIZE;
			uint32 index_ba2y = wrst_index + nbl_numOfPAGES;
			if (index_ba2y < nabil_mx_userAlloc) {
				NBL_PageInfo[index_ba2y].nbl_size = ba2y_size;
				NBL_PageInfo[index_ba2y].nbl_state = 1; // free

				for (uint32 h = 1; h < ba2y_pages; h++) {
					NBL_PageInfo[h + index_ba2y].nbl_state = 1;
					NBL_PageInfo[h + index_ba2y].nbl_size = 0;
				}
			}
		}

		// calls sys 3shan creat el object for wrst
		int result = sys_create_shared_object( sharedVarName, size, isWritable, (void*)nb_va);
		if (result < 0) {
			return NULL;
		}

		return (void*)nb_va;
	}

	// CASE 3: EXTEND BREAK
	uint32 brk_va = uheapPageAllocBreak;
	uint64 brk_New_va_1 = (uint64)uheapPageAllocBreak + (uint64)NBL_bytes;

	if (brk_New_va_1 > (uint64)USER_HEAP_MAX) {
		return NULL;
	}

	uint32 brk_New_va = (uint32)brk_New_va_1;
	uint32 new_numpgs = (brk_New_va - uheapPageAllocStart) / PAGE_SIZE;
	uint32 old_numpgs = nbil_totalPages;

	if (new_numpgs > old_numpgs) {
		for (uint32 i = old_numpgs; i < new_numpgs; i++) {
			NBL_PageInfo[i].nbl_va = uheapPageAllocStart + i * PAGE_SIZE;
			NBL_PageInfo[i].nbl_state = 1;
			NBL_PageInfo[i].nbl_size = 0;
		}
	}

	// update break
	uheapPageAllocBreak = brk_New_va;

	// Update page list
	for (uint32 j = 0; j < nbl_numOfPAGES; j++) {
		uint32 my_index = old_numpgs + j;
		if (my_index < nabil_mx_userAlloc) {
			NBL_PageInfo[my_index].nbl_size = 0;
			NBL_PageInfo[my_index].nbl_state = 0;
		}
	}
	NBL_PageInfo[old_numpgs].nbl_size = NBL_bytes;

	// calls sys 3shan creat el object law was3na el break
	int result = sys_create_shared_object(sharedVarName, size, isWritable, (void*)brk_va);
	if (result < 0) {
		return NULL;
	}

	return (void*)brk_va;
#endif
}

//========================================
// [4] SHARE ON ALLOCATED SHARED VARIABLE:
//========================================
void* sget(int32 ownerEnvID, char *sharedVarName)
{


	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================

	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #4 sget
#if USE_KHEAP
	if (sharedVarName == NULL)
		return NULL;

	// ngeb size el shared object
	int sharedSize = sys_size_of_shared_object(ownerEnvID, sharedVarName);
	if (sharedSize < 0) {
		return NULL;
	}

	uint32 size = (uint32)sharedSize;

	uint32 NBL_bytes = ROUNDUP(size, PAGE_SIZE);
	uint32 nbl_numOfPAGES = NBL_bytes / PAGE_SIZE;

	if (!nabil_flagInit) {
		for (uint32 nb = 0; nb < nabil_mx_userAlloc; nb++) {
			NBL_PageInfo[nb].nbl_va = uheapPageAllocStart + nb * PAGE_SIZE;
			NBL_PageInfo[nb].nbl_state = 1;
			NBL_PageInfo[nb].nbl_size = 0;
		}
		nabil_flagInit = 1;
	}

	uint32 nbil_totalPages = (uheapPageAllocBreak - uheapPageAllocStart) / PAGE_SIZE;

	// CASE 1: EXACT FIT
	for (uint32 n = 0; n < nbil_totalPages; n++) {
		if (NBL_PageInfo[n].nbl_state == 1 && NBL_PageInfo[n].nbl_size == NBL_bytes) {
			uint32 ny_va = uheapPageAllocStart + n * PAGE_SIZE;

			for (uint32 ni = 0; ni < nbl_numOfPAGES; ni++) {
				NBL_PageInfo[n + ni].nbl_size = 0;
				NBL_PageInfo[n + ni].nbl_state = 0;
			}
			NBL_PageInfo[n].nbl_size = NBL_bytes;

			// sys call l get shredobj
			int result = sys_get_shared_object(ownerEnvID, sharedVarName, (void*)ny_va);
			if (result < 0) {

				return NULL;
			}

			return (void*)ny_va;
		}
	}

	// CASE 2: WORST FIT
	uint32 nabil_wrstlnt = 0;
	int wrst_index = -1;
	for (int b = 0; b < nbil_totalPages; b++) {
		if (NBL_PageInfo[b].nbl_state == 1 && NBL_PageInfo[b].nbl_size > 0) {
			if (NBL_PageInfo[b].nbl_size >= NBL_bytes && NBL_PageInfo[b].nbl_size > nabil_wrstlnt) {
				nabil_wrstlnt = NBL_PageInfo[b].nbl_size;
				wrst_index = b;
			}
		}
	}

	if (wrst_index != -1) {
		uint32 nb_va = uheapPageAllocStart + wrst_index * PAGE_SIZE;
		uint32 nb_allocatedsz = NBL_PageInfo[wrst_index].nbl_size;

		for (uint32 v = 0; v < nbl_numOfPAGES; v++) {
			NBL_PageInfo[wrst_index + v].nbl_size = 0;
			NBL_PageInfo[wrst_index + v].nbl_state = 0;
		}
		NBL_PageInfo[wrst_index].nbl_size = NBL_bytes;

		// Create remainder
		if (nb_allocatedsz > NBL_bytes) {
			uint32 ba2y_size = nb_allocatedsz - NBL_bytes;
			uint32 ba2y_pages = ba2y_size / PAGE_SIZE;
			uint32 index_ba2y = wrst_index + nbl_numOfPAGES;
			if (index_ba2y < nabil_mx_userAlloc) {
				NBL_PageInfo[index_ba2y].nbl_size = ba2y_size;
				NBL_PageInfo[index_ba2y].nbl_state = 1;

				for (uint32 h = 1; h < ba2y_pages; h++) {
					NBL_PageInfo[h + index_ba2y].nbl_state = 1;
					NBL_PageInfo[h + index_ba2y].nbl_size = 0;
				}
			}
		}

		// sys call l get shredobj
		int result = sys_get_shared_object(ownerEnvID, sharedVarName, (void*)nb_va);
		if (result < 0) {

			return NULL;
		}

		return (void*)nb_va;
	}

	// CASE 3: EXTEND BREAK
	uint32 brk_va = uheapPageAllocBreak;
	uint64 brk_New_va_1 = (uint64)uheapPageAllocBreak + (uint64)NBL_bytes;

	if (brk_New_va_1 > (uint64)USER_HEAP_MAX) {
		return NULL;
	}

	uint32 brk_New_va = (uint32)brk_New_va_1;
	uint32 new_numpgs = (brk_New_va - uheapPageAllocStart) / PAGE_SIZE;
	uint32 old_numpgs = nbil_totalPages;

	if (new_numpgs > old_numpgs) {
		for (uint32 i = old_numpgs; i < new_numpgs; i++) {
			NBL_PageInfo[i].nbl_va = uheapPageAllocStart + i * PAGE_SIZE;
			NBL_PageInfo[i].nbl_state = 1;
			NBL_PageInfo[i].nbl_size = 0;
		}
	}

	uheapPageAllocBreak = brk_New_va;

	for (uint32 j = 0; j < nbl_numOfPAGES; j++) {
		uint32 my_index = old_numpgs + j;
		if (my_index < nabil_mx_userAlloc) {
			NBL_PageInfo[my_index].nbl_size = 0;
			NBL_PageInfo[my_index].nbl_state = 0;
		}
	}
	NBL_PageInfo[old_numpgs].nbl_size = NBL_bytes;

	// sys call l get shredobj
	int result = sys_get_shared_object(ownerEnvID, sharedVarName, (void*)brk_va);
	if (result < 0) {
		return NULL;
	}

	return (void*)brk_va;
#endif
}

//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//


//=================================
// REALLOC USER SPACE:
//=================================
//	Attempts to resize the allocated space at "virtual_address" to "new_size" bytes,
//	possibly moving it in the heap.
//	If successful, returns the new virtual_address, in which case the old virtual_address must no longer be accessed.
//	On failure, returns a null pointer, and the old virtual_address remains valid.

//	A call with virtual_address = null is equivalent to malloc().
//	A call with new_size = zero is equivalent to free().

//  Hint: you may need to use the sys_move_user_mem(...)
//		which switches to the kernel mode, calls move_user_mem(...)
//		in "kern/mem/chunk_operations.c", then switch back to the user mode here
//	the move_user_mem() function is empty, make sure to implement it.
void *realloc(void *virtual_address, uint32 new_size)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================
	panic("realloc() is not implemented yet...!!");
}


//=================================
// FREE SHARED VARIABLE:
//=================================
//	This function frees the shared variable at the given virtual_address
//	To do this, we need to switch to the kernel, free the pages AND "EMPTY" PAGE TABLES
//	from main memory then switch back to the user again.
//
//	use sys_delete_shared_object(...); which switches to the kernel mode,
//	calls delete_shared_object(...) in "shared_memory_manager.c", then switch back to the user mode here
//	the delete_shared_object() function is empty, make sure to implement it.
void sfree(void* virtual_address)
{
	//TODO: [PROJECT'25.BONUS#5] EXIT #2 - sfree
	//Your code is here
	//Comment the following line
	panic("sfree() is not implemented yet...!!");

	//	1) you should find the ID of the shared variable at the given address
	//	2) you need to call sys_freeSharedObject()
}


//==================================================================================//
//========================== MODIFICATION FUNCTIONS ================================//
//==================================================================================//
