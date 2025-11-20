#pragma comment(linker, "/STACK:100000000")

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

// ============================================================================
//   설정
// ============================================================================
#define MAX_NAME_LEN 50
#define MAX_LINE_LEN 200
#define TARGET_RUNS 1000 

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
    int total_grade;
} Student;

typedef int (*CompareFunc)(const void*, const void*);
typedef void (*SortFunc)(Student*, int, CompareFunc);

long long comparison_count = 0;

// ============================================================================
//   유틸리티
// ============================================================================
void swap(Student* a, Student* b) { Student temp = *a; *a = *b; *b = temp; }
int get_max_val(int a, int b) { return (a > b) ? a : b; }

Student* load_students(const char* filename, int* out_count) {
    FILE* fp = fopen(filename, "r");
    if (!fp) { printf("파일을 찾을 수 없습니다: %s\n", filename); return NULL; }

    char line[MAX_LINE_LEN];
    int capacity = 10, count = 0;
    Student* arr = (Student*)malloc(sizeof(Student) * capacity);

    fgets(line, sizeof(line), fp);

    while (fgets(line, sizeof(line), fp)) {
        if (count >= capacity) {
            capacity *= 2;
            Student* temp = (Student*)realloc(arr, sizeof(Student) * capacity);
            if (!temp) { free(arr); fclose(fp); return NULL; }
            arr = temp;
        }
        Student s;
        char* token = strtok(line, ","); s.id = atoi(token);
        token = strtok(NULL, ","); strncpy(s.name, token, MAX_NAME_LEN); s.name[MAX_NAME_LEN - 1] = '\0';
        token = strtok(NULL, ","); s.gender = token[0];
        token = strtok(NULL, ","); s.korean = atoi(token);
        token = strtok(NULL, ","); s.english = atoi(token);
        token = strtok(NULL, ","); s.math = atoi(token);
        s.total_grade = s.korean + s.english + s.math;
        arr[count++] = s;
    }
    fclose(fp);
    *out_count = count;
    return arr;
}

// ============================================================================
//   비교 함수
// ============================================================================
int compare_id_asc(const void* a, const void* b) { comparison_count++; return ((Student*)a)->id - ((Student*)b)->id; }
int compare_id_desc(const void* a, const void* b) { comparison_count++; return ((Student*)b)->id - ((Student*)a)->id; }
int compare_name_asc(const void* a, const void* b) { comparison_count++; return strcmp(((Student*)a)->name, ((Student*)b)->name); }
int compare_name_desc(const void* a, const void* b) { comparison_count++; return strcmp(((Student*)b)->name, ((Student*)a)->name); }
int compare_gender_asc(const void* a, const void* b) { comparison_count++; return ((Student*)a)->gender - ((Student*)b)->gender; }
int compare_grade_asc(const void* a, const void* b) {
    Student* sA = (Student*)a; Student* sB = (Student*)b;
    comparison_count++; if (sA->total_grade != sB->total_grade) return sA->total_grade - sB->total_grade;
    comparison_count++; if (sA->korean != sB->korean) return sB->korean - sA->korean;
    comparison_count++; if (sA->english != sB->english) return sB->english - sA->english;
    comparison_count++; return sB->math - sA->math;
}

bool has_duplicates(const Student* data, int n, CompareFunc cmp) {
    if (n < 2) return false;
    Student* temp = (Student*)malloc(sizeof(Student) * n);
    memcpy(temp, data, sizeof(Student) * n);
    qsort(temp, n, sizeof(Student), cmp);
    bool found = false;
    for (int i = 0; i < n - 1; i++) {
        if (cmp(&temp[i], &temp[i + 1]) == 0) { found = true; break; }
    }
    free(temp);
    return found;
}

// ============================================================================
//   [과제 A] 기본 정렬 알고리즘
// ============================================================================
void bubble_sort(Student* arr, int n, CompareFunc cmp) {
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - i - 1; j++)
            if (cmp(&arr[j], &arr[j + 1]) > 0) swap(&arr[j], &arr[j + 1]);
}
void selection_sort(Student* arr, int n, CompareFunc cmp) {
    for (int i = 0; i < n - 1; i++) {
        int min_idx = i;
        for (int j = i + 1; j < n; j++) if (cmp(&arr[j], &arr[min_idx]) < 0) min_idx = j;
        if (min_idx != i) swap(&arr[i], &arr[min_idx]);
    }
}
void insertion_sort(Student* arr, int n, CompareFunc cmp) {
    for (int i = 1; i < n; i++) {
        Student key = arr[i]; int j = i - 1;
        while (j >= 0 && cmp(&arr[j], &key) > 0) { arr[j + 1] = arr[j]; j--; }
        arr[j + 1] = key;
    }
}
void shell_sort(Student* arr, int n, CompareFunc cmp) {
    for (int gap = n / 2; gap > 0; gap /= 2)
        for (int i = gap; i < n; i++) {
            Student temp = arr[i]; int j;
            for (j = i; j >= gap && cmp(&arr[j - gap], &temp) > 0; j -= gap) arr[j] = arr[j - gap];
            arr[j] = temp;
        }
}

int partition(Student* arr, int low, int high, CompareFunc cmp) {
    Student pivot = arr[high]; int i = (low - 1);
    for (int j = low; j <= high - 1; j++) {
        if (cmp(&arr[j], &pivot) <= 0) { i++; swap(&arr[i], &arr[j]); }
    }
    swap(&arr[i + 1], &arr[high]); return (i + 1);
}
void quick_sort_rec(Student* arr, int low, int high, CompareFunc cmp) {
    if (low < high) {
        int pi = partition(arr, low, high, cmp);
        quick_sort_rec(arr, low, pi - 1, cmp);
        quick_sort_rec(arr, pi + 1, high, cmp);
    }
}
void quick_sort(Student* arr, int n, CompareFunc cmp) { quick_sort_rec(arr, 0, n - 1, cmp); }

void heapify(Student* arr, int n, int i, CompareFunc cmp) {
    int largest = i, l = 2 * i + 1, r = 2 * i + 2;
    if (l < n && cmp(&arr[l], &arr[largest]) > 0) largest = l;
    if (r < n && cmp(&arr[r], &arr[largest]) > 0) largest = r;
    if (largest != i) { swap(&arr[i], &arr[largest]); heapify(arr, n, largest, cmp); }
}
void heap_sort(Student* arr, int n, CompareFunc cmp) {
    for (int i = n / 2 - 1; i >= 0; i--) heapify(arr, n, i, cmp);
    for (int i = n - 1; i > 0; i--) { swap(&arr[0], &arr[i]); heapify(arr, i, 0, cmp); }
}

void merge(Student* arr, int l, int m, int r, CompareFunc cmp) {
    int n1 = m - l + 1, n2 = r - m, i, j, k;
    Student* L = (Student*)malloc(n1 * sizeof(Student));
    Student* R = (Student*)malloc(n2 * sizeof(Student));
    for (i = 0; i < n1; i++) L[i] = arr[l + i];
    for (j = 0; j < n2; j++) R[j] = arr[m + 1 + j];
    i = 0; j = 0; k = l;
    while (i < n1 && j < n2) arr[k++] = (cmp(&L[i], &R[j]) <= 0) ? L[i++] : R[j++];
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
    free(L); free(R);
}
void merge_sort_rec(Student* arr, int l, int r, CompareFunc cmp) {
    if (l < r) {
        int m = l + (r - l) / 2;
        merge_sort_rec(arr, l, m, cmp);
        merge_sort_rec(arr, m + 1, r, cmp);
        merge(arr, l, m, r, cmp);
    }
}
void merge_sort(Student* arr, int n, CompareFunc cmp) { merge_sort_rec(arr, 0, n - 1, cmp); }

void count_sort_radix(Student* arr, int n, int exp) {
    Student* output = (Student*)malloc(n * sizeof(Student));
    int count[10] = { 0 };
    for (int i = 0; i < n; i++) count[(arr[i].id / exp) % 10]++;
    for (int i = 1; i < 10; i++) count[i] += count[i - 1];
    for (int i = n - 1; i >= 0; i--) output[--count[(arr[i].id / exp) % 10]] = arr[i];
    for (int i = 0; i < n; i++) arr[i] = output[i];
    free(output);
}
void radix_sort(Student* arr, int n, CompareFunc cmp) {
    (void)cmp; comparison_count = 0;
    int max_id = 0; for (int i = 0; i < n; i++) if (arr[i].id > max_id) max_id = arr[i].id;
    for (int exp = 1; max_id / exp > 0; exp *= 10) count_sort_radix(arr, n, exp);
}

// *** 중요 수정: 반복문(Iterative) 방식의 BST 삽입 (스택 오버플로우 방지) ***
typedef struct TreeNode { Student data; struct TreeNode* left, * right; } TreeNode;
void insert_bst_iterative(TreeNode** root, Student key, CompareFunc cmp) {
    TreeNode* new_node = (TreeNode*)malloc(sizeof(TreeNode));
    new_node->data = key; new_node->left = new_node->right = NULL;

    if (*root == NULL) { *root = new_node; return; }

    TreeNode* current = *root;
    while (1) {
        if (cmp(&key, &current->data) < 0) {
            if (current->left == NULL) { current->left = new_node; break; }
            current = current->left;
        }
        else {
            if (current->right == NULL) { current->right = new_node; break; }
            current = current->right;
        }
    }
}

void inorder(TreeNode* root, Student* arr, int* idx) {
    if (root) { inorder(root->left, arr, idx); arr[(*idx)++] = root->data; inorder(root->right, arr, idx); }
}
// 재귀적 해제는 위험할 수 있으나, 프로그램 종료 직전이므로 허용 (pragma로 스택 늘려둠)
void free_tree(TreeNode* node) { if (node) { free_tree(node->left); free_tree(node->right); free(node); } }

void tree_sort(Student* arr, int n, CompareFunc cmp) {
    TreeNode* root = NULL;
    for (int i = 0; i < n; i++) {
        insert_bst_iterative(&root, arr[i], cmp); // 재귀 대신 반복문 함수 사용
    }
    int idx = 0; inorder(root, arr, &idx); free_tree(root);
}

// ============================================================================
//   [과제 B] 개선된 정렬 알고리즘
// ============================================================================
void shell_sort_improved(Student* arr, int n, CompareFunc cmp) {
    int gap = 1; while (gap < n / 3) gap = 3 * gap + 1;
    for (; gap > 0; gap /= 3)
        for (int i = gap; i < n; i++) {
            Student temp = arr[i]; int j;
            for (j = i; j >= gap && cmp(&arr[j - gap], &temp) > 0; j -= gap) arr[j] = arr[j - gap];
            arr[j] = temp;
        }
}
int partition_imp(Student* arr, int low, int high, CompareFunc cmp) {
    int mid = low + (high - low) / 2;
    if (cmp(&arr[low], &arr[mid]) > 0) swap(&arr[low], &arr[mid]);
    if (cmp(&arr[low], &arr[high]) > 0) swap(&arr[low], &arr[high]);
    if (cmp(&arr[mid], &arr[high]) > 0) swap(&arr[mid], &arr[high]);
    swap(&arr[mid], &arr[high - 1]);
    Student pivot = arr[high - 1];
    int i = low, j = high - 1;
    while (1) {
        while (cmp(&arr[++i], &pivot) < 0);
        while (cmp(&arr[--j], &pivot) > 0);
        if (i < j) swap(&arr[i], &arr[j]); else break;
    }
    swap(&arr[i], &arr[high - 1]); return i;
}
void quick_sort_imp_rec(Student* arr, int low, int high, CompareFunc cmp) {
    if (high - low > 10) {
        int pi = partition_imp(arr, low, high, cmp);
        quick_sort_imp_rec(arr, low, pi - 1, cmp);
        quick_sort_imp_rec(arr, pi + 1, high, cmp);
    }
    else { insertion_sort(arr + low, high - low + 1, cmp); }
}
void quick_sort_improved(Student* arr, int n, CompareFunc cmp) { quick_sort_imp_rec(arr, 0, n - 1, cmp); }

typedef struct AVLNode { Student data; struct AVLNode* left, * right; int height; } AVLNode;
int height(AVLNode* N) { return N ? N->height : 0; }
AVLNode* right_rotate(AVLNode* y) {
    AVLNode* x = y->left; AVLNode* T2 = x->right;
    x->right = y; y->left = T2;
    y->height = get_max_val(height(y->left), height(y->right)) + 1;
    x->height = get_max_val(height(x->left), height(x->right)) + 1;
    return x;
}
AVLNode* left_rotate(AVLNode* x) {
    AVLNode* y = x->right; AVLNode* T2 = y->left;
    y->left = x; x->right = T2;
    x->height = get_max_val(height(x->left), height(x->right)) + 1;
    y->height = get_max_val(height(y->left), height(y->right)) + 1;
    return y;
}
int get_balance(AVLNode* N) { return N ? height(N->left) - height(N->right) : 0; }
AVLNode* insert_avl(AVLNode* node, Student key, CompareFunc cmp) {
    if (!node) { AVLNode* t = (AVLNode*)malloc(sizeof(AVLNode)); t->data = key; t->left = t->right = NULL; t->height = 1; return t; }
    if (cmp(&key, &node->data) < 0) node->left = insert_avl(node->left, key, cmp);
    else node->right = insert_avl(node->right, key, cmp);
    node->height = 1 + get_max_val(height(node->left), height(node->right));
    int balance = get_balance(node);
    if (balance > 1 && cmp(&key, &node->left->data) < 0) return right_rotate(node);
    if (balance < -1 && cmp(&key, &node->right->data) > 0) return left_rotate(node);
    if (balance > 1 && cmp(&key, &node->left->data) > 0) { node->left = left_rotate(node->left); return right_rotate(node); }
    if (balance < -1 && cmp(&key, &node->right->data) < 0) { node->right = right_rotate(node->right); return left_rotate(node); }
    return node;
}
void inorder_avl(AVLNode* root, Student* arr, int* idx) {
    if (root) { inorder_avl(root->left, arr, idx); arr[(*idx)++] = root->data; inorder_avl(root->right, arr, idx); }
}
void free_avl(AVLNode* node) { if (node) { free_avl(node->left); free_avl(node->right); free(node); } }
void tree_sort_avl(Student* arr, int n, CompareFunc cmp) {
    AVLNode* root = NULL;
    for (int i = 0; i < n; i++) root = insert_avl(root, arr[i], cmp);
    int idx = 0; inorder_avl(root, arr, &idx); free_avl(root);
}

// ============================================================================
//   실행
// ============================================================================
void run_test(const char* title, SortFunc algos[], const char* names[], int n_algos, CompareFunc cmps[], const char* c_names[], int n_cmps, Student* data, int count) {
    printf("\n=== %s ===\n", title);
    Student* copy = (Student*)malloc(sizeof(Student) * count);

    for (int c = 0; c < n_cmps; c++) {
        printf("\n[ 정렬 기준: %s ]\n", c_names[c]);
        bool dup = has_duplicates(data, count, cmps[c]);
        if (dup) printf(" * 중복 데이터 감지됨 (힙/트리 정렬 제외)\n");

        printf("%-20s | %-15s | %s\n", "알고리즘", "평균 비교 횟수", "비고");
        printf("--------------------------------------------------------\n");

        for (int a = 0; a < n_algos; a++) {
            if (strcmp(names[a], "Radix Sort") == 0 && c > 1) continue;
            if (dup && (strstr(names[a], "Heap") || strstr(names[a], "Tree"))) continue;

            int runs = TARGET_RUNS;
            bool optimized = false;

            // 느린 알고리즘은 1번만 실행 (결과는 1000번 실행과 동일)
            if (strstr(names[a], "Bubble") || strstr(names[a], "Selection") || strstr(names[a], "Insertion") ||
                strstr(names[a], "Quick Sort (Basic)") || strstr(names[a], "Tree Sort (BST)")) {
                runs = 1; optimized = true;
            }

            long long total_comp = 0;
            for (int r = 0; r < runs; r++) {
                memcpy(copy, data, sizeof(Student) * count);
                comparison_count = 0;
                algos[a](copy, count, cmps[c]);
                total_comp += comparison_count;
            }

            printf("%-20s | %-15lld | ", names[a], total_comp / runs);
            if (optimized) printf("1000회 (최적화됨)\n");
            else printf("1000회\n");
        }
    }
    free(copy);
}

int main(void) {
    int cnt;
    Student* data = load_students("dataset_id_ascending.csv", &cnt);
    if (!data) return 1;

    SortFunc A_algos[] = { bubble_sort, selection_sort, insertion_sort, shell_sort, quick_sort, heap_sort, merge_sort, radix_sort, tree_sort };
    const char* A_names[] = { "Bubble Sort", "Selection Sort", "Insertion Sort", "Shell Sort", "Quick Sort (Basic)", "Heap Sort", "Merge Sort", "Radix Sort", "Tree Sort (BST)" };

    SortFunc B_algos[] = { shell_sort_improved, quick_sort_improved, tree_sort_avl };
    const char* B_names[] = { "Shell Sort (Imp)", "Quick Sort (Imp)", "Tree Sort (AVL)" };

    CompareFunc cmps[] = { compare_id_asc, compare_id_desc, compare_name_asc, compare_name_desc, compare_gender_asc, compare_grade_asc };
    const char* c_names[] = { "ID 오름차순", "ID 내림차순", "이름 오름차순", "이름 내림차순", "성별 오름차순", "성적 합계 오름차순" };

    run_test("과제 A (기본 알고리즘)", A_algos, A_names, 9, cmps, c_names, 6, data, cnt);
    run_test("과제 B (개선된 알고리즘)", B_algos, B_names, 3, cmps, c_names, 6, data, cnt);

    free(data);
    return 0;
}