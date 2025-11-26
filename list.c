#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "list.h"

// Allocate a new list
list_t *list_alloc() { 
    list_t* list = (list_t*)malloc(sizeof(list_t));
    if (!list) {
        fprintf(stderr, "Error: Failed to allocate list\n");
        exit(1);
    }
    list->head = NULL;
    return list; 
}

// Allocate a new node
node_t *node_alloc(block_t *blk) {   
    if (!blk) return NULL;
    node_t* node = malloc(sizeof(node_t));
    if (!node) {
        fprintf(stderr, "Error: Failed to allocate node\n");
        exit(1);
    }
    node->blk = blk;
    node->next = NULL;
    return node; 
}

// Free entire list including all nodes and blocks
void list_free(list_t *l){
    if (!l) return;
    node_t *curr = l->head;
    while(curr) {
        node_t *next = curr->next;
        if(curr->blk) free(curr->blk);
        free(curr);
        curr = next;
    }
    free(l);
}

// Free a single node
void node_free(node_t *node){
    if (!node) return;
    if (node->blk) free(node->blk);
    free(node);
}

// Add block to back
void list_add_to_back(list_t *l, block_t *blk){  
    if (!l || !blk) return;
    node_t* newNode = node_alloc(blk);
    if(!l->head){
        l->head = newNode;
        return;
    }
    node_t *curr = l->head;
    while(curr->next) curr = curr->next;
    curr->next = newNode;
}

// Add block to front
void list_add_to_front(list_t *l, block_t *blk){  
    if (!l || !blk) return;
    node_t* newNode = node_alloc(blk);
    newNode->next = l->head;
    l->head = newNode;
}

// Add ascending by start address
void list_add_ascending_by_address(list_t *l, block_t *blk){
    if(!l || !blk) return;
    node_t *newNode = node_alloc(blk);
    if(!l->head || blk->start < l->head->blk->start){
        newNode->next = l->head;
        l->head = newNode;
        return;
    }
    node_t *curr = l->head;
    while(curr->next && curr->next->blk->start < blk->start)
        curr = curr->next;
    newNode->next = curr->next;
    curr->next = newNode;
}

// Add ascending by block size
void list_add_ascending_by_blocksize(list_t *l, block_t *blk){
    if(!l || !blk) return;
    node_t *newNode = node_alloc(blk);
    int size = blk->end - blk->start + 1;
    if(!l->head || size < (l->head->blk->end - l->head->blk->start + 1)){
        newNode->next = l->head;
        l->head = newNode;
        return;
    }
    node_t *curr = l->head;
    while(curr->next && (curr->next->blk->end - curr->next->blk->start + 1) <= size)
        curr = curr->next;
    newNode->next = curr->next;
    curr->next = newNode;
}

// Add descending by block size
void list_add_descending_by_blocksize(list_t *l, block_t *blk){
    if(!l || !blk) return;
    node_t *newNode = node_alloc(blk);
    int size = blk->end - blk->start + 1;
    if(!l->head || size > (l->head->blk->end - l->head->blk->start + 1)){
        newNode->next = l->head;
        l->head = newNode;
        return;
    }
    node_t *curr = l->head;
    while(curr->next && (curr->next->blk->end - curr->next->blk->start + 1) >= size)
        curr = curr->next;
    newNode->next = curr->next;
    curr->next = newNode;
}

// Get index by PID
int list_get_index_of_by_Pid(list_t *l, int pid){
    if(!l) return -1;
    int idx = 0;
    node_t *curr = l->head;
    while(curr){
        if(curr->blk->pid == pid) return idx;
        curr = curr->next;
        idx++;
    }
    return -1;
}

// Get index by size (first block large enough)
int list_get_index_of_by_Size(list_t *l, int size){
    if(!l) return -1;
    int idx = 0;
    node_t *curr = l->head;
    while(curr){
        if((curr->blk->end - curr->blk->start + 1) >= size) return idx;
        curr = curr->next;
        idx++;
    }
    return -1;
}

// Remove at index
block_t* list_remove_at_index(list_t *l, int idx){
    if(!l || idx < 0 || !l->head) return NULL;
    node_t *curr = l->head;
    if(idx==0){
        l->head = curr->next;
        curr->next = NULL;
        block_t *blk = curr->blk;
        free(curr);
        return blk;
    }
    node_t *prev = NULL;
    for(int i=0; i<idx && curr; i++){
        prev = curr;
        curr = curr->next;
    }
    if(!curr) return NULL;
    prev->next = curr->next;
    curr->next = NULL;
    block_t *blk = curr->blk;
    free(curr);
    return blk;
}

// Remove from front
block_t* list_remove_from_front(list_t *l){
    return list_remove_at_index(l,0);
}

// Coalesce adjacent nodes
void list_coalese_nodes(list_t *l){
    if(!l || !l->head) return;
    list_sort_by_address(l);
    node_t *curr = l->head;
    while(curr && curr->next){
        if(curr->blk->end +1 == curr->next->blk->start){
            // merge
            curr->blk->end = curr->next->blk->end;
            node_t *tmp = curr->next;
            curr->next = tmp->next;
            free(tmp->blk);
            free(tmp);
        } else {
            curr = curr->next;
        }
    }
}

// Sort list by address (simple insertion sort)
void list_sort_by_address(list_t *l){
    if(!l || !l->head) return;
    node_t *sorted = NULL;
    node_t *curr = l->head;
    while(curr){
        node_t *next = curr->next;
        if(!sorted || curr->blk->start < sorted->blk->start){
            curr->next = sorted;
            sorted = curr;
        } else {
            node_t *s = sorted;
            while(s->next && s->next->blk->start < curr->blk->start)
                s = s->next;
            curr->next = s->next;
            s->next = curr;
        }
        curr = next;
    }
    l->head = sorted;
}
