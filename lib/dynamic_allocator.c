/* dynamic_allocator.c

 *
 *  Created on: Sep 21, 2023
 *      Author: HP
 */
#include <inc/assert.h>
#include <inc/string.h>
#include "../inc/dynamic_allocator.h"
#include<kern/conc/kspinlock.h>
#include <inc/queue.h>

//#define LOG2_MIN_SIZE (3)								//3 Bits
//#define LOG2_MAX_SIZE (11)
 uint32 bil_maxi_leve=LOG2_MAX_SIZE - LOG2_MIN_SIZE +1;
 uint32 bil_nopgs;

 inline unsigned int log2_ceil1(unsigned int x) {
 	if (x <= 1) return 1;
 	//int power = 2;
 	int bits_cnt = 2 ;
 	x--;
 	while (x >>= 1) {
 		//power <<= 1;
 		bits_cnt++ ;
 	}
 	return bits_cnt;
 }
 inline unsigned int nearest_pow2_ceil1(unsigned int x) {
 	if (x <= 1) return 1;
 	int power = 2;
 	x--;
 	while (x >>= 1) {
 		power <<= 1;
 	}
 	return power;
 }

//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
//==================================
//==================================
// [1] GET PAGE VA:
//==================================
__inline__ uint32 to_page_va(struct PageInfoElement *ptrPageInfo) {
	if (ptrPageInfo < &pageBlockInfoArr[0]
			|| ptrPageInfo >= &pageBlockInfoArr[DYN_ALLOC_MAX_SIZE / PAGE_SIZE])
		panic("to_page_va called with invalid pageInfoPtr");
	//Get start VA of the page from the corresponding Page Info pointer
	int idxInPageInfoArr = (ptrPageInfo - pageBlockInfoArr);
	return dynAllocStart + (idxInPageInfoArr << PGSHIFT);
}

//==================================
// [2] GET PAGE INFO OF PAGE VA:
//==================================
__inline__ struct PageInfoElement * to_page_info(uint32 va) {
	int idxInPageInfoArr = (va - dynAllocStart) >> PGSHIFT;
	if (idxInPageInfoArr < 0|| idxInPageInfoArr >= DYN_ALLOC_MAX_SIZE/PAGE_SIZE)
		panic("to_page_info called with invalid pa");
	return &pageBlockInfoArr[idxInPageInfoArr];
}

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//






//==================================
// [1] INITIALIZE DYNAMIC ALLOCATOR:
//==================================
bool is_initialized = 0;
void initialize_dynamic_allocator(uint32 daStart, uint32 daEnd) {
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		assert(daEnd <= daStart + DYN_ALLOC_MAX_SIZE);
		is_initialized = 1;
	}
	//==================================================================================
	//==================================================================================
	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #1 initialize_dynamic_allocator
	//Your code is here
	 dynAllocStart = ROUNDUP(daStart,PAGE_SIZE);
	 dynAllocEnd = ROUNDDOWN(daEnd,PAGE_SIZE);
	if(dynAllocStart==dynAllocEnd){
		panic("invalid limit");
	}


	bil_nopgs = (dynAllocEnd-dynAllocStart )/PAGE_SIZE;
     if(bil_nopgs==0||bil_nopgs > (DYN_ALLOC_MAX_SIZE/PAGE_SIZE)){
    	 panic("Wrong NUM OF PAGES");
     }

	 //uint32 NumOfLevels_Nada=LOG2_MAX_SIZE - LOG2_MIN_SIZE +1;
	    for(uint32 ForCounter=0 ; ForCounter < bil_maxi_leve ; ForCounter++){
	    		LIST_INIT(&freeBlockLists[ForCounter]);
	    	}
	    LIST_INIT(&freePagesList);

	uint32 WhileCounter = 0;
    while(WhileCounter <bil_nopgs ){
    	pageBlockInfoArr[WhileCounter].block_size=0;
    	pageBlockInfoArr[WhileCounter].num_of_free_blocks=0;
    	LIST_INSERT_TAIL(&freePagesList,&pageBlockInfoArr[WhileCounter]);
    	WhileCounter++;
    }


    /*uint32 WhileCounter1 = 0;
    while(WhileCounter1 <NumOfPages_Nada ){
    	LIST_INSERT_TAIL(&freePagesList,&pageBlockInfoArr[WhileCounter]);
    	WhileCounter++;
    }*/



	//Comment the following line
	//panic("initialize_dynamic_allocator() Not implemented yet");

}

//===========================
// [2] GET BLOCK SIZE:
//===========================
__inline__ uint32 get_block_size(void *va) {
	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #2 get_block_size
	//Your code is here

	//first we need to know the pa [va->pa]
	uint32 *PtrToThePage =NULL;
	struct PageInfoElement* VaPage =to_page_info((uint32)va);
	if(VaPage != NULL){
		uint32 NabilBlockSize= VaPage->block_size;
		return NabilBlockSize;
	}else{
		return 0;
	}






	//Comment the following line
	//panic("get_block_size() Not implemented yet");
}

//===========================
// 3) ALLOCATE BLOCK:

//===========================
void *alloc_block(uint32 size) {
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		assert(size <= DYN_ALLOC_MAX_BLOCK_SIZE);
	}
	//==================================================================================
	//==================================================================================
	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #3 alloc_block
	//Your code is here
	//first we need to get the level for requested size

uint32 nada_Requested_size=size;
if(nada_Requested_size<DYN_ALLOC_MIN_BLOCK_SIZE){
nada_Requested_size=DYN_ALLOC_MIN_BLOCK_SIZE;}


		nada_Requested_size=nearest_pow2_ceil1(nada_Requested_size);
		uint32 LevelForSize = log2_ceil1(nada_Requested_size );
		uint32 Min_Level = log2_ceil1(DYN_ALLOC_MIN_BLOCK_SIZE);
		uint32 MaxLevels = bil_maxi_leve;

		if (LevelForSize < Min_Level) {

		    panic("level OUT OF BOUND");
		}
		uint32 NNLevelForBlockSize = LevelForSize - Min_Level;

		if (NNLevelForBlockSize >MaxLevels) {

		    panic("level OUT OF BOUND");
		}



	//First Case(we have free block for requested size)
		//cprintf(" Entering CASE  1");
	if(freeBlockLists[NNLevelForBlockSize].lh_first!= NULL){
		struct BlockElement *MYnonoBlock=freeBlockLists[NNLevelForBlockSize].lh_first;
		LIST_REMOVE(&freeBlockLists[NNLevelForBlockSize],MYnonoBlock);
		//no mapping here as the page is already exist

		// we need to know which page we will -- numoffreeblocks on
		uint32 PageBlock_va =(uint32)MYnonoBlock;
		uint32 PageIndexNonoBlock=(PageBlock_va-dynAllocStart)/PAGE_SIZE;

		 if (pageBlockInfoArr[PageIndexNonoBlock].num_of_free_blocks > 0){
		        pageBlockInfoArr[PageIndexNonoBlock].num_of_free_blocks--;
		 }



			return(void *) MYnonoBlock;
		}






	//CASE 2 (FREE PAGES)
	else if(freeBlockLists[NNLevelForBlockSize].lh_first== NULL&&freePagesList.lh_first!= NULL){
				// cprintf(" Entering CASE 2");
				struct PageInfoElement *ChoppedPage;
				ChoppedPage=freePagesList.lh_first;
				LIST_REMOVE(&freePagesList,ChoppedPage);

				uint32 ChoppedPage_va=to_page_va(ChoppedPage);
				int ret = get_page((void*) (uint32) ChoppedPage_va);


				if(ret!=0){
					cprintf("cannot map page");
					return NULL;
				}

				 uint32 numOfchoppedblocks=PAGE_SIZE/nada_Requested_size;
				 uint32 ChoppedpageIndex = (ChoppedPage_va - dynAllocStart) / PAGE_SIZE;

					//PageBlockInfoArr updating
				     pageBlockInfoArr[ChoppedpageIndex].block_size = nada_Requested_size;
				     pageBlockInfoArr[ChoppedpageIndex].num_of_free_blocks = numOfchoppedblocks;


				 //push our new free blocks
				 uint32 choppedblock_va=ChoppedPage_va;
				 for(uint32 i=0;i< numOfchoppedblocks;i++){
					 // i have a question here (casting)
					 struct BlockElement *PushedBlock=( struct BlockElement *)choppedblock_va;
					 LIST_INSERT_TAIL(&freeBlockLists[NNLevelForBlockSize],PushedBlock );
					 choppedblock_va +=nada_Requested_size;
				 }


				 // allocating block
				 struct BlockElement *AllocatedChoppedBlock=freeBlockLists[NNLevelForBlockSize].lh_first;
				 if (AllocatedChoppedBlock != NULL) {
				 LIST_REMOVE(&freeBlockLists[NNLevelForBlockSize],AllocatedChoppedBlock);}
				 else{
					 panic("No blocks in chopped page list");
					    return NULL;
				 }

				 // Updating pageblockinfo arr after allocating the block
				  if (pageBlockInfoArr[ChoppedpageIndex].num_of_free_blocks > 0) {
				        pageBlockInfoArr[ChoppedpageIndex].num_of_free_blocks--;
				    }


				 			return(void *) AllocatedChoppedBlock;

				}


	//CASE 3 (NO FREE PAGES BUT FREE BLOCKS[BIGGER SIZE])
	else if (freeBlockLists[NNLevelForBlockSize].lh_first == NULL && freePagesList.lh_first == NULL) {
		// cprintf(" Entering CASE 3");
	    uint32 Nabil_nextlevel;
	    struct BlockElement *Case_3_block=NULL;

	    // searching for next suitable Block Size
	    for (Nabil_nextlevel = NNLevelForBlockSize + 1; Nabil_nextlevel < bil_maxi_leve; Nabil_nextlevel++) {
	        if (freeBlockLists[Nabil_nextlevel].lh_first != NULL) {
	            Case_3_block = freeBlockLists[Nabil_nextlevel].lh_first;
	            LIST_REMOVE(&freeBlockLists[Nabil_nextlevel], Case_3_block);
	            break;
	        }

	    }

	    if (Case_3_block != NULL) {
	        uint32 PageBlock_va = (uint32) Case_3_block;
            uint32 Case3_Page_index = (PageBlock_va - dynAllocStart) / PAGE_SIZE;


	        // Updating PageBlockInfoArr
	        if (pageBlockInfoArr[Case3_Page_index].num_of_free_blocks > 0)
	            pageBlockInfoArr[Case3_Page_index].num_of_free_blocks--;

	        // return
	        return (void*) Case_3_block;
	    }else{
	    	  panic("No free blocks available in any level");
	    	        return NULL;

	    }
	}


	//Case 4 (NO FREE PAGES NO FREE BLOCKS)
	else{
		// cprintf(" Entering CASE 4");
		 panic("There's NO FREE PAGES NO FREE BLOCKS");
		 return NULL;
	}
   // return NULL;
	//Comment the following line
	//panic("alloc_block() Not implemented yet");

	//TODO: [PROJECT'25.BONUS#1] DYNAMIC ALLOCATOR - block if no free block
    return NULL;
}

//===========================
// [4] FREE BLOCK:
//===========================
 void free_block(void *va)
 {
 	//==================================================================================
 	//DON'T CHANGE THESE LINES==========================================================
 	//==================================================================================
 	{
 		assert((uint32)va >= dynAllocStart && (uint32)va < dynAllocEnd);
 	}
 	//==================================================================================
 	//==================================================================================

 	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #4 free_block
 	//Your code is here

 	uint32 DeletedBlok_Size = get_block_size(va);
 	uint32 LevelOfDeletedBlock = log2_ceil1(DeletedBlok_Size) - log2_ceil1(DYN_ALLOC_MIN_BLOCK_SIZE);

 	struct BlockElement *Returned_block = (struct BlockElement *) va;
 	LIST_INSERT_TAIL(&freeBlockLists[LevelOfDeletedBlock], Returned_block);

 	uint32 Nada_Page_va = ROUNDDOWN((uint32)va, PAGE_SIZE);
 	uint32 Nada_Page_index = (Nada_Page_va - dynAllocStart) / PAGE_SIZE;

 	pageBlockInfoArr[Nada_Page_index].num_of_free_blocks++;

 	uint32 Nada_PageNumOFBLOCKS = PAGE_SIZE / DeletedBlok_Size;

 	if (pageBlockInfoArr[Nada_Page_index].num_of_free_blocks == Nada_PageNumOFBLOCKS) {

 	    uint32 Nada_Block_va = Nada_Page_va;

 	    while (Nada_Block_va < Nada_Page_va + PAGE_SIZE) {

 	        struct BlockElement *nbl_block = (struct BlockElement *) Nada_Block_va;

 	        struct BlockElement *x;
 	        LIST_FOREACH(x, &freeBlockLists[LevelOfDeletedBlock]) {
 	            if (x == nbl_block) {
 	                LIST_REMOVE(&freeBlockLists[LevelOfDeletedBlock], nbl_block);
 	                break;
 	            }
 	        }

 	        Nada_Block_va += DeletedBlok_Size;
 	    }

 	    pageBlockInfoArr[Nada_Page_index].num_of_free_blocks = 0;
 	    pageBlockInfoArr[Nada_Page_index].block_size = 0;

 	    return_page((void *)Nada_Page_va);

 	    LIST_INSERT_TAIL(&freePagesList, &pageBlockInfoArr[Nada_Page_index]);
 	}






 	//Comment the following line
 	//panic("free_block() Not implemented yet");
 }
//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//

//===========================
// [1] REALLOCATE BLOCK:
//===========================
void *realloc_block(void *va, uint32 new_size) {
	//TODO: [PROJECT'25.BONUS#2] KERNEL REALLOC - realloc_block
	//Your code is here
	//Comment the following line
	panic("realloc_block() Not implemented yet");
}
