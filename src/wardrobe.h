#ifndef WARDROBE_H
#define WARDROBE_H

#define MAX_NAME_LEN 64
#define MAX_CAT_LEN 32
#define MAX_COLOR_LEN 24
#define STYLE_COUNT 6
#define MAX_ITEMS 256
#define ALPHABET_SIZE 26
#define INF_COST 999999

typedef struct Garment {
    int id;
    char name[MAX_NAME_LEN];
    char category[MAX_CAT_LEN];
    char color[MAX_COLOR_LEN];
    int price;
    int comfort;
} Garment;

typedef struct AvlNode {
    Garment item;
    int height;
    struct AvlNode *left;
    struct AvlNode *right;
} AvlNode;

typedef struct TrieNode {
    struct TrieNode *children[ALPHABET_SIZE];
    int is_end;
    int garment_ids[16];
    int id_count;
} TrieNode;

typedef struct UndoAction {
    char type[16];
    Garment item;
} UndoAction;

typedef struct Stack {
    UndoAction items[MAX_ITEMS];
    int top;
} Stack;

typedef struct Queue {
    int ids[MAX_ITEMS];
    int front;
    int rear;
    int count;
} Queue;

#endif
