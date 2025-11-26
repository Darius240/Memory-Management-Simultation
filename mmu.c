#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "list.h"
#include "util.h"

// Convert string to uppercase in-place
void TOUPPER(char *arr){
    if(!arr) return;
    for(char *p=arr; *p; p++)
        *p = toupper(*p);
}

// Parse input file and policy
void get_input(char *args[], int input[][2], int *n, int *size, int *policy){
    FILE *input_file = fopen(args[1],"r");
    if(!input_file){
        fprintf(stderr,"Error: Invalid filepath\n");
        exit(1);
    }
    parse_file(input_file,input,n,size);
    fclose(input_file);

    TOUPPER(args[2]);
    if(strcmp(args[2],"-F")==0 || strcmp(args[2],"-FIFO")==0)
        *policy=1;
    else if(strcmp(args[2],"-B")==0 || strcmp(args[2],"-BESTFIT")==0)
        *policy=2;
    else if(strcmp(args[2],"-W")==0 || strcmp(args[2],"-WORSTFIT")==0)
        *policy=3;
    else{
        printf("usage: ./mmu <input file> -{F | B | W }  \n(F=FIFO | B=BESTFIT | W-WORSTFIT)\n");
        exit(1);
    }
}

// Allocate memory
void allocate_memory(list_t *freelist, list_t *alloclist, int pid, int blocksize, int policy){
    if(!freelist || !alloclist || blocksize <=0) return;

    int index = list_get_index_of_by_Size(freelist,blocksize);
    if(index == -1){
        printf("Error: Not Enough Memory for PID %d, %d blocks\n", pid, blocksize);
        return;
    }

    block_t *blk = list_remove_at_index(freelist,index);
    if(!blk){
        printf("Error: Allocation failed for PID %d\n",pid);
        return;
    }

    int original_end = blk->end;
    blk->pid = pid;
    blk->end = blk->start + blocksize - 1;

    list_add_ascending_by_address(alloclist,blk);

    // leftover fragment
    if(blk->end < original_end){
        block_t *frag = malloc(sizeof(block_t));
        if(!frag){
            fprintf(stderr,"Error: Memory allocation failed for fragment\n");
            return;
        }
        frag->pid = 0;
        frag->start = blk->end + 1;
        frag->end = original_end;
        switch(policy){
            case 1: list_add_to_back(freelist,frag); break;
            case 2: list_add_ascending_by_blocksize(freelist,frag); break;
            case 3: list_add_descending_by_blocksize(freelist,frag); break;
        }
    }
}

// Deallocate memory
void deallocate_memory(list_t *alloclist, list_t *freelist, int pid, int policy){
    if(!alloclist || !freelist) return;
    int index = list_get_index_of_by_Pid(alloclist,pid);
    if(index==-1){
        printf("Error: Can't locate Memory Used by PID: %d\n",pid);
        return;
    }

    block_t *blk = list_remove_at_index(alloclist,index);
    if(!blk) return;
    blk->pid=0;
    switch(policy){
        case 1: list_add_to_back(freelist,blk); break;
        case 2: list_add_ascending_by_blocksize(freelist,blk); break;
        case 3: list_add_descending_by_blocksize(freelist,blk); break;
    }
}

// Coalesce free blocks
list_t* coalese_memory(list_t *list){
    list_t *temp = list_alloc();
    block_t *blk;
    while((blk=list_remove_from_front(list))!=NULL)
        list_add_ascending_by_address(temp,blk);
    list_coalese_nodes(temp);
    return temp;
}

// Print memory list
void print_list(list_t *list, char *msg){
    if(!list) return;
    printf("%s:\n",msg);
    int i=0;
    node_t *curr = list->head;
    while(curr){
        printf("Block %d:\tSTART: %d\tEND: %d",i,curr->blk->start,curr->blk->end);
        if(curr->blk->pid!=0)
            printf("\tPID: %d\n",curr->blk->pid);
        else
            printf("\n");
        curr=curr->next;
        i++;
    }
}

// Main driver
int main(int argc, char *argv[]){
    if(argc!=3){
        printf("usage: ./mmu <input file> -{F | B | W }  \n(F=FIFO | B=BESTFIT | W-WORSTFIT)\n");
        return 1;
    }

    int PARTITION_SIZE,inputdata[200][2],N=0,Memory_Mgt_Policy;
    list_t *FREE_LIST=list_alloc();
    list_t *ALLOC_LIST=list_alloc();

    get_input(argv,inputdata,&N,&PARTITION_SIZE,&Memory_Mgt_Policy);

    block_t *partition = malloc(sizeof(block_t));
    partition->start=0;
    partition->end=PARTITION_SIZE-1;
    partition->pid=0;
    list_add_to_front(FREE_LIST,partition);

    for(int i=0;i<N;i++){
        printf("************************\n");
        if(inputdata[i][0]!=-99999 && inputdata[i][0]>0){
            printf("ALLOCATE: %d FROM PID: %d\n",inputdata[i][1],inputdata[i][0]);
            allocate_memory(FREE_LIST,ALLOC_LIST,inputdata[i][0],inputdata[i][1],Memory_Mgt_Policy);
        } else if(inputdata[i][0]!=-99999 && inputdata[i][0]<0){
            printf("DEALLOCATE MEM: PID %d\n",abs(inputdata[i][0]));
            deallocate_memory(ALLOC_LIST,FREE_LIST,abs(inputdata[i][0]),Memory_Mgt_Policy);
        } else{
            printf("COALESCE/COMPACT\n");
            FREE_LIST = coalese_memory(FREE_LIST);
        }
        printf("************************\n");
        print_list(FREE_LIST,"Free Memory");
        print_list(ALLOC_LIST,"Allocated Memory");
        printf("\n");
    }

    list_free(FREE_LIST);
    list_free(ALLOC_LIST);
    return 0;
}
