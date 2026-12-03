#ifndef DMM_H
#define DMM_H

#include <stdio.h>

#define STR_LEN 100
#define PLAYLIST_FILE "musicPlaylist.txt"

typedef struct duration {
    int minutes;
    int seconds;
} Duration;

typedef struct record {
    char artist[STR_LEN];
    char album[STR_LEN];
    char song[STR_LEN];
    char genre[STR_LEN];
    Duration length;
    int timesPlayed;
    int rating;              /* 1 - 5 */
} Record;

typedef struct node {
    Record data;
    struct node *prev;
    struct node *next;
} Node;

typedef struct list {
    Node *head;
    Node *tail;
    int count;
} List;

/* list basics */
void  initList(List *list);
void  freeList(List *list);
Node *makeNode(const Record *rec);
void  insertAtFront(List *list, const Record *rec);
void  insertAtEnd(List *list, const Record *rec);
void  removeNode(List *list, Node *node);

/* menu commands */
int  loadList(List *list, const char *filename);   /* (1) */
int  storeList(const List *list, const char *filename); /* (2) */
void displayRecords(const List *list);             /* (3) */
void insertRecord(List *list);                     /* (4) */
void deleteRecord(List *list);                     /* (5) */
void editRecord(List *list);                       /* (6) */
void sortRecords(List *list);                      /* (7) */
void rateRecord(List *list);                       /* (8) */
void playRecords(List *list);                      /* (9) */
void shuffleRecords(List *list);                   /* (10) */

/* helpers */
void readLine(const char *prompt, char *buf, size_t size);
int  readInt(const char *prompt, int min, int max);
void printRecord(const Record *rec);

#endif
