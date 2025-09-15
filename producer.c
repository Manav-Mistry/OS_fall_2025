#include "donuts.h"

int shmid, semid[3];
void sig_handler (int);

int main(int argc, char *argv[]) {
    int in_ptr [NUMFLAVORS]; // holds the index for where to put the next donut for each ring buffer  
    int serial [NUMFLAVORS]; 
    int i,j,k;
    struct donut_ring *shared_ring; 
    struct timeval randtime;

    for(i = 0; i < NUMFLAVORS; i++){
        in_ptr [i] = 0;
        serial [i] = 0;
    }

   /******** Handle all signals gracefully      **********/

   sigset_t   mask_sigs;
   
   struct sigaction new_action; // new_action is the action that is going to be defined and registered into OS
   int sigs [] = {SIGHUP, SIGINT, SIGQUIT, SIGBUS, 
                        SIGTERM, SIGSEGV, SIGFPE};
   
   int nsigs = sizeof (sigs) / sizeof (int);
   
   sigemptyset (&mask_sigs); // empty the list
   for(i=0; i< nsigs; i++)
       sigaddset (&mask_sigs, sigs [i]); // add signals in the mask_sigs list

   for(i = 0; i <  nsigs; i++){
      new_action.sa_handler = sig_handler;
      new_action.sa_mask    = mask_sigs;
      new_action.sa_flags   = 0;
      if(sigaction (sigs [i], &new_action, NULL) == -1){ // Registering new_action to OS
         perror("can't set signals: ");
         exit(1);
      }
    }

    /******** Get shared memory and attach       ************/
    if((shmid = shmget (MEMKEY, sizeof(struct donut_ring),
                        IPC_CREAT | 0600)) == -1){
        perror("shared get failed: ");
        exit(1);
    }

    if((shared_ring = shmat (shmid, NULL, 0)) == (void *)-1){
        perror("shared attach failed: ");
        sig_handler(-1);
    }

    /******** Get semaphores                   ************/
    for(i=0; i<NUMSEMIDS; i++)
        if ((semid[i] = semget (SEMKEY+i, NUMFLAVORS, 
                     IPC_CREAT | 0600)) == -1){
        perror("semaphore allocation failed: ");
        sig_handler(-1);
    }

    /******** Initialize Semaphores             ************/
    gettimeofday (&randtime, (struct timezone *)0);

    unsigned short xsub1[3];
    xsub1[0] = (ushort) randtime.tv_usec;
    xsub1[1] = (ushort)(randtime.tv_usec >> 16);
    xsub1[2] = (ushort)(getpid());
    
    j=nrand48(xsub1) & 3;

    if(semsetall (semid [PROD], NUMFLAVORS, NUMSLOTS) == -1){
        perror("semsetsall failed: ");
        sig_handler(-1);
    }
    if(semsetall (semid [CONSUMER], NUMFLAVORS, 0) == -1){
        perror("semsetsall failed: ");
        sig_handler(-1);
    }
    if(semsetall (semid [OUTPTR], NUMFLAVORS, 1) == -1){
        perror("semsetsall failed: ");
        sig_handler(-1);
    }
    

    while (1) {

        int flavor_index = nrand48(xsub1) & 3;

        p(semid[PROD], flavor_index);

        p(semid[OUTPTR], flavor_index);

        // --- CRITICAL SECTION START ---

        int slot = in_ptr[flavor_index];
        shared_ring->flavor[flavor_index][slot] = serial[flavor_index];

        in_ptr[flavor_index] = (in_ptr[flavor_index] + 1) % NUMSLOTS;
        serial[flavor_index]++;

        v(semid[OUTPTR], flavor_index);

        v(semid[CONSUMER], flavor_index);

        printf("Produced flavor %d, serial %d\n", flavor_index, serial[flavor_index]-1);
        fflush(stdout); // Makes sure the output appears immediately

    }
    
    return 0;

} 


void sig_handler(int sig)
{
    int i;

    printf("In signal handler with signal # %d\n",sig);

    if(shmctl(shmid, IPC_RMID, 0) == -1){
        perror("handler failed shm RMID: ");
    }
    for(i = 0; i < NUMSEMIDS; i++){
      if(semctl (semid[i], 0, IPC_RMID) == -1){
        perror("handler failed sem RMID: ");
      }
    }
    exit(5);
}