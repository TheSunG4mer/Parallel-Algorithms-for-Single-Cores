#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>

#define idata unsigned long
#define TESTING 0
#define DEBUG 0

int script_pid=0;
size_t n=0;
sigset_t sigmask;

void handler(int sig) {
}

struct listnode *array_of_nodes;


struct listnode {
    idata val;
    struct listnode *next;
    idata rank;
};

void generate_random_linked_list(struct listnode *array_of_nodes, idata size) {
    if (size <= 4) {
        fprintf(stderr, "Size must be greater than 4.\n");
        exit(EXIT_FAILURE);
    }

    idata* temp_array = (idata*) malloc(size * sizeof(idata));
    if (temp_array == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }
    for (idata i = 0; i < size; i++) {
        temp_array[i] = i;
    }

    for (idata i = size - 2; i > 1; i--) {
        idata j = (rand() % (i - 1)) + 1; // Generate a random index from 1 to i
        idata temp = temp_array[i];
        temp_array[i] = temp_array[j];
        temp_array[j] = temp;
    }

    
    // Initialize the array of nodes
    struct listnode *current = &array_of_nodes[0];
    for (idata i = 0; i < size - 1; i++) {
        current->val = i;
        current->next = &array_of_nodes[temp_array[i+1]];
        current->rank = 0;
        current = current->next;
    }
    array_of_nodes[size - 1].val = size-1;
    array_of_nodes[size - 1].next = NULL;
    array_of_nodes[size - 1].rank = 0;
    

    if (DEBUG){
        printf("Initial linked list after shuffling:\n");
        for (idata i = 0; i < size; i++) {
            printf("Node value: %lu, Rank: %lu\n", array_of_nodes[i].val, array_of_nodes[i].rank);
        }
        printf("\n");
    }
    free(temp_array);
}

int check_rank(struct listnode *head) {
    idata rank = 0;
    struct listnode *current = head;
    while (current != NULL) {
        if (current->rank != rank) {
            printf("Node with value %lu has incorrect rank %lu, expected %lu\n", current->val, current->rank, rank);
            return 0; // Rank is incorrect
        }
        current = current->next;
        rank++;
    }
    return 1; // All ranks are correct
}

void print_linked_list(struct listnode *head) {
    struct listnode *current = head;
    while (current != NULL) {
        printf("Node value: %lu, Rank: %lu\n", current->val, current->rank);
        current = current->next;
    }
}

void print_array_of_nodes(struct listnode *array_of_nodes, idata size) {
    for (idata i = 0; i < size; i++) {
        printf("Node value: %lu, Rank: %lu\n", array_of_nodes[i].val, array_of_nodes[i].rank);
    }
}

void reset_ranks(struct listnode *head) {
    struct listnode *current = head;
    while (current != NULL) {
        current->rank = 0;
        current = current->next;
    }
}


void naive_list_rank(int k) {
    struct listnode *head = &array_of_nodes[0];
    struct listnode *current = head;
    idata rank = 0;
    while (current != NULL) {
        current->rank = rank;
        current = current->next;
        rank++;
    }
}

void bundled_list_rank(int k) {
    struct listnode *head = &array_of_nodes[0];
    struct listnode **current_nodes = (struct listnode**) malloc(k * sizeof(struct listnode *));
    if (current_nodes == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }
    
    current_nodes[0] = head;
    for (int i = 1; i < k; i++) {
        idata idx;
        while (1) {
            idx = (rand() % (n-2)) + 1;
            if (head[idx].rank == 0) { // Ensure the node is not already assigned to another thread and is not the tail
                current_nodes[i] = &head[idx];
                break;
            }
        }
        if (DEBUG) printf("Thread %d starting at index %lu\n", i, idx);
        current_nodes[i]->rank = i; // Mark as starting node for this thread
    }
    head[n-1].rank = -1; // Mark the tail node with a special rank to indicate it is the end of the list
    struct listnode ** array_of_arrays_of_nodes = (struct listnode**) malloc(k * sizeof(struct listnode *));
    idata *ranks = (idata*) malloc(k * sizeof(idata));
    if (array_of_arrays_of_nodes == NULL || ranks == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < k; i++) {
        array_of_arrays_of_nodes[i] = (struct listnode*) malloc(n * sizeof(struct listnode));
        if (array_of_arrays_of_nodes[i] == NULL) {
            fprintf(stderr, "Memory allocation failed.\n");
            exit(EXIT_FAILURE);
        }
        array_of_arrays_of_nodes[i][0] = *current_nodes[i];
        ranks[i] = 2;
        current_nodes[i] = current_nodes[i]->next;
        array_of_arrays_of_nodes[i][1] = *current_nodes[i];
    }
    long continue_looping = ((1L) << k) - 1;
    while (continue_looping) {
        for (int i = 0; i < k; i++) {
            if (DEBUG){
                printf("Thread %d traversing. Current node value: %lu, Rank: %lu\n", i, current_nodes[i]->val, current_nodes[i]->rank);
            }
            if (current_nodes[i]->rank == 0){
                current_nodes[i] = current_nodes[i]->next;
                array_of_arrays_of_nodes[i][ranks[i]] = *current_nodes[i];
                ranks[i]++;
            } else {
                continue_looping &= ~(1L << i); // Clear the bit for this thread
            }
        }
    }
    if (DEBUG) { 
        for (int i = 0; i < k; i++) {
            printf("Thread %d finished. Number of nodes traversed: %lu\n", i, ranks[i]);
        }
    }
    idata *next_thread = (idata*) malloc(k * sizeof(idata));
    if (next_thread == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < k; i++) {
        next_thread[i] = array_of_arrays_of_nodes[i][ranks[i]-1].rank;
        if (DEBUG) {
            printf("Thread %d will pass to thread %lu\n", i, next_thread[i]);
            print_array_of_nodes(array_of_arrays_of_nodes[i], ranks[i]);
        }
    }

    // Update the ranks of the nodes in the original list
    idata total_rank = 0;
    int current_thread = 0;
    struct listnode *last_node = head;
    if (DEBUG){printf("%d threads finished. Updating ranks...\n", k);}
    for (int i = 0; i < k; i++) {
        if (DEBUG) printf("Thread %d updating ranks. %lu updates to perform\n", i, ranks[current_thread] - 1);
        for (idata j = 0; j < ranks[current_thread]-1; j++) {
            head[total_rank] = array_of_arrays_of_nodes[current_thread][j]; // Update the node in the original list with the node from the array of nodes for this thread
            head[total_rank].rank = total_rank; // Update the rank of the node in the original list
            last_node -> next = &head[total_rank]; // Update the next pointer of the last node to point to the current node in the original list
            last_node = &head[total_rank]; // Update the last node to be the current node in the original list
            // array_of_arrays_of_nodes[current_thread][j].next -> rank = total_rank;
            total_rank++;
            if (DEBUG) printf("Thread %d, Node value: %lu, Rank: %lu\n", current_thread, array_of_arrays_of_nodes[current_thread][j].val, array_of_arrays_of_nodes[current_thread][j].rank);
        }
        if (DEBUG) printf("Thread %d finished updating ranks.\n", current_thread);
        current_thread = next_thread[current_thread];
    }
    head[n-1].rank = total_rank; // Update the rank of the tail node
    // Free allocated memory
    for (int i = 0; i < k; i++) {
        free(array_of_arrays_of_nodes[i]);
    }
    free(array_of_arrays_of_nodes);
    free(ranks);
    free(current_nodes);
}


void test(const char *msg, void (*f)(int),int k){
    printf("running %s \n",msg);
    kill(script_pid, SIGUSR1);
    sigsuspend(&sigmask);
    sleep(1);
    clock_t start = clock();
    f(k);
    clock_t end = clock();
    double naive_time = ((double)(end - start)) / CLOCKS_PER_SEC;
    printf("%s took %f seconds.\n", msg, naive_time);

    if (TESTING){
        printf("Checking ranks...\n");
        if (check_rank(&array_of_nodes[0])) {
            printf("Ranks are correct.\n");
        } else {
            printf("Ranks are incorrect.\n");
        }
    }
}



int main(int argc, char const *argv[])
{
    if (argc != 5)  { 
        fprintf(stderr,"Enter the size of the array in log scale and a random seed, number of CPUs and a  pid.\n");
        return -1;
    }   

    srand(atol(argv[2]));


    int k = atol(argv[3]);

    script_pid = atol(argv[4]);
    signal(SIGUSR1, handler);
    sigemptyset(&sigmask);




    unsigned int lsize = atol(argv[1]);
    if (lsize > 33) {
        fprintf(stderr,"Enter a valid size.\n");
        return -1;
    }

    n = (1L)<<lsize;

    
    printf("Generating random linked list of size %lu...\n", n);
    array_of_nodes = malloc(n * sizeof(struct listnode));
    if (array_of_nodes == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        return EXIT_FAILURE;
    }

    generate_random_linked_list(array_of_nodes, n);


#ifdef naiveLR
    test("naive list rank",naive_list_rank,1);
#endif
    
#ifdef bundledLR
    test("bundled test",bundled_list_rank,k);
#endif

    return 0;
}
