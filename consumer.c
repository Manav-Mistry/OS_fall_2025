#include "donuts.h"
#include <sys/time.h>

int shmid, semid[3];
struct donut {
    int flavor_index;
    int serial_num;
};

void log_results(struct donut dozen_collection[], int dozen_num) {
    // 1. Create a unique filename using the process ID (PID)
    char filename[100];
    sprintf(filename, "consumer_%d.log", getpid());

    // 2. Open the file in "append" mode
    FILE *log_file = fopen(filename, "a");
    if (log_file == NULL) {
        perror("Failed to open log file");
        return; // Can't log, so just return
    }

    // 3. Get and format the current time with milliseconds
    struct timeval now;
    gettimeofday(&now, NULL);
    char time_buf[100];
    strftime(time_buf, sizeof(time_buf), "%H:%M:%S", localtime(&now.tv_sec));
    char full_timestamp[100];
    snprintf(full_timestamp, 100, "%s.%03ld", time_buf, now.tv_usec / 1000);

    // 4. Write the log entry header
    fprintf(log_file, "\nconsumer process PID: %d\n", getpid());
    fprintf(log_file, "The following table:\n");
    fprintf(log_file, "\"plain\",\"jelly\",\"coconut\",\"honey-dip\"\n");

    // 5. Loop to print the donut serials in the correct table columns
    int donuts_printed = 0;
    for (int row = 0; donuts_printed < 12; ++row) {
        // Loop through each flavor (column) for the current row
        for (int f = 0; f < NUMFLAVORS; ++f) {
            int serial_to_print = -1;
            int donuts_of_this_flavor_found = 0;

            // Find the 'row'-th donut of flavor 'f' in our collection
            for (int d = 0; d < 12; ++d) {
                if (dozen_collection[d].flavor_index == f) {
                    if (donuts_of_this_flavor_found == row) {
                        serial_to_print = dozen_collection[d].serial_num;
                        donuts_printed++;
                        break;
                    }
                    donuts_of_this_flavor_found++;
                }
            }

            // Print the serial number or an empty space, followed by a comma
            if (serial_to_print != -1) {
                fprintf(log_file, "\"%d\",", serial_to_print);
            } else {
                fprintf(log_file, ",");
            }
        }
        fprintf(log_file, "\n"); // End of the table row
    }

    // 6. Write the log entry footer
    fprintf(log_file, "\ntime: %s dozen #: %d\n", full_timestamp, dozen_num);

    // 7. Close the file
    fclose(log_file);
}

// get and attach the shared memory location
int main(int argc, char *argv[]) {
    int i, j;
    struct donut_ring *shared_ring;
    struct timeval randtime;
    // below is for the logging purpose

    if((shmid = shmget (MEMKEY, sizeof(struct donut_ring), 0600)) == -1){
        perror("shared get failed: ");
        exit(1);
    }

    if((shared_ring = shmat (shmid, NULL, 0)) == (void *)-1){
        perror("shared attach failed: ");
        exit(1);
    }

    // get the semaphores 
    for(int i=0; i<NUMSEMIDS; i++)
        if ((semid[i] = semget (SEMKEY+i, NUMFLAVORS, 0600)) == -1){
        perror("semaphore allocation failed: ");
        exit(1);
    }
    
    gettimeofday(&randtime, NULL);
    unsigned short xsub1[3];
    xsub1[0] = (ushort) randtime.tv_usec;
    xsub1[1] = (ushort)(randtime.tv_usec >> 16);
    xsub1[2] = (ushort)(getpid());

    struct donut dozen_collection[12];

    // run n syncronous while loops for n consumer
    for( i=0; i<NUMDZ; i++) {

        for( j=0; j<12; j++) {
            int flavor_index = nrand48(xsub1) & 3;

            p(semid[CONSUMER], flavor_index);

            p(semid[OUTPTR], flavor_index);

            // CRITICAL SECTION
            int out_index = shared_ring->outptr[flavor_index];
            int donut_serial = shared_ring->flavor[flavor_index][out_index];
            
            dozen_collection[j].flavor_index = flavor_index;
            dozen_collection[j].serial_num = donut_serial;

            shared_ring->outptr[flavor_index] = (out_index + 1) % NUMSLOTS;
            // CRITICAL SECTION ENDS

            v(semid[OUTPTR], flavor_index);

            v(semid[PROD], flavor_index);

        }
        // log donut_collection into spearate files for each consumer 
        log_results(dozen_collection, i + 1);
    }

    return 0;
}