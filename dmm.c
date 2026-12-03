#include "dmm.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
  #include <windows.h>
  #define CLEAR_SCREEN() system("cls")
  #define PAUSE_MS(ms)   Sleep(ms)
#else
  #include <unistd.h>
  #define CLEAR_SCREEN() system("clear")
  #define PAUSE_MS(ms)   usleep((ms) * 1000)
#endif

#ifndef PLAY_DELAY_MS
#define PLAY_DELAY_MS 2000
#endif

/* ------------------------------------------------------------------ */
/*  Small helpers                                                      */
/* ------------------------------------------------------------------ */

static int ciCompare(const char *a, const char *b)   /* case-insensitive strcmp */
{
    while (*a && *b) {
        int d = tolower((unsigned char)*a) - tolower((unsigned char)*b);
        if (d != 0) return d;
        a++; b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

void readLine(const char *prompt, char *buf, size_t size)
{
    if (prompt) printf("%s", prompt);
    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

int readInt(const char *prompt, int min, int max)
{
    char line[64];
    int value;
    for (;;) {
        readLine(prompt, line, sizeof line);
        if (sscanf(line, "%d", &value) == 1 && value >= min && value <= max)
            return value;
        printf("  Please enter a number between %d and %d.\n", min, max);
        if (feof(stdin)) exit(1);
    }
}

void printRecord(const Record *r)
{
    printf("  Artist      : %s\n", r->artist);
    printf("  Album       : %s\n", r->album);
    printf("  Song        : %s\n", r->song);
    printf("  Genre       : %s\n", r->genre);
    printf("  Length      : %d:%02d\n", r->length.minutes, r->length.seconds);
    printf("  Times played: %d\n", r->timesPlayed);
    printf("  Rating      : %d/5\n", r->rating);
}

/* ------------------------------------------------------------------ */
/*  Doubly linked list                                                 */
/* ------------------------------------------------------------------ */

void initList(List *list)
{
    list->head = list->tail = NULL;
    list->count = 0;
}

void freeList(List *list)
{
    Node *cur = list->head;
    while (cur) {
        Node *next = cur->next;
        free(cur);
        cur = next;
    }
    initList(list);
}

Node *makeNode(const Record *rec)
{
    Node *n = (Node *)malloc(sizeof(Node));
    if (!n) {
        fprintf(stderr, "Out of memory!\n");
        exit(1);
    }
    n->data = *rec;
    n->prev = n->next = NULL;
    return n;
}

void insertAtFront(List *list, const Record *rec)
{
    Node *n = makeNode(rec);
    n->next = list->head;
    if (list->head) list->head->prev = n;
    else            list->tail = n;
    list->head = n;
    list->count++;
}

void insertAtEnd(List *list, const Record *rec)
{
    Node *n = makeNode(rec);
    n->prev = list->tail;
    if (list->tail) list->tail->next = n;
    else            list->head = n;
    list->tail = n;
    list->count++;
}

void removeNode(List *list, Node *node)
{
    if (node->prev) node->prev->next = node->next;
    else            list->head = node->next;
    if (node->next) node->next->prev = node->prev;
    else            list->tail = node->prev;
    free(node);
    list->count--;
}

/* ------------------------------------------------------------------ */
/*  File I/O                                                           */
/*  Line format:                                                       */
/*  Artist,Album,Song,Genre,minutes:seconds,timesPlayed,rating         */
/*  A field containing a comma is wrapped in "quotes".                 */
/* ------------------------------------------------------------------ */

static void nextField(char **p, char *out, size_t size)
{
    size_t i = 0;
    char *s = *p;

    if (*s == '"') {
        s++;
        while (*s && *s != '"') {
            if (i < size - 1) out[i++] = *s;
            s++;
        }
        if (*s == '"') s++;
        while (*s && *s != ',') s++;
    } else {
        while (*s && *s != ',') {
            if (i < size - 1) out[i++] = *s;
            s++;
        }
    }
    if (*s == ',') s++;
    out[i] = '\0';
    *p = s;
}

static int parseRecord(char *line, Record *r)
{
    char lenStr[32], playedStr[32], ratingStr[32];
    char *p = line;

    nextField(&p, r->artist, sizeof r->artist);
    nextField(&p, r->album,  sizeof r->album);
    nextField(&p, r->song,   sizeof r->song);
    nextField(&p, r->genre,  sizeof r->genre);
    nextField(&p, lenStr,    sizeof lenStr);
    nextField(&p, playedStr, sizeof playedStr);
    nextField(&p, ratingStr, sizeof ratingStr);

    if (r->song[0] == '\0') return 0;
    if (sscanf(lenStr, "%d:%d", &r->length.minutes, &r->length.seconds) != 2) return 0;
    r->timesPlayed = atoi(playedStr);
    r->rating      = atoi(ratingStr);
    if (r->rating < 1 || r->rating > 5) r->rating = 1;
    return 1;
}

int loadList(List *list, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    char line[512];
    Record rec;
    int loaded = 0;

    if (!fp) {
        printf("Could not open '%s'.\n", filename);
        return 0;
    }

    freeList(list);                       /* the list is considered empty */
    while (fgets(line, sizeof line, fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;
        if (parseRecord(line, &rec)) {
            insertAtEnd(list, &rec);      /* each record goes at the end  */
            loaded++;
        } else {
            printf("Skipping bad line: %s\n", line);
        }
    }
    fclose(fp);
    printf("Loaded %d record(s) from '%s'.\n", loaded, filename);
    return loaded;
}

static void writeField(FILE *fp, const char *s)
{
    if (strchr(s, ',')) fprintf(fp, "\"%s\"", s);
    else                fprintf(fp, "%s", s);
}

int storeList(const List *list, const char *filename)
{
    FILE *fp = fopen(filename, "w");
    const Node *cur;

    if (!fp) {
        printf("Could not open '%s' for writing.\n", filename);
        return 0;
    }
    for (cur = list->head; cur; cur = cur->next) {
        const Record *r = &cur->data;
        writeField(fp, r->artist);  fputc(',', fp);
        writeField(fp, r->album);   fputc(',', fp);
        writeField(fp, r->song);    fputc(',', fp);
        writeField(fp, r->genre);   fputc(',', fp);
        fprintf(fp, "%d:%02d,%d,%d\n", r->length.minutes, r->length.seconds,
                r->timesPlayed, r->rating);
    }
    fclose(fp);
    printf("Stored %d record(s) in '%s'.\n", list->count, filename);
    return 1;
}

/* ------------------------------------------------------------------ */
/*  (3) display                                                        */
/* ------------------------------------------------------------------ */

void displayRecords(const List *list)
{
    const Node *cur;
    char artist[STR_LEN];
    int choice, shown = 0;

    printf("\n  1. Print all records\n  2. Print all records by an artist\n");
    choice = readInt("Choice: ", 1, 2);

    if (choice == 2) {
        readLine("Artist: ", artist, sizeof artist);
        for (cur = list->head; cur; cur = cur->next) {
            if (ciCompare(cur->data.artist, artist) == 0) {
                printf("\n--- Record ---\n");
                printRecord(&cur->data);
                shown++;
            }
        }
    } else {
        for (cur = list->head; cur; cur = cur->next) {
            printf("\n--- Record %d ---\n", ++shown);
            printRecord(&cur->data);
        }
    }
    if (shown == 0) printf("No records to show.\n");
}

/* ------------------------------------------------------------------ */
/*  (4) insert                                                         */
/* ------------------------------------------------------------------ */

void insertRecord(List *list)
{
    Record r;
    memset(&r, 0, sizeof r);

    readLine("Artist: ", r.artist, sizeof r.artist);
    readLine("Album title: ", r.album, sizeof r.album);
    readLine("Song title: ", r.song, sizeof r.song);
    readLine("Genre: ", r.genre, sizeof r.genre);
    r.length.minutes = readInt("Song length - minutes: ", 0, 999);
    r.length.seconds = readInt("Song length - seconds (0-59): ", 0, 59);
    r.timesPlayed    = readInt("Times played: ", 0, 1000000);
    r.rating         = readInt("Rating (1-5): ", 1, 5);

    insertAtFront(list, &r);              /* new records go at the front */
    printf("Record inserted.\n");
}

/* ------------------------------------------------------------------ */
/*  (5) delete                                                         */
/* ------------------------------------------------------------------ */

void deleteRecord(List *list)
{
    char title[STR_LEN];
    Node *cur;

    readLine("Song title to delete: ", title, sizeof title);
    for (cur = list->head; cur; cur = cur->next) {
        if (ciCompare(cur->data.song, title) == 0) {
            printf("Deleting '%s' by %s.\n", cur->data.song, cur->data.artist);
            removeNode(list, cur);
            return;
        }
    }
    printf("Song not found.\n");
}

/* ------------------------------------------------------------------ */
/*  (6) edit                                                           */
/* ------------------------------------------------------------------ */

void editRecord(List *list)
{
    char artist[STR_LEN];
    Node *matches[1000];
    Node *cur;
    int n = 0, i, pick, field;

    readLine("Artist whose record you want to edit: ", artist, sizeof artist);
    for (cur = list->head; cur && n < 1000; cur = cur->next)
        if (ciCompare(cur->data.artist, artist) == 0)
            matches[n++] = cur;

    if (n == 0) {
        printf("No records for that artist.\n");
        return;
    }

    pick = 0;
    if (n > 1) {
        printf("Several records found:\n");
        for (i = 0; i < n; i++)
            printf("  %d. %s - %s (%s)\n", i + 1, matches[i]->data.song,
                   matches[i]->data.album, matches[i]->data.genre);
        pick = readInt("Which one? ", 1, n) - 1;
    }

    cur = matches[pick];
    printf("\nCurrent record:\n");
    printRecord(&cur->data);

    printf("\n  1. Artist\n  2. Album\n  3. Song\n  4. Genre\n"
           "  5. Length\n  6. Times played\n  7. Rating\n");
    field = readInt("Attribute to edit: ", 1, 7);

    switch (field) {
        case 1: readLine("New artist: ", cur->data.artist, STR_LEN); break;
        case 2: readLine("New album: ",  cur->data.album,  STR_LEN); break;
        case 3: readLine("New song: ",   cur->data.song,   STR_LEN); break;
        case 4: readLine("New genre: ",  cur->data.genre,  STR_LEN); break;
        case 5:
            cur->data.length.minutes = readInt("Minutes: ", 0, 999);
            cur->data.length.seconds = readInt("Seconds (0-59): ", 0, 59);
            break;
        case 6: cur->data.timesPlayed = readInt("Times played: ", 0, 1000000); break;
        case 7: cur->data.rating = readInt("Rating (1-5): ", 1, 5); break;
    }
    printf("Record updated.\n");
}

/* ------------------------------------------------------------------ */
/*  (7) sort  (bubble sort - swaps the record data inside the nodes)   */
/* ------------------------------------------------------------------ */

static int shouldSwap(const Record *a, const Record *b, int mode)
{
    switch (mode) {
        case 1: return ciCompare(a->artist, b->artist) > 0;   /* artist A-Z   */
        case 2: return ciCompare(a->album,  b->album)  > 0;   /* album A-Z    */
        case 3: return a->rating > b->rating;                         /* rating 1-5   */
        case 4: return a->timesPlayed < b->timesPlayed;       /* played high->low */
    }
    return 0;
}

void sortRecords(List *list)
{
    int mode, swapped;
    Node *cur;

    if (list->count < 2) {
        printf("Nothing to sort.\n");
        return;
    }

    printf("\n  1. Artist (A-Z)\n  2. Album title (A-Z)\n"
           "  3. Rating (1-5)\n  4. Times played (largest to smallest)\n");
    mode = readInt("Sort by: ", 1, 4);

    do {
        swapped = 0;
        for (cur = list->head; cur && cur->next; cur = cur->next) {
            if (shouldSwap(&cur->data, &cur->next->data, mode)) {
                Record tmp = cur->data;
                cur->data = cur->next->data;
                cur->next->data = tmp;
                swapped = 1;
            }
        }
    } while (swapped);

    printf("List sorted.\n");
}

/* ------------------------------------------------------------------ */
/*  (8) rate                                                           */
/* ------------------------------------------------------------------ */

void rateRecord(List *list)
{
    char title[STR_LEN];
    Node *cur;

    readLine("Song title to rate: ", title, sizeof title);
    for (cur = list->head; cur; cur = cur->next) {
        if (ciCompare(cur->data.song, title) == 0) {
            printf("'%s' currently has rating %d.\n", cur->data.song, cur->data.rating);
            cur->data.rating = readInt("New rating (1-5): ", 1, 5);
            printf("Rating updated.\n");
            return;
        }
    }
    printf("Song not found.\n");
}

/* ------------------------------------------------------------------ */
/*  (9) play  and  (10) shuffle                                        */
/* ------------------------------------------------------------------ */

static void playNode(Node *n)
{
    CLEAR_SCREEN();
    printf("\n  >> NOW PLAYING <<\n\n");
    printRecord(&n->data);
    n->data.timesPlayed++;
    fflush(stdout);
    PAUSE_MS(PLAY_DELAY_MS);
}

void playRecords(List *list)
{
    char title[STR_LEN];
    Node *cur;

    if (!list->head) {
        printf("The list is empty.\n");
        return;
    }

    readLine("Song to start from (blank = first song): ", title, sizeof title);
    cur = list->head;
    if (title[0] != '\0') {
        while (cur && ciCompare(cur->data.song, title) != 0) cur = cur->next;
        if (!cur) {
            printf("Song not found.\n");
            return;
        }
    }
    for (; cur; cur = cur->next) playNode(cur);

    CLEAR_SCREEN();
    printf("Finished playing.\n");
}

void shuffleRecords(List *list)
{
    Node **order;
    Node *cur;
    int i, j;

    if (list->count == 0) {
        printf("The list is empty.\n");
        return;
    }

    order = (Node **)malloc(sizeof(Node *) * list->count);
    if (!order) {
        fprintf(stderr, "Out of memory!\n");
        exit(1);
    }
    for (i = 0, cur = list->head; cur; cur = cur->next) order[i++] = cur;

    /* Fisher-Yates shuffle of the play order (the list itself is unchanged) */
    for (i = list->count - 1; i > 0; i--) {
        Node *tmp;
        j = rand() % (i + 1);
        tmp = order[i]; order[i] = order[j]; order[j] = tmp;
    }

    for (i = 0; i < list->count; i++) playNode(order[i]);

    free(order);
    CLEAR_SCREEN();
    printf("Finished shuffle play.\n");
}
