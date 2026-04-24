// Kernel-level Semaphore

#include "inc/types.h"
#include "inc/x86.h"
#include "inc/memlayout.h"
#include "inc/mmu.h"
#include "inc/environment_definitions.h"
#include "inc/assert.h"
#include "inc/string.h"
#include "ksemaphore.h"
#include "channel.h"
#include "../cpu/cpu.h"
#include "../proc/user_environment.h"
#include "../cpu/sched.h"


void init_ksemaphore(struct ksemaphore *ksem, int value, char *name)
{
	init_channel(&(ksem->chan), "ksemaphore channel");
	init_kspinlock(&(ksem->lk), "lock of ksemaphore");
	strcpy(ksem->name, name);
	ksem->count = value;
}

void wait_ksemaphore(struct ksemaphore *ksem)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.IM#5] KERNEL PROTECTION: #6 SEMAPHORE - wait_ksemaphore
	//Your code is here
	//Comment the following line
	//panic("wait_ksemaphore() is not implemented yet...!!");

	// hn3ml acquire internal spinlock 3lshan protect counter
     acquire_kspinlock(&ksem->lk);

	//hn3ml acquire decrement semaphore count
     ksem->count--;

     // law el count < 0 hn3ml block ll process
     if( ksem -> count < 0){
    	 sleep(&ksem ->chan , &ksem ->lk);
     }

     // hn3ml release spinlock
     release_kspinlock(&ksem->lk);



#endif

}

void signal_ksemaphore(struct ksemaphore *ksem)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.IM#5] KERNEL PROTECTION: #7 SEMAPHORE - signal_ksemaphore
	//Your code is here
	//Comment the following line
	//panic("signal_ksemaphore() is not implemented yet...!!");

	//hn3ml acquire internal spinlock
	acquire_kspinlock(&ksem ->lk);

	//hn3ml increment ll counter
	ksem->count++;

	// law count <= 0 kda lsa fe processes waiting  and wake one
	if(ksem->count <= 0){
		// hn3ml hold processqueue.qlock w hn3ml wakeup first blocked
		//acquire_kspinlock(&ProcessQueues.qlock);
		wakeup_one(&ksem->chan);

	}
	// hn3ml release internal spinlock
	release_kspinlock(&ksem ->lk);

#endif

}


