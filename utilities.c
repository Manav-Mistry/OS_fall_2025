/*******************************************************
*
* utilities.c
*
* This file contains the implementations for the
* System V semaphore helper functions p(), v(),
* and semsetall().
*
*******************************************************/

#include "donuts.h"

int   p (int semidgroup, int donut_type)
{
    struct sembuf semopbuf;

    semopbuf.sem_num = donut_type;
    semopbuf.sem_op = (-1); // how does this line decrement the value from the ring buffer? Where is the connection
    semopbuf.sem_flg = 0;

    if(semop (semidgroup, &semopbuf,1) == -1){
        return (-1);
    }
    return (0);
}
    

int   v (int semidgroup, int donut_type)
{
    struct sembuf semopbuf;

    semopbuf.sem_num = donut_type;
    semopbuf.sem_op = (+1);
    semopbuf.sem_flg = 0;

    if(semop(semidgroup, &semopbuf,1) == -1){
        return (-1);
    }
    return (0);
}


int   semsetall (int semgroup, int number_in_group, int set_all_value)
{
    int i;
    union semun
    {
         int val;
         struct semid_ds *buf;
         unsigned short int *array;
    }sem_ctl_un;

    sem_ctl_un.val = set_all_value;
    for (i = 0; i < number_in_group; i++){
      if(semctl(semgroup, i, SETVAL, sem_ctl_un) == -1){
        return (-1);
      }
    }
    return (0);
}