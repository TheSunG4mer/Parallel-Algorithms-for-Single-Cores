#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

#include "../comparch_time.h"

#define idata long
#define DATSHIFT (8*sizeof(idata)-1)

#ifdef HIGH_LAT
#define IDX(I) (((I)*19009) & mask)
#else
#define IDX(I) (I)
#endif

idata *A,*B,*C;
size_t size;
size_t mask;
sigset_t sigmask;

int stats = 0;
int debug = 0;
int writeoutput = 0;
int testall = 0;
int script_pid=0;



void handler(int sig) {
}




/*
void chunkymerge(idata *A, idata *B, idata *C, size_t size, size_t *chunkA, size_t *chunkB, size_t chunkNum){
}
*/

// if A)[i-1] < v < A[i] returns i. returns 0 when v is smaller than A[0]
// and size when v is larger than A[size-1] returns size;
// if we have A[i] = ... = A[j]  = v returns i.
size_t leftbinarysearch(idata *A, size_t size, idata v) {
    size_t l=0, r=size;
    if (size == 0) return 0;
    if (v < A[IDX(0)]) return 0;
    if (v > A[IDX(size-1)]) return size;
    while (l < r-1) {
        size_t m=(l+r)/2;
        if (A[IDX(m)] < v) {
            l=m;
        } else if (A[IDX(m)] > v) {
            r=m;
        } else {
            r=m;
        }
    }
    return r;
}

// if A[i-1] < v < A[i] returns i. returns 0 when v is smaller than A[0]
// and size when v is larger than A[size-1] returns size;
// if we have A[i] = ... = A[j]  = v returns j+1.
size_t rightbinarysearch(idata *A, size_t size, idata v) {
    size_t l=0, r=size;
    if (size == 0) return 0;
    if (v < A[IDX(0)]) return 0;
    if (v > A[IDX(size-1)]) return size;
    while (l < r-1) {
        size_t m=(l+r)/2;
        if (A[IDX(m)] < v) {
            l=m;
        } else if (A[IDX(m)] > v) {
            r=m;
        } else {
            l=m;
        }
    }
    return r;
}

// returns the index "i" in the A; exclusive.
// such that the first "i" elements in A and "k-i" elements
// in B are the k smallest values in A and B.
// We assume 0 < k <= size
size_t selection(size_t k){
    size_t l,r; 
    if (k<=size) {
        l=0;
        r=k ;
    } else {
        l=k-size;
        r=size;
    }
    while (l < r) {
        size_t m = (l+r)/2;
        if (m == 0) {
            if (A[IDX(0)] > B[IDX(k-1)]) return 0;
            else return 1;
        }
        if (m >= k) {
            if (A[IDX(k)] > B[IDX(0)]) return k-1;
            else return k;
        }
        if (m == size-1) {
            if (A[IDX(size-1)] > B[IDX(k-size)]) return size-1;
            else return size;
        }
        if ((A[IDX(m-1)] <= B[IDX(k-m)]) && (B[IDX(k-m-1)] <= A[IDX(m)])) return m;
        else if (A[IDX(m)] < B[IDX(k-m-1)]) l = m+1;
        else if (B[IDX(k-m)] < A[IDX(m-1)]) r = m;
    }
    return l;
}

void merge2(int k) {
    size_t a=0,b=0,c=0,gap=20;

    while ((a<size-gap) && (b<size-gap)){
        for (int i=0 ; i<gap ; i++){
            if (B[IDX(b)] < A[IDX(a)]) {
                C[c]=B[IDX(b)];
                b++;
            } else {
                C[c]=A[IDX(a)];
                a++;
            }
            c++;
        }
    }
    while (c <2*size) {
        if (a<size) {
            if (b<size && B[IDX(b)]<A[IDX(a)]) {
                C[c] = B[IDX(b)];
                b++;
            } else {
                C[c]=A[IDX(a)];
                a++;
            }
        } else {
            C[c] = B[IDX(b)];
            b++;
        }
        c++;
    }
}

void predmerge(int k) {
    long a=0,b=0,c=0,gap=20;
    while (a<size-gap && b<size-gap){
        for (int i=0 ; i<gap ; i++){
            idata flag = (B[IDX(b)]-A[IDX(a)])>>DATSHIFT;
            // B[b] => A[b] : flag = 0.
            // else         : flag = -1 
            C[c] = (B[IDX(b)]&flag) + (A[IDX(a)]&(~flag));  
            b=b-flag;
            a=a-(~flag);
            c++;
        }
    }  // The left overs we merge the normal way.
    while (c <2*size) {
        if (a<size) {
            if (b<size && B[IDX(b)]<A[IDX(a)]) {
                C[c] = B[IDX(b)];
                b++;
            } else {
                C[c]=A[IDX(a)];
                a++;
            }
        } else {
            C[c] = B[IDX(b)];
            b++;
        }
        c++;
    }
}

void printResult(idata *C,size_t n);

// k way merge via selection.
// we assume size is divisible by k so k should be a power of 2. 
void multiMerge(int k){
    //Buffer for A and B.
    idata *buffa = malloc(sizeof(idata)*(k+1));
    idata *buffb = malloc(sizeof(idata)*(k+1));
    // A, B, C indices. Indexed from 1. 0 index not used
    size_t *ai = malloc(sizeof(size_t)*(k+1));
    size_t *bi = malloc(sizeof(size_t)*(k+1));
    size_t *ci = malloc(sizeof(size_t)*(k+1));
    // The boundary of the chunks in the A array. Indexed from 1. achunks[0] is unused
    // achunks[i] is the boundary of the i-th chunks. exclusive index.
    size_t *achunks = malloc(sizeof(size_t)*(k+1));
    size_t *bchunks = malloc(sizeof(size_t)*(k+1));
    size_t chunksize=2*size/k;
    idata *flags = malloc(sizeof(idata)*(k+1));
    long gap=20;

    // selection with chunks of size size/kivide into chunks of size 
    achunks[0] = 0;
    bchunks[0] = 0;
    ai[0]=0;
    bi[0]=0;
    ci[0]=0; 
    for (int i=1 ; i<=k ; i++) {
        achunks[i] = selection(i*chunksize);
        bchunks[i] = i*chunksize-achunks[i];
        ci[i] = (i-1)*chunksize;
        ai[i] = achunks[i-1];
        bi[i] = bchunks[i-1];
    }
    achunks[k] = size;
    bchunks[k] = size;

    if (debug>0) {
        printf("Chunksize: %ld \n",chunksize);
        for (int i=0 ; i<=k ; i++) {
            printf("achunks[%d] = %ld \n",i,achunks[i]);
            printf("bchunks[%d] = %ld \n",i,bchunks[i]);
            printf("ai[%d] = %ld \n",i,ai[i]);
            printf("bi[%d] = %ld \n",i,bi[i]);
            printf("A[achunks[%d]] = %ld \n",i,A[IDX(achunks[i])]);
            printf("B[bchunks[%d]] = %ld \n",i,B[IDX(bchunks[i])]);
        }
    }

    /* Gap based progress.
    */
    while (1) {
        long i=0;
        // Check if we are close to any boundaries
        for (i=1 ; i<=k ; i++)  {
            if (ai[i]>achunks[i]-gap || bi[i]>bchunks[i]-gap) goto normalmerge;
        }
        // Do gap steps in parallel.
        // first copy to buffers.
        for (int g=0 ; g<gap ; g++){
#ifdef NOASM
            for (i=1 ; i<=k ; i++) {
                buffa[i] = A[IDX(ai[i])];
                buffb[i] = B[IDX(bi[i])];
            }
            for (i=1; i<=k ; i++) {
                flags[i] = (buffb[i]-buffa[i])>>DATSHIFT;
                // B[b] => A[b] : flag = 0.
                // else         : flag = -1 
                C[ci[i]] = (buffb[i]&flags[i]) + (buffa[i]&(~flags[i]));  
                bi[i]-=flags[i];
                ai[i]-=(~flags[i]);
                ci[i]++;
            }
#else 
#ifdef NOPRED            
            for (i=1 ; i<=k ; i++) {
                buffa[i] = A[IDX(ai[i])];
                buffb[i] = B[IDX(bi[i])];
            }
            for (i=1; i<=k ; i++) {
                if (B[IDX(bi[i])] < A[IDX(ai[i])]){
                    C[ci[i]] = B[IDX(bi[i])];
                    bi[i]++;
                } else {
                    C[ci[i]] = A[IDX(ai[i])];
                    ai[i]++;
                }
                ci[i]++;
            }
#else
            for (i=1 ; i<=k ; i++) {
                asm volatile(" "
                        "movq %[bi],%%r10                 \n\t"
                        "incq %%r10                       \n\t"
                        "cmpq %[Bi],%[Ai]                \n\t"
                        "cmovb %[Ai],%[Ci]             \n\t"
                        "cmovge %[Bi],%[Ci]             \n\t"
                        "cmovge  %%r10,%[bi]              \n\t"
                        "adcq $0,%[ai]                   \n\t":
                        [Ci] "+r" (C[ci[i]]),           
                            [ai] "+r" (ai[i]), [bi] "+r" (bi[i])  
                         : [Ai] "r" (A[IDX(ai[i])]),        
                           [Bi] "rm" (B[IDX(bi[i])]):"cc","r10");
                ci[i]++;
            }
#endif
#endif
        }
    }



normalmerge:
    long leftovers=0;
    long estimate=0;
    //getchar();
    if (stats) { 
        for (int i=1 ; i<=k ; i++) {
            estimate +=i*chunksize-ci[i];
            printf("Chunk %d: %ld until %ld \n",i,ci[i],i*chunksize);
            printf("ai[%d] =  %ld \n",i,ai[i]);
            printf("bi[%d] =  %ld \n",i,bi[i]);
            printf("achunks[%d] = %ld \n",i,achunks[i]);
            printf("bchunks[%d] = %ld \n",i,bchunks[i]);
        }
        printf("estimated: %ld \n",estimate);
    }
    // Normal merge. ignore the chunks.
    for (int i=1 ; i<=k ; i++) { 
        if (debug >= 2){ 
            printf("iteration %d \n",i);
            printResult(C,2*size);
        }
        while (ci[i] < i*chunksize) {
            leftovers++;
            if (ai[i]<achunks[i]) {
                if (bi[i]<bchunks[i] && B[IDX(bi[i])]<A[IDX(ai[i])]) {
                    C[ci[i]] = B[IDX(bi[i])];
                    bi[i]++;
                    ci[i]++;
                } else {
                    C[ci[i]] = A[IDX(ai[i])];
                    ai[i]++;
                    ci[i]++;
                }
            } else {
                C[ci[i]] = B[IDX(bi[i])];
                bi[i]++;
                ci[i]++;
            }
        }
    }

    if (stats)  {
        printf("%ld merged. Ratio: %ld, diff %ld \n",leftovers,2*size/leftovers,2*size-leftovers);
    }
}

// size is the size of each array. 2size is the final merge size
void dualMerge() {
    long a1=0,b1=0;
    long c1=0,c2=size;
    long as=selection(size);
    long bs=size-as;
    long a2=as;
    long b2=bs;
    long gap=20;

    // we can make gap progress on every side. 
    while ((a1<as-gap) && (b1<bs-gap) && (a2<size-gap) && (b2<size-gap)){
        for (int i=0 ; i<gap ; i++){
            idata flag1 = (B[IDX(b1)]-A[IDX(a1)])>>DATSHIFT;
            // B[b] => A[b] : flag = 0.
            // else         : flag = -1 
            C[c1] = (B[IDX(b1)]&flag1) + (A[IDX(a1)]&(~flag1));  
            b1=b1-flag1;
            a1=a1-(~flag1);
            c1++;
            idata flag2 = (B[IDX(b2)]-A[IDX(a2)])>>DATSHIFT;
            // B[b] => A[b] : flag = 0.
            // else         : flag = -1 
            C[c2] = (B[IDX(b2)]&flag2) + (A[IDX(a2)]&(~flag2));  
            b2=b2-flag2;
            a2=a2-(~flag2);
            c2++;
        }
    }  // The left overs we merge the normal way.
    while (c1 <size) {
        if (a1<as) {
            if ( (b1<bs) && (B[IDX(b1)] < A[IDX(a1)])) {
                C[c1] = B[IDX(b1)];
                b1++;
            } else {
                C[c1]=A[IDX(a1)];
                a1++;
            }
        } else {
            C[c1] = B[IDX(b1)];
            b1++;
        }
        c1++;
    }
    while (c2 <2*size) {
        if (a2<size) {
            if ( b2<size && (B[IDX(b2)] < A[IDX(a2)])) {
                C[c2] = B[IDX(b2)];
                b2++;
            } else {
                C[c2]=A[IDX(a2)];
                a2++;
            }
        } else {
            C[c2] = B[IDX(b2)];
            b2++;
        }
        c2++;
    }
}

// size is the size of each array. 2size is the final merge size
void merge(int k) {
    size_t a=0,b=0;
    for (size_t i=0 ; i<2*size ; i++){
        if (a<size) {
            if (b<size && B[IDX(b)] < A[IDX(a)] ) {
                C[i] = B[IDX(b)];
                b++;
            } else {
                C[i]=A[IDX(a)];
                a++;
            }
        } else {
            C[i] = B[IDX(b)];
            b++;
        }
    }
}

void sumtest(int k) {
    for (size_t i=0; i<size ; i++) {
        C[2*i]=A[IDX(i)];
        C[2*i+1]=B[IDX(i)];
    }
}

void printarr(idata *A,size_t size){
    for (size_t i=0 ; i<size ; i++){
        printf("%ld ",A[IDX(i)]);
    }
    printf("\n");
}

void writetofile(char *filename,idata *A,size_t size){
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        perror("fopen");
        return;
    }
    for (size_t i = 0; i < size; i++) {
        fprintf(f, "%ld\n", A[IDX(i)]);
    }
    fclose(f);
}

void writeResulttofile(const char *filename,idata *A,size_t size){
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        perror("fopen");
        return;
    }
    for (size_t i = 0; i < size; i++) {
        fprintf(f, "%ld\n", C[i]);
    }
    fclose(f);
}

void printResult(idata *C,size_t size){
    for (size_t i=0 ; i<size ; i++){
        printf("%ld ",C[i]);
    }
    printf("\n");
}

// Comparison function for qsort
int cmp_long(const void *a, const void *b) {
    long x = *(const long *)a;
    long y = *(const long *)b;

    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

int testResult(){
    size_t a=0,b=0,c=0;
    while (c <2*size) {
        if (a<size) {
            if (b<size && B[IDX(b)]<A[IDX(a)]) {
                if (C[c] != B[IDX(b)]) return -1;
                b++;
            } else {
                if (C[c] != A[IDX(a)]) return -1;
                a++;
            }
        } else {
            if (C[c] != B[IDX(b)]) return -1;
            b++;
        }
        c++;
    }
    return 0;
}

void test(const char *msg, void f(),int k){
    printf("\n\n\n%s benchmark starts soon.\n",msg);
    // Message the calling script.
    kill(script_pid, SIGUSR1);
    // Suspend. 
    sigsuspend(&sigmask);
    // sleep 1 second for the perf to start. Just for safety.
    sleep(1);
    startTimer();
    f(k);
    if (debug >= 2) printResult(C,2*size);
    printf("Took: %.2f millis.\n",stopTimer());
/*
    printf("Press a key to clean up.\n");
    getchar();
    if (testall){
        if (testResult() == 0){
            printf("%s passed the sortedness test.\n",msg);
        } else {
            printf("%s FAILED the sortedness test.\n",msg);
        }
    }
    */
    if (writeoutput) writeResulttofile(msg,C,2*size);
    if (testall){
        for (long i=0; i<2*size ; i++){
            C[i]=0;
        }
    }
}



int main(int argc, char **argv){
    if (argc != 5)  { 
        fprintf(stderr,"Enter the size of the array in log scale and a random seed, the value k and PID of the test script.\n");
        return -1;
    }   

    srand(atol(argv[2]));
    int kway = atol(argv[3]);
    script_pid = atol(argv[4]);

    signal(SIGUSR1, handler);
    sigemptyset(&sigmask);



    unsigned int lsize = atol(argv[1]);
    if (lsize > 33) {
        fprintf(stderr,"Enter a valid size.\n");
        return -1;
    }
    size_t n = (1L)<<lsize;
    size = n;
    mask = size-1;

    A = (idata *)malloc(sizeof(idata)*n);
    B = (idata *)malloc(sizeof(idata)*n);
    C = (idata *)malloc(sizeof(idata)*(n+1)*2);

    // Fill array with random values
    for (long i = 0; i <2*size; i++) {
        C[i] = rand();
    }

    // Sort the arrays
    qsort(C, size, sizeof(long), cmp_long);
    qsort(C+size, size, sizeof(long), cmp_long);

    for (long i=0 ; i<size ; i++) {
        A[IDX(i)]=C[i];
        B[IDX(i)]=C[i+size];
    }


    /*
    // flip a coin for every entry to put in A or B
    size_t ai=0,bi=0,i=0;
    while ( (ai<n) && (bi<n)) {
        long r = rand();
        for (int j=0 ; j<32 ; j++) {
            if (ai >= n) break;
            if (bi >= n) break;
            if ( (r & 1) == 0) {
                A[IDX(ai)] = i;
                ai++;
            } else {
                B[IDX(bi)] = i;
                bi++;
            }
            r = r>>1;
            C[i] = 0;
            i++;
        }
    }
    while (ai<n) {
        A[IDX(ai)] = i;
        C[i] = 0;
        i++;
        ai++;
    }
    while (bi<n) {
        B[IDX(bi)] = i;
        C[i] = 0;
        i++;
        bi++;
    }
*/
    /*
    // very predictable distribution.
    for (size_t i=0 ; i<n ; i++) { 
        A[IDX(i)] = i;
        B[IDX(i+n)] = i+n;
        C[2*i] = i;
        C[2*i+1] = i;
    }
    */

    /*
    // Ver balanced data generation.
    for (size_t i=1; i<n ; i++) {
        long r = rand();
        A[IDX(i)] = i*60 + (r&15);
        r=r>>8;
        B[IDX(i)] = i*60+ (r&15);
    }

    for (size_t i=0; i<2*n ; i++){
        C[i]=-1;
    }
    */



    if (debug >= 2) {
        printarr(A,n);
        printarr(B,n);
        writetofile("A",A,n);
        writetofile("B",B,n);
    }
    if (writeoutput)  {
        writetofile("A",A,n);
        writetofile("B",B,n);
    }


#ifdef MultiM
    test("multiMerge",multiMerge,kway);
#endif

#ifdef NorM
    test("normalMerge",merge2,4);
#endif

    //test("sum-test",sumtest,kway);

#ifdef PredM
    test("predMerge",predmerge,4);
#endif


#ifdef DualM
    test("dualMerge",dualMerge,4);
#endif

}
