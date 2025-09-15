#include <time.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/signal.h>
#include <sys/time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#define		SEMKEY			(key_t)549351763
#define		MEMKEY			(key_t)549351763
#define		NUMFLAVORS	 	4
#define		NUMSLOTS       	100     // starting with 100 ring buffer size
#define		NUMSEMIDS	 	3       // for empty slots, full slots, and out pointer
#define		NUMDZ		 	50      // 50 dozen required for each flavor
#define		PROD		 	0       // All these three are array indices for prod, consumer, outptr 
#define		CONSUMER	 	1
#define		OUTPTR		 	2       // this makes sure the use of critical section (shared memory) is legal. Don't allow two process at the same time in the critical section

struct	donut_ring{
	int	flavor  [NUMFLAVORS]  [NUMSLOTS];
	int	outptr  [NUMFLAVORS];
};

extern int		p (int, int);       // p(semid, donut_type): decrement  
extern int		v (int, int);       // increment
extern int		semsetall (int, int, int);