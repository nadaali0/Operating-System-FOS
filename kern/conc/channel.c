/*
 * channel.c
 *
 *  Created on: Sep 22, 2024
 *      Author: HP
 */
#include "channel.h"
#include <kern/proc/user_environment.h>
#include <kern/cpu/sched.h>
#include <inc/string.h>
#include <inc/disk.h>

//===============================
// 1) INITIALIZE THE CHANNEL:
//===============================
// initialize its lock & queue
void init_channel(struct Channel *chan, char *name)
{
	strcpy(chan->name, name);
	init_queue(&(chan->queue));
}

//===============================
// 2) SLEEP ON A GIVEN CHANNEL:
//===============================
// Atomically release lock and sleep on chan.
// Reacquires lock when awakened.
// Ref: xv6-x86 OS code
void sleep(struct Channel *chan, struct kspinlock* lk)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.IM#5] KERNEL PROTECTION: #1 CHANNEL - sleep
	//Your code is here
	//Comment the following line
	//panic("sleep() is not implemented yet...!!");

	//if( cur == NULL){
			//panic ("sleep : no current env ");
		//}

	// hngeeb el current process
	struct Env *maya = get_cpu_proc();

	// hna  hn3ml hold llock 3lshan n7my el queue w n3ml modify
	acquire_kspinlock(&ProcessQueues.qlock);

	// hna hn3ml add process fel el queue
		enqueue (&( chan->queue ), maya);

	// hna hn3lm el process blocked
	maya->channel = (void*) chan;
	maya ->env_status = ENV_BLOCKED;


   // hn3ml release el guard lock
	 release_kspinlock(lk);

	 // hn3ml switch cpu ll process next
	 		sched();

	// hn3ml release el queue lock
	release_kspinlock(&ProcessQueues.qlock);

     acquire_kspinlock(lk);



#endif
}

//==================================================
// 3) WAKEUP ONE BLOCKED PROCESS ON A GIVEN CHANNEL:
//==================================================
// Wake up ONE process sleeping on chan.
// The qlock must be held.
// Ref: xv6-x86 OS code
// chan MUST be of type "struct Env_Queue" to hold the blocked processes
void wakeup_one(struct Channel *chan)
{
	#if USE_KHEAP
	//TODO: [PROJECT'25.IM#5] KERNEL PROTECTION: #2 CHANNEL - wakeup_one
	//Your code is here
	//Comment the following line
	//panic("wakeup_one() is not implemented yet...!!");


	// law queue empty msh h3rf a3ml wakeup
	//if(queue_size(&chan ->queue) == 0 ){
		//return ;
	//}


	 acquire_kspinlock(&ProcessQueues.qlock);
	// kda hn3ml dequeue l2awl wa7d fe el blocked
	struct Env *may = dequeue (&chan ->queue);

	// b3d kda h3mloh move ll ready queue
	may -> env_status = ENV_READY ;
	may -> channel = NULL;
	sched_insert_ready(may);

    release_kspinlock(&ProcessQueues.qlock);



#endif
}

//====================================================
// 4) WAKEUP ALL BLOCKED PROCESSES ON A GIVEN CHANNEL:
//====================================================
// Wake up all processes sleeping on chan.
// The queues lock must be held.
// Ref: xv6-x86 OS code
// chan MUST be of type "struct Env_Queue" to hold the blocked processes

void wakeup_all(struct Channel *chan)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.IM#5] KERNEL PROTECTION: #3 CHANNEL - wakeup_all
	//Your code is here
	//Comment the following line
	//panic("wakeup_all() is not implemented yet...!!");


	acquire_kspinlock(&ProcessQueues.qlock);
	// hna hn3ml dequeue kol
	// w hn7ot7om fe ready queue
	while(queue_size(&chan->queue) > 0){
		struct Env *maya = dequeue(&chan ->queue);
		maya ->env_status = ENV_READY;
		maya ->channel =NULL;
		sched_insert_ready(maya);

	}
	 release_kspinlock(&ProcessQueues.qlock);
#endif
}

