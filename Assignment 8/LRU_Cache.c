#include<stdio.h>
#include<stdlib.h>
#include<string.h>

#define SIZE 1009

typedef struct Node{
    int key;
    char *data;
    struct Node *prev, *next;
} Node;



typedef struct Entry{
    int key;
    Node *node;
    struct Entry *next;
}Entry;

typedef struct LRUCache{
    int capacity, size;
    Node *head, *tail;      // head = MRU, tail = LRU
    Entry *table[SIZE];
} LRUCache;

int hash(int key);
Node* mapGet(Entry *table[],int key);
void mapPut(Entry *table[],int key,Node *node);
void mapRemove(Entry *table[],int key);


int hash(int key){
    return ((key % SIZE) + SIZE) % SIZE;
}

Node* mapGet(Entry *table[],int key){
    int index=hash(key);
    Entry *entry=table[index];
    while(entry!=NULL){
        if(entry->key==key){
            return entry->node;
        }else{
        entry=entry->next;
        }
    }
    return NULL;
}

void mapPut(Entry *table[],int key,Node *node){
    int index=hash(key);
    Entry *newEntry=(Entry*)malloc(sizeof(Entry));
    newEntry->key=key;
    newEntry->node=node;
    newEntry->next=table[index];
    table[index]=newEntry;
}

void mapRemove(Entry *table[],int key){
    int index=hash(key);
    Entry *curr=table[index];
    Entry *prev=NULL;
    while(curr!=NULL){
        if(curr->key==key){
            if(prev==NULL){
                table[index]=curr->next;
            }
            else{
                prev->next=curr->next;
            }
            free(curr);
            return;
        }else{
            prev=curr;
            curr=curr->next;
        }
    }
}

void removeNode(LRUCache *c,Node *n){
    if(n->prev!=NULL){
        n->prev->next=n->next;
    }else{
        c->head=n->next;
    }
    if(n->next!=NULL){
        n->next->prev=n->prev;
    }else{
        c->tail=n->prev;
    }
    n->prev=n->next=NULL;
}

void addFront(LRUCache *c,Node *n){
    n->next=c->head;
    n->prev=NULL;
    if(c->head!=NULL){
        c->head->prev=n;
    }
    c->head=n;
    if(c->tail==NULL){
        c->tail=n;
    }
}
LRUCache* createCache(int capacity){
    LRUCache *cache=(LRUCache*)malloc(sizeof(LRUCache));
    cache->capacity=capacity;
    cache->size=0;
    cache->head=cache->tail=NULL;
    for(int i=0;i<SIZE;i++){
        cache->table[i]=NULL;
    }
    return cache;
}
void get(LRUCache *c,int key){
    Node *n=mapGet(c->table,key);
    if(n==NULL){
        printf("null\n");
        return;
    }
    removeNode(c,n);
    addFront(c,n);
    printf("%s\n",n->data);
}

void put(LRUCache *c, int key, char *value) {
    Node *n = mapGet(c->table, key);
    if (n != NULL) {
        free(n->data);
        n->data = strdup(value);
        removeNode(c, n);
        addFront(c, n);
        return;
    }

    if (c->size == c->capacity) {
        Node *lru = c->tail;
        removeNode(c, lru);
        mapRemove(c->table, lru->key);
        free(lru->data);
        free(lru);
        c->size--;
    }

    Node *newNode = (Node*)malloc(sizeof(Node));
    newNode->key = key;
    newNode->data = strdup(value);
    addFront(c, newNode);
    mapPut(c->table, key, newNode);
    c->size++;
}



int main(){
    LRUCache *cache=NULL;
    char line[512],data[400];
    int key,cap;
     while (fgets(line, sizeof(line), stdin)) {
        if (sscanf(line, "createCache %d", &cap) == 1) {
            cache = createCache(cap);
        }
        else if (sscanf(line, "put %d %399[^\n]", &key, data) == 2) {
            put(cache, key, data);
        }
        else if (sscanf(line, "get %d", &key) == 1) {
            get(cache, key);
        }
    }
    return 0;
}