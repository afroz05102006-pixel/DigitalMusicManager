/*
 * Digital Music Manager (DMM)
 * Text-based menu program that keeps a music collection in a
 * dynamic doubly linked list.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "dmm.h"

static void printMenu(void)
{
    printf("\n========== DIGITAL MUSIC MANAGER ==========\n");
    printf("  (1)  load\n");
    printf("  (2)  store\n");
    printf("  (3)  display\n");
    printf("  (4)  insert\n");
    printf("  (5)  delete\n");
    printf("  (6)  edit\n");
    printf("  (7)  sort\n");
    printf("  (8)  rate\n");
    printf("  (9)  play\n");
    printf("  (10) shuffle\n");
    printf("  (11) exit\n");
    printf("===========================================\n");
}

int main(void)
{
    List list;
    int choice;

    srand((unsigned)time(NULL));
    initList(&list);

    do {
        printMenu();
        choice = readInt("Enter your choice (1-11): ", 1, 11);

        switch (choice) {
            case 1:  loadList(&list, PLAYLIST_FILE);   break;
            case 2:  storeList(&list, PLAYLIST_FILE);  break;
            case 3:  displayRecords(&list);            break;
            case 4:  insertRecord(&list);              break;
            case 5:  deleteRecord(&list);              break;
            case 6:  editRecord(&list);                break;
            case 7:  sortRecords(&list);               break;
            case 8:  rateRecord(&list);                break;
            case 9:  playRecords(&list);               break;
            case 10: shuffleRecords(&list);            break;
            case 11:
                storeList(&list, PLAYLIST_FILE);       /* save on exit */
                printf("Goodbye!\n");
                break;
        }
    } while (choice != 11);

    freeList(&list);
    return 0;
}
