
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "wardrobe.h"

static const char *STYLE_NAMES[STYLE_COUNT] = {
    "Ev / Rahat",
    "Spor / Yuruyus",
    "Okul / Kampus",
    "Kafe / Gunluk Sik",
    "Ofis / Sunum",
    "Aksam Yemegi / Davet"
};

static const int STYLE_GRAPH[STYLE_COUNT][STYLE_COUNT] = {
    {0, 1, 2, 2, INF_COST, INF_COST},        /* 0: Ev / Rahat */
    {1, 0, 2, 3, INF_COST, INF_COST},        /* 1: Spor / Yuruyus */
    {2, 2, 0, 1, 2, 3},                      /* 2: Okul / Kampus */
    {2, 3, 1, 0, 1, 2},                      /* 3: Kafe / Gunluk şık  */
    {INF_COST, INF_COST, 2, 1, 0, 2},        /* 4: Ofis / Sunum */
    {INF_COST, INF_COST, 3, 2, 2, 0}         /* 5: Aksam Yemegi / Davet */
};


static int max_int(int a, int b) { return (a > b) ? a : b; }

static void to_lower_alpha(const char *src, char *dst, size_t max_len) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 1 < max_len; i++) {
        unsigned char c = (unsigned char)src[i];
        if (isalpha(c)) dst[j++] = (char)tolower(c);
    }
    dst[j] = '\0';
}

/* Stack */
static void stack_init(Stack *s) { s->top = -1; }
static int stack_is_empty(const Stack *s) { return s->top < 0; }
static int stack_push(Stack *s, const char *type, Garment item) {
    if (s->top >= MAX_ITEMS - 1) return 0;
    s->top++;
    strncpy(s->items[s->top].type, type, sizeof(s->items[s->top].type) - 1);
    s->items[s->top].type[sizeof(s->items[s->top].type) - 1] = '\0';
    s->items[s->top].item = item;
    return 1;
}
static int stack_pop(Stack *s, UndoAction *out) {
    if (stack_is_empty(s)) return 0;
    *out = s->items[s->top--];
    return 1;
}

/* Queue */
static void queue_init(Queue *q) { q->front = 0; q->rear = 0; q->count = 0; }
static int queue_is_empty(const Queue *q) { return q->count == 0; }
static int enqueue(Queue *q, int id) {
    if (q->count >= MAX_ITEMS) return 0;
    q->ids[q->rear] = id;
    q->rear = (q->rear + 1) % MAX_ITEMS;
    q->count++;
    return 1;
}
static int dequeue(Queue *q, int *out_id) {
    if (queue_is_empty(q)) return 0;
    *out_id = q->ids[q->front];
    q->front = (q->front + 1) % MAX_ITEMS;
    q->count--;
    return 1;
}

/* AVL */
static int avl_height(AvlNode *n) { return n ? n->height : 0; }
static AvlNode *avl_new_node(Garment item) {
    AvlNode *n = (AvlNode *)malloc(sizeof(AvlNode));
    if (!n) return NULL;
    n->item = item; n->height = 1; n->left = NULL; n->right = NULL;
    return n;
}
static AvlNode *rotate_right(AvlNode *y) {
    AvlNode *x = y->left, *t2 = x->right;
    x->right = y; y->left = t2;
    y->height = max_int(avl_height(y->left), avl_height(y->right)) + 1;
    x->height = max_int(avl_height(x->left), avl_height(x->right)) + 1;
    return x;
}
static AvlNode *rotate_left(AvlNode *x) {
    AvlNode *y = x->right, *t2 = y->left;
    y->left = x; x->right = t2;
    x->height = max_int(avl_height(x->left), avl_height(x->right)) + 1;
    y->height = max_int(avl_height(y->left), avl_height(y->right)) + 1;
    return y;
}
static int avl_balance(AvlNode *n) { return n ? avl_height(n->left) - avl_height(n->right) : 0; }
static AvlNode *avl_insert(AvlNode *node, Garment item) {
    if (!node) return avl_new_node(item);
    if (item.id < node->item.id) node->left = avl_insert(node->left, item);
    else if (item.id > node->item.id) node->right = avl_insert(node->right, item);
    else { node->item = item; return node; }

    node->height = 1 + max_int(avl_height(node->left), avl_height(node->right));
    int bal = avl_balance(node);
    if (bal > 1 && item.id < node->left->item.id) return rotate_right(node);
    if (bal < -1 && item.id > node->right->item.id) return rotate_left(node);
    if (bal > 1 && item.id > node->left->item.id) { node->left = rotate_left(node->left); return rotate_right(node); }
    if (bal < -1 && item.id < node->right->item.id) { node->right = rotate_right(node->right); return rotate_left(node); }
    return node;
}
static AvlNode *avl_min_node(AvlNode *node) {
    while (node && node->left) node = node->left;
    return node;
}
static AvlNode *avl_delete(AvlNode *node, int id, int *found) {
    if (!node) return NULL;
    if (id < node->item.id) node->left = avl_delete(node->left, id, found);
    else if (id > node->item.id) node->right = avl_delete(node->right, id, found);
    else {
        *found = 1;
        if (!node->left || !node->right) {
            AvlNode *temp = node->left ? node->left : node->right;
            free(node);
            return temp;
        }
        AvlNode *temp = avl_min_node(node->right);
        node->item = temp->item;
        int dummy = 0;
        node->right = avl_delete(node->right, temp->item.id, &dummy);
    }
    node->height = 1 + max_int(avl_height(node->left), avl_height(node->right));
    int bal = avl_balance(node);
    if (bal > 1 && avl_balance(node->left) >= 0) return rotate_right(node);
    if (bal > 1 && avl_balance(node->left) < 0) { node->left = rotate_left(node->left); return rotate_right(node); }
    if (bal < -1 && avl_balance(node->right) <= 0) return rotate_left(node);
    if (bal < -1 && avl_balance(node->right) > 0) { node->right = rotate_right(node->right); return rotate_left(node); }
    return node;
}
static AvlNode *avl_search(AvlNode *node, int id) {
    while (node) {
        if (id == node->item.id) return node;
        node = (id < node->item.id) ? node->left : node->right;
    }
    return NULL;
}
static void avl_collect(AvlNode *node, Garment *arr, int *idx) {
    if (!node) return;
    avl_collect(node->left, arr, idx);
    if (*idx < MAX_ITEMS) arr[(*idx)++] = node->item;
    avl_collect(node->right, arr, idx);
}
static void avl_free(AvlNode *node) {
    if (!node) return;
    avl_free(node->left); avl_free(node->right); free(node);
}

/* Trie */
static TrieNode *trie_new_node(void) { return (TrieNode *)calloc(1, sizeof(TrieNode)); }
static void trie_insert(TrieNode *root, const char *key, int garment_id) {
    char clean[128];
    to_lower_alpha(key, clean, sizeof(clean));
    TrieNode *cur = root;
    for (int i = 0; clean[i] != '\0'; i++) {
        int idx = clean[i] - 'a';
        if (idx < 0 || idx >= ALPHABET_SIZE) continue;
        if (!cur->children[idx]) cur->children[idx] = trie_new_node();
        cur = cur->children[idx];
    }
    cur->is_end = 1;
    if (cur->id_count < 16) cur->garment_ids[cur->id_count++] = garment_id;
}
static void trie_collect_ids(TrieNode *node, AvlNode *avl_root) {
    if (!node) return;
    if (node->is_end) {
        for (int i = 0; i < node->id_count; i++) {
            AvlNode *found = avl_search(avl_root, node->garment_ids[i]);
            if (found) {
                printf("  [%d] %s (%s, %s) - %d TL\n",
                       found->item.id, found->item.name,
                       found->item.category, found->item.color, found->item.price);
            }
        }
    }
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (node->children[i]) trie_collect_ids(node->children[i], avl_root);
    }
}
static void trie_search_prefix(TrieNode *root, AvlNode *avl_root, const char *prefix) {
    char clean[128];
    to_lower_alpha(prefix, clean, sizeof(clean));
    TrieNode *cur = root;
    for (int i = 0; clean[i] != '\0'; i++) {
        int idx = clean[i] - 'a';
        if (!cur->children[idx]) { printf("Eslesme yok.\n"); return; }
        cur = cur->children[idx];
    }
    trie_collect_ids(cur, avl_root);
}
static void trie_free(TrieNode *node) {
    if (!node) return;
    for (int i = 0; i < ALPHABET_SIZE; i++) trie_free(node->children[i]);
    free(node);
}

/* Siralama & Binary Search */
static void merge_by_price(Garment *a, int l, int m, int r) {
    int n1 = m - l + 1, n2 = r - m;
    Garment *L = (Garment *)malloc((size_t)n1 * sizeof(Garment));
    Garment *R = (Garment *)malloc((size_t)n2 * sizeof(Garment));
    for (int i = 0; i < n1; i++) L[i] = a[l + i];
    for (int j = 0; j < n2; j++) R[j] = a[m + 1 + j];
    int i = 0, j = 0, k = l;
    while (i < n1 && j < n2) a[k++] = (L[i].price <= R[j].price) ? L[i++] : R[j++];
    while (i < n1) a[k++] = L[i++];
    while (j < n2) a[k++] = R[j++];
    free(L); free(R);
}
static void merge_sort(Garment *a, int l, int r) {
    if (l >= r) return;
    int m = l + (r - l) / 2;
    merge_sort(a, l, m); merge_sort(a, m + 1, r); merge_by_price(a, l, m, r);
}
static int partition_price(Garment *a, int low, int high) {
    int pivot = a[high].price, i = low - 1;
    for (int j = low; j < high; j++) {
        if (a[j].price <= pivot) {
            i++; Garment t = a[i]; a[i] = a[j]; a[j] = t;
        }
    }
    Garment t = a[i + 1]; a[i + 1] = a[high]; a[high] = t;
    return i + 1;
}
static void quick_sort(Garment *a, int low, int high) {
    if (low >= high) return;
    int pi = partition_price(a, low, high);
    quick_sort(a, low, pi - 1); quick_sort(a, pi + 1, high);
}
static int binary_search_price(const Garment *a, int n, int target_price) {
    int l = 0, r = n - 1;
    while (l <= r) {
        int mid = l + (r - l) / 2;
        if (a[mid].price == target_price) return mid;
        if (a[mid].price < target_price) l = mid + 1; else r = mid - 1;
    }
    return -1;
}

/* Graf */
static void bfs_style(int start) {
    int visited[STYLE_COUNT] = {0};
    Queue q; queue_init(&q);
    visited[start] = 1; enqueue(&q, start);
    printf("BFS (%s): ", STYLE_NAMES[start]);
    while (!queue_is_empty(&q)) {
        int u; dequeue(&q, &u);
        printf("%s", STYLE_NAMES[u]);
        for (int v = 0; v < STYLE_COUNT; v++) {
            if (STYLE_GRAPH[u][v] < INF_COST && !visited[v]) { visited[v] = 1; enqueue(&q, v); }
        }
        if (!queue_is_empty(&q)) printf(" -> ");
    }
    printf("\n");
}
static void dijkstra_style(int src, int dst) {
    int dist[STYLE_COUNT], used[STYLE_COUNT], prev[STYLE_COUNT];
    for (int i = 0; i < STYLE_COUNT; i++) { dist[i] = INF_COST; used[i] = 0; prev[i] = -1; }
    dist[src] = 0;
    for (int step = 0; step < STYLE_COUNT; step++) {
        int u = -1;
        for (int i = 0; i < STYLE_COUNT; i++) if (!used[i] && (u == -1 || dist[i] < dist[u])) u = i;
        if (u == -1 || dist[u] == INF_COST) break;
        used[u] = 1;
        for (int v = 0; v < STYLE_COUNT; v++) {
            if (!used[v] && STYLE_GRAPH[u][v] < INF_COST && dist[u] + STYLE_GRAPH[u][v] < dist[v]) {
                dist[v] = dist[u] + STYLE_GRAPH[u][v]; prev[v] = u;
            }
        }
    }
    if (dist[dst] >= INF_COST) { printf("Gecis yok.\n"); return; }
    int path[STYLE_COUNT], len = 0;
    for (int cur = dst; cur != -1; cur = prev[cur]) path[len++] = cur;
    printf("Dijkstra maliyet %d: ", dist[dst]);
    for (int i = len - 1; i >= 0; i--) printf("%s%s", STYLE_NAMES[path[i]], (i > 0) ? " -> " : "\n");
}

/* CSV & JSON */
static AvlNode *load_csv(const char *path, TrieNode *trie_root) {
    FILE *fp = fopen(path, "r");
    if (!fp) { printf("CSV acilamadi: %s\n", path); return NULL; }
    char line[256]; AvlNode *root = NULL; int line_no = 0;
    while (fgets(line, sizeof(line), fp)) {
        line_no++; if (line_no == 1) continue;
        Garment g;
        if (sscanf(line, "%d,%63[^,],%31[^,],%23[^,],%d,%d",
                   &g.id, g.name, g.category, g.color, &g.price, &g.comfort) == 6) {
            root = avl_insert(root, g);
            trie_insert(trie_root, g.name, g.id);
            trie_insert(trie_root, g.category, g.id);
        }
    }
    fclose(fp);
    return root;
}
static void save_csv_rec(AvlNode *node, FILE *fp) {
    if (!node) return;
    save_csv_rec(node->left, fp);
    fprintf(fp, "%d,%s,%s,%s,%d,%d\n", node->item.id, node->item.name, node->item.category, node->item.color, node->item.price, node->item.comfort);
    save_csv_rec(node->right, fp);
}
static int save_csv(const char *path, AvlNode *root) {
    FILE *fp = fopen(path, "w"); if (!fp) return 0;
    fprintf(fp, "id,name,category,color,price,comfort\n");
    save_csv_rec(root, fp); fclose(fp); return 1;
}
static void export_json_rec(AvlNode *node, FILE *fp, int *first) {
    if (!node) return;
    export_json_rec(node->left, fp, first);
    if (!(*first)) fprintf(fp, ",\n"); *first = 0;
    fprintf(fp, "  {\"id\":%d,\"name\":\"%s\",\"category\":\"%s\",\"color\":\"%s\",\"price\":%d,\"comfort\":%d}",
            node->item.id, node->item.name, node->item.category, node->item.color, node->item.price, node->item.comfort);
    export_json_rec(node->right, fp, first);
}
static int export_json(const char *path, AvlNode *root) {
    FILE *fp = fopen(path, "w"); if (!fp) return 0;
    fprintf(fp, "[\n"); int first = 1; export_json_rec(root, fp, &first); fprintf(fp, "\n]\n");
    fclose(fp); return 1;
}

int main(void) {
    TrieNode *trie = trie_new_node();
    AvlNode *avl = load_csv("data/wardrobe.csv", trie);
    Stack undo_stack; Queue wash_queue;
    stack_init(&undo_stack); queue_init(&wash_queue);

    int choice = -1;
    while (choice != 0) {
        printf("\n=== KAPSUL GARDIROP MOTORU ===\n");
        printf("1. Ekle  2. Sil  3. ID Ara  4. On Ek Ara(Trie)\n");
        printf("5. Sirala & Binary Search  6. Undo  7. Yikama Kuyrugu\n");
        printf("8. Stil Gecisi (BFS/Dijkstra)  9. CSV & JSON Kaydet  0. Cikis\nSecim: ");
        if (scanf("%d", &choice) != 1) break;

        if (choice == 1) {
            Garment g;
            printf("ID Ad Kategori Renk Fiyat Konfor: ");
            if (scanf("%d %63s %31s %23s %d %d", &g.id, g.name, g.category, g.color, &g.price, &g.comfort) == 6) {
                avl = avl_insert(avl, g); trie_insert(trie, g.name, g.id); trie_insert(trie, g.category, g.id);
                stack_push(&undo_stack, "ADD", g); printf("Eklendi.\n");
            }
        } else if (choice == 2) {
            int id, found = 0; printf("Silinecek ID: ");
            if (scanf("%d", &id) == 1) {
                AvlNode *t = avl_search(avl, id);
                if (t) { Garment b = t->item; avl = avl_delete(avl, id, &found); if (found) stack_push(&undo_stack, "DEL", b); printf("Silindi.\n"); }
            }
        } else if (choice == 3) {
            int id; printf("ID: ");
            if (scanf("%d", &id) == 1) { AvlNode *n = avl_search(avl, id); if (n) printf("%s (%d TL)\n", n->item.name, n->item.price); }
        } else if (choice == 4) {
            char p[64]; printf("On ek: "); if (scanf("%63s", p) == 1) trie_search_prefix(trie, avl, p);
        } else if (choice == 5) {
            Garment arr[MAX_ITEMS]; int count = 0, mode = 1, target;
            avl_collect(avl, arr, &count);
            printf("1:Merge 2:Quick -> "); scanf("%d", &mode);
            if (mode == 2) quick_sort(arr, 0, count - 1); else merge_sort(arr, 0, count - 1);
            for (int i = 0; i < count; i++) printf("  %d TL - [%d] %s\n", arr[i].price, arr[i].id, arr[i].name);
            printf("Binary Search fiyat: ");
            if (scanf("%d", &target) == 1) { int idx = binary_search_price(arr, count, target); printf(idx >= 0 ? "Bulundu: %s\n" : "Yok.\n", arr[idx].name); }
        } else if (choice == 6) {
            UndoAction act;
            if (!stack_pop(&undo_stack, &act)) printf("Undo bos.\n");
            else if (strcmp(act.type, "ADD") == 0) { int f = 0; avl = avl_delete(avl, act.item.id, &f); printf("ADD geri alindi.\n"); }
            else { avl = avl_insert(avl, act.item); printf("DEL geri alindi.\n"); }
        } else if (choice == 7) {
            int sub, id; printf("1:Ekle 2:Yika -> ");
            if (scanf("%d", &sub) == 1) {
                if (sub == 1 && scanf("%d", &id) == 1) enqueue(&wash_queue, id);
                else if (dequeue(&wash_queue, &id)) printf("Yikanan ID: %d\n", id);
            }
        } else if (choice == 8) {
            int s, d; for (int i = 0; i < STYLE_COUNT; i++) printf("%d:%s ", i, STYLE_NAMES[i]);
            printf("\nBaslangic Hedef: ");
            if (scanf("%d %d", &s, &d) == 2) { bfs_style(s); dijkstra_style(s, d); }
        } else if (choice == 9) {
            save_csv("data/wardrobe.csv", avl); export_json("data/wardrobe_export.json", avl); printf("Kaydedildi.\n");
        }
    }
    avl_free(avl); trie_free(trie);
    return 0;
}
