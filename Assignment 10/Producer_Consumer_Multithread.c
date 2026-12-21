#include<stdio.h>
#include<stdlib.h>
#include<pthread.h>

typedef struct Buffer{
    int *arr;
    int capacity;
    int front;
    int rear;
    int count;
}Buffer;

Buffer *buffer;

pthread_mutex_t mutex;
pthread_cond_t not_full;
pthread_cond_t not_empty;

int *input;
int totalConsumed = 0;
long long sum = 0;
int activeProducers;

typedef struct ProducerArgs {
    int start;
    int end;
} ProducerArgs;


void initializeBuffer(int capacity){
    buffer = malloc(sizeof(Buffer));

    if (buffer->arr == NULL) {
    free(buffer);
    exit(EXIT_FAILURE);
    }
    buffer->capacity=capacity;
    buffer->arr=malloc(capacity*sizeof(int));
     if (buffer->arr == NULL) {
        exit(EXIT_FAILURE);
    }

    buffer->front=0;
    buffer->rear=-1;
    buffer->count=0;
    pthread_mutex_init(&mutex,NULL);
    pthread_cond_init(&not_full,NULL);
    pthread_cond_init(&not_empty,NULL);
}

void insert(int value){
    pthread_mutex_lock(&mutex);
    while(buffer->count==buffer->capacity){
        pthread_cond_wait(&not_full,&mutex);
    }
    buffer->rear=(buffer->rear+1)%buffer->capacity;
    buffer->arr[buffer->rear]=value;
    buffer->count++;
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);

}

int removeItem(){
    pthread_mutex_lock(&mutex);
    while (buffer->count == 0 && activeProducers > 0) {
        pthread_cond_wait(&not_empty, &mutex);
    }
    if(buffer->count==0&&activeProducers==0){
        pthread_mutex_unlock(&mutex);
        return -1;
    }
    int element=buffer->arr[buffer->front];
    buffer->front=(buffer->front+1)%buffer->capacity;
    buffer->count--;
    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&mutex);
    return element;
}

void *produce(void *arg){
    ProducerArgs *args = (ProducerArgs *)arg;
    for(int i=args->start;i<args->end;i++){
        insert(input[i]);
    }
    pthread_mutex_lock(&mutex);
    activeProducers--;
    if(activeProducers==0){
        pthread_cond_broadcast(&not_empty);
    }
    pthread_mutex_unlock(&mutex);
    return NULL;
}

void *consume(void *arg) {
    while (1) {
        int element = removeItem();
        if(element==-1){
            break;
        }
        pthread_mutex_lock(&mutex);
        totalConsumed++;
        sum+=element;
        pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

void destroy(){
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full); 
    pthread_cond_destroy(&not_empty);    
    free(buffer->arr);
    free(buffer);

}

int main() {
    int N, P, C, S;
    scanf("%d %d %d %d", &N, &P, &C, &S);

    input = malloc(N * sizeof(int));
    if (input == NULL) {
        return 1;
    }
    for (int i = 0; i < N; i++) {
        scanf("%d", &input[i]);
    }
    initializeBuffer(S);
    activeProducers = P;

    pthread_t producers[P];
    pthread_t consumers[C];
    ProducerArgs args[P];

    int chunk = N / P;
    int remainder = N % P;
    int start = 0;
    for (int i = 0; i < P; i++) {
        args[i].start = start;
        args[i].end = start + chunk;

        if (i < remainder) {
            args[i].end++;
        }

        start = args[i].end;
    }
    for (int i = 0; i < P; i++) {
        pthread_create(&producers[i], NULL, produce, &args[i]);
    }
    for (int i = 0; i < C; i++) {
        pthread_create(&consumers[i], NULL, consume, NULL);
    }
    for (int i = 0; i < P; i++) {
        pthread_join(producers[i], NULL);
    }

    for (int i = 0; i < C; i++) {
        pthread_join(consumers[i], NULL);
    }
    printf("Total elements consumed: %d\n", totalConsumed);
    printf("Sum of elements: %lld\n", sum);

    destroy();
    free(input);

    return 0;
}