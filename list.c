// list/list.c
// 
// Implementation for linked list.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "list.h"

list_t *list_alloc() { 
  list_t* list = (list_t*)malloc(sizeof(list_t));
  list->head = NULL;
  return list; 
}

node_t *node_alloc(block_t *blk) {   
  node_t* node = malloc(sizeof(node_t));
  node->next = NULL;
  node->blk = blk;
  return node; 
}

void list_free(list_t *l){
  free(l);
  return;
}

void node_free(node_t *node){
  free(node);
  return;
}

void list_print(list_t *l) {
  node_t *current = l->head;
  block_t *b;
  
  if (current == NULL){
    printf("list is empty\n");
  }
  while (current != NULL){
    b = current->blk;
    printf("PID=%d START:%d END:%d", b->pid, b->start, b->end);
    current = current->next;
  }
}

int list_length(list_t *l) { 
  node_t *current = l->head;
  int i = 0;
  while (current != NULL){
    i++;
    current = current->next;
  }
  return i; 
}

void list_add_to_back(list_t *l, block_t *blk){  
  node_t* newNode = node_alloc(blk);
  newNode->next = NULL;
  if(l->head == NULL){
    l->head = newNode;
  }
  else{
    node_t *current = l->head;
    while(current->next != NULL){
      current = current->next;
    }
    current->next = newNode;
  }
}

void list_add_to_front(list_t *l, block_t *blk){  
  node_t* newNode = node_alloc(blk);
  newNode->next = l->head;
  l->head = newNode;
}

void list_add_at_index(list_t *l, block_t *blk, int index){
  int i = 0;
  node_t *newNode = node_alloc(blk);

  if (index <= 0 || l->head == NULL) {
    // insert at front (safe for empty list as well)
    newNode->next = l->head;
    l->head = newNode;
    return;
  }

  node_t *current = l->head;
  while (i < index - 1 && current->next != NULL) {
    current = current->next;
    i++;
  }
  newNode->next = current->next;
  current->next = newNode;
}

void list_add_ascending_by_address(list_t *l, block_t *newblk){
  node_t *newNode = node_alloc(newblk);

  if (l->head == NULL) {                 // empty list
    l->head = newNode;
    return;
  }

  // insert at front if newblk->start is smaller than head
  if (newblk->start < l->head->blk->start) {
    newNode->next = l->head;
    l->head = newNode;
    return;
  }

  // otherwise find first node whose start is > newblk->start
  node_t *prev = l->head;
  node_t *cur  = l->head->next;
  while (cur != NULL && cur->blk->start <= newblk->start) {
    prev = cur;
    cur  = cur->next;
  }
  prev->next = newNode;
  newNode->next = cur;
}

void list_add_ascending_by_blocksize(list_t *l, block_t *newblk){
  // ascending by size (smallest first); stable among equals (FIFO for equal sizes)
  node_t *newNode = node_alloc(newblk);
  int newSize = (newblk->end - newblk->start) + 1;

  if (l->head == NULL) {
    l->head = newNode;
    return;
  }

  int headSize = (l->head->blk->end - l->head->blk->start) + 1;

  // insert in front if strictly smaller than head
  if (newSize < headSize) {
    newNode->next = l->head;
    l->head = newNode;
    return;
  }

  // else walk while next size <= new size (so we insert AFTER equals to preserve FIFO)
  node_t *prev = l->head;
  node_t *cur  = l->head->next;
  while (cur != NULL) {
    int curSize = (cur->blk->end - cur->blk->start) + 1;
    if (curSize > newSize) break; // place before a strictly larger block
    prev = cur;
    cur  = cur->next;
  }
  prev->next = newNode;
  newNode->next = cur;
}

void list_add_descending_by_blocksize(list_t *l, block_t *blk){
  node_t *current;
  node_t *prev;
  node_t *newNode = node_alloc(blk);
  int newblk_size = (blk->end - blk->start) + 1;  // fixed: +1
  int curblk_size;
  
  if(l->head == NULL){
    l->head = newNode;
  }
  else{
    prev = current = l->head;
    
    curblk_size = (current->blk->end - current->blk->start) + 1;  // fixed: +1
    
    if(current->next == NULL) {  //only one node in list
       if(newblk_size >= curblk_size) {  // place in front of current node
          newNode->next = l->head;
          l->head = newNode;
       }
       else {   // place behind current node
          current->next = newNode;
          newNode->next = NULL;
       }
    }
    else {  // two or more nodes in list
      
       if(newblk_size >= curblk_size) {  // place in front of current node
          newNode->next = l->head;
          l->head = newNode;
       }
       else {
          while(current != NULL) {
               curblk_size = (current->blk->end - current->blk->start) + 1; // fixed: +1
               if (newblk_size > curblk_size) break; // place before smaller block
               prev = current;
               current = current->next;
          }
          prev->next = newNode;
          newNode->next = current;
       }
    }
  }
}

void list_coalese_nodes(list_t *l){ 
  // assumes list already sorted by address ascending
  if (l->head == NULL || l->head->next == NULL) return;

  node_t *prev = l->head;
  node_t *cur  = l->head->next;

  while (cur != NULL) {
    // adjacent if prev.end + 1 == cur.start
    if ( (prev->blk->end + 1) == cur->blk->start ) {
      // merge cur into prev
      prev->blk->end = cur->blk->end;

      // unlink cur
      node_t *toFree = cur;
      cur = cur->next;
      // free the merged-away block metadata
      free(toFree->blk);
      node_free(toFree);

      // prev remains the merged node; continue with same prev
    } else {
      // advance both pointers
      prev = cur;
      cur  = cur->next;
    }
  }
}

block_t* list_remove_from_back(list_t *l){
  if (l->head == NULL) return NULL;

  node_t *cur = l->head;

  if (cur->next == NULL) { // one node
    block_t *value = cur->blk;
    l->head = NULL;
    node_free(cur);
    return value;
  }

  // find second-to-last
  while (cur->next->next != NULL) {
    cur = cur->next;
  }
  node_t *tail = cur->next;
  block_t *value = tail->blk;
  cur->next = NULL;
  node_free(tail);
  return value;
}

block_t* list_get_from_front(list_t *l) {
  block_t *value = NULL;
  if(l->head == NULL){
    return value;
  }
  else{
    node_t *current = l->head;
    value = current->blk;
  }
  return value; 
}

block_t* list_remove_from_front(list_t *l) { 
  block_t *value = NULL;
  if(l->head == NULL){
    return value;
  }
  else{
    node_t *current = l->head;
    value = current->blk;
    l->head = l->head->next;
    node_free(current);
  }
  return value; 
}

block_t* list_remove_at_index(list_t *l, int index) { 
  int i;
  block_t* value = NULL;
  bool found = false;
  
  if(l->head == NULL){
    return value;
  }
  else if (index == 0){
    return list_remove_from_front(l);
  }
  else if (index > 0){
    node_t *current = l->head;
    node_t *prev = current;
    
    i = 0;
    while(current != NULL && !found){
      if(i == index){
          found = true;
      } else {
         prev = current;
         current = current->next;
         i++;
      }
    }
    
    if(found && current != NULL) {
      value = current->blk; 
      prev->next = current->next;
      node_free(current);
    }
  }
  return value; 
}

bool compareBlks(block_t* a, block_t *b) {
  if(a->pid == b->pid && a->start == b->start && a->end == b->end)
     return true;
  return false;
}

bool compareSize(int a, block_t *b) {  // a <= size(b)
  if(a <= (b->end - b->start) + 1)
     return true;
  return false;
}

bool comparePid(int a, block_t *b) {
  if(a == b->pid)
     return true;
  return false;
}

bool list_is_in(list_t *l, block_t* value) { 
  node_t *current = l->head;
  while(current != NULL){
    if(compareBlks(value, current->blk)){
      return true;
    }
    current = current->next;
  }
  return false; 
}

block_t* list_get_elem_at(list_t *l, int index) { 
  int i;
  block_t* value = NULL;
  if(l->head == NULL){
    return value;
  }
  else if (index == 0){
    return list_get_from_front(l);
  }
  else if (index > 0){
    node_t *current = l->head;
    
    i = 0;
    while(current != NULL){
      if(i == index)
          return(current->blk);
      else {
         current = current->next;
         i++;
      }
    }
  }
  return value; 
}

int list_get_index_of(list_t *l, block_t* value){
  int i = 0;
  node_t *current = l->head;
  if(l->head == NULL){
    return -1;
  }
  
  while (current != NULL){
    if (compareBlks(value,current->blk)){
      return i;
    }
    current = current->next;
    i++;
  }
  return -1; 
}

/* Checks to see if block of Size or greater exists in the list. */
bool list_is_in_by_size(list_t *l, int Size){ 
  node_t *current = l->head;
  while(current != NULL){
    if(compareSize(Size, current->blk)){
      return true;
    }
    current = current->next;
  }
  return false; 
}

/* Checks to see if pid of block exists in the list. */
bool list_is_in_by_pid(list_t *l, int pid){ 
  node_t *current = l->head;
  while (current != NULL){
    if (comparePid(pid, current->blk)) {
      return true;
    }
    current = current->next;
  }
  return false;
}

/* Returns the index at which the given block of Size or greater appears. */
int list_get_index_of_by_Size(list_t *l, int Size){
  int i = 0;
  node_t *current = l->head;
  if(l->head == NULL){
    return -1;
  }
  
  while (current != NULL){
    if (compareSize(Size,current->blk)){
      return i;
    }
    current = current->next;
    i++;
  }

  return -1; 
}
                   
/* Returns the index at which the pid appears. */
int list_get_index_of_by_Pid(list_t *l, int pid){
  int i = 0;
  node_t *current = l->head;
  if(l->head == NULL){
    return -1;
  }
  
  while (current != NULL){
    if (comparePid(pid,current->blk)){
      return i;
    }
    current = current->next;
    i++;
  }

  return -1; 
}
