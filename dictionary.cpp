#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <unistd.h>
#include <ctype.h>

#define MAX_WORD_LEN 500
#define HASH_TABLE_SIZE 500

/***************************************
 *        STRUCT DEFINITIONS           *
 ***************************************/

typedef struct Word{
    char ind[MAX_WORD_LEN];
    char eng[MAX_WORD_LEN];
    struct Word *next;
}Word;

// Struct StackNode digunakan untuk menyimpan undo deletion
// Stack menggunakan linked list
typedef struct StackNode{
    Word word;
    struct StackNode *next;
}StackNode;

// Struct QueueNode digunakan untuk menyimpan log pencarian
// Queue menggunakan linked list
typedef struct QueueNode{
    char query[MAX_WORD_LEN];
    struct QueueNode *next;
}QueueNode;

// Struct untuk versi kata Inggris dari suatu kata Indonesia
// Doubly Linked List di dalam Linked List
typedef struct Version{
    char eng[MAX_WORD_LEN];
    struct Version *prev, *next;
}Version;

typedef struct VersionHistory{
    char ind[MAX_WORD_LEN];
    Version *current;
    struct VersionHistory *next;
}VersionHistory;

// Hash Table digunakan untuk pencarian cepat kata
// Array of Linked List (Hash Table)
typedef struct HashNode{
    char ind[MAX_WORD_LEN];
    char eng[MAX_WORD_LEN];
    struct HashNode *next;
}HashNode;

// BST Node untuk menghitung jumlah kata (simplified)
typedef struct BSTNode{
    char word[MAX_WORD_LEN];
    char translation[MAX_WORD_LEN];
    struct BSTNode *left, *right;
}BSTNode;

/***************************************
 *        FUNCTION PROTOTYPES		   *
 ***************************************/
 
void toLowerStr(char *dest, const char *src);
void insertWord(const char *ind, const char *eng, bool save);
void displayWords();
void pushUndo(Word *word);
void enqueue(const char *query);
void displaySearchLog();
void saveVersion(const char *ind, const char *eng);
void displayVersionHistory(const char *ind);
int hashFunction(const char *str);
void insertHash(const char *ind, const char *eng);
char *searchHash(const char *ind);
int countWordsBST(BSTNode* root);
void freeBST(BSTNode* root);
void inOrderBST(BSTNode* root);
void countWordsInDictionary();
void displayWordsAlphabetically();
void loadWordsFromFile();
void saveWordsToFile();
void searchWord();
void prefixSearch(const char *prefix);
void deleteFromHash(const char *ind);
void deleteWord();
void undoDelete();
void editWord();

Word *dictionary = NULL;

// Fungsi untuk mengubah string ke huruf kecil
void toLowerStr(char *dest, const char *src){
    while (*src){
        *dest++ = tolower((unsigned char)*src++);
    }
    *dest = '\0';
}

 // Menyimpan kata yang sudah diinsert, edit, atau delete ke file jika program diterminate
void saveWordsToFile() {
    FILE *file = fopen("words.txt", "w");
    if (!file) {
        perror("Failed to open words.txt for writing");
        return;
    }

    Word *temp = dictionary;
    while (temp) {
        // Ensure both words are under the limit (including space for null terminator)
        if (strlen(temp->ind) < MAX_WORD_LEN && strlen(temp->eng) < MAX_WORD_LEN) {
            fprintf(file, "%s %s\n", temp->ind, temp->eng);
        }
        temp = temp->next;
    }

    fclose(file);
}

// Fungsi menambahkan kata baru ke linked list jika belum ada
void insertWord(const char *ind, const char *eng, bool save){
    Word *temp = dictionary;
    while (temp){
        if (strcasecmp(temp->ind, ind) == 0 && strcasecmp(temp->eng, eng) == 0){
            return;
        }
        temp = temp->next;
    }

    Word *newWord = (Word *)malloc(sizeof(Word));
    strcpy(newWord->ind, ind);
    strcpy(newWord->eng, eng);
    newWord->next = dictionary;
    dictionary = newWord;
    
    if(save){
    	saveWordsToFile();
	}
}

// Fungsi untuk menampilkan semua kata di linked list
void displayWords(){
    Word *temp = dictionary;
    printf("\n== All Words (not yet sorted) ==\n");
    printf("%-20s    %s\n", "Indonesian", "English");
    printf("%-20s    %s\n", "----------", "-------");
    while (temp){
    	printf("%-20s    %s\n", temp->ind, temp->eng);
        temp = temp->next;
    }
}

// Fungsi struct untuk mencari dan menghapus kata dari linked list
Word* findAndRemoveWord(const char *ind){
    char loweredInd[MAX_WORD_LEN];
    toLowerStr(loweredInd, ind);

    Word *prev = NULL, *curr = dictionary;
    while (curr){
        if (_stricmp(curr->ind, loweredInd) == 0){
            if (prev)
                prev->next = curr->next;
            else
                dictionary = curr->next;
                deleteFromHash(loweredInd);
            return curr;
        }
        prev = curr;
        curr = curr->next;
    }
    return NULL;
}

StackNode *undoStack = NULL;

// Fungsi untuk push data ke stack
void pushUndo(Word *word){
    StackNode *node = (StackNode *)malloc(sizeof(StackNode));
    node->word = *word;
    node->next = undoStack;
    undoStack = node;
}

// Struct untuk pop data dari stack
Word *popUndo(){
    if (!undoStack) return NULL;
    StackNode *temp = undoStack;
    undoStack = undoStack->next;
    Word *restored = (Word *)malloc(sizeof(Word));
    *restored = temp->word;
    free(temp);
    return restored;
}

QueueNode *front = NULL, *rear = NULL;

// Fungsi untuk menambahkan query ke queue
void enqueue(const char *query){
    QueueNode *node = (QueueNode *)malloc(sizeof(QueueNode));
    strcpy(node->query, query);
    node->next = NULL;
    if (!rear) front = rear = node;
    else{
        rear->next = node;
        rear = node;
    }
}

// Fungsi untuk menampilkan semua log pencarian
void displaySearchLog(){
    QueueNode *temp = front;
    int idx = 1;
    while (temp){
        printf("%d. %s\n", idx++, temp->query);
        temp = temp->next;
    }
}

// Fungsi untuk mengambil query berdasarkan posisi
char *getSearchLogItem(int position){
    QueueNode *temp = front;
    int idx = 1;
    while (temp){
        if (idx == position) return temp->query;
        temp = temp->next;
        idx++;
    }
    return NULL;
}

VersionHistory *versionList = NULL;

// Fungsi untuk menyimpan versi baru
void saveVersion(const char *ind, const char *eng){
    char loweredInd[MAX_WORD_LEN];
    toLowerStr(loweredInd, ind);

    VersionHistory *vh = versionList;
    while (vh && strcasecmp(vh->ind, loweredInd) != 0)
        vh = vh->next;

    if (!vh){
        vh = (VersionHistory *)malloc(sizeof(VersionHistory));
        strcpy(vh->ind, loweredInd);
        vh->current = NULL;
        vh->next = versionList;
        versionList = vh;
    }

    Version *ver = (Version *)malloc(sizeof(Version));
    strcpy(ver->eng, eng);
    ver->next = NULL;
    ver->prev = vh->current;
    if (vh->current)
        vh->current->next = ver;
    vh->current = ver;
}

// Fungsi untuk menampilkan history versi
void displayVersionHistory(const char *ind){
    char loweredInd[MAX_WORD_LEN];
    toLowerStr(loweredInd, ind);

    VersionHistory *vh = versionList;
    while (vh && strcasecmp(vh->ind, loweredInd) != 0)
        vh = vh->next;
    if (!vh){
        printf("No version history found.\n");
        return;
    }
    Version *ver = vh->current;
    printf("Version history for %s:\n", ind);
    while (ver){
        printf("- %s\n", ver->eng);
        ver = ver->prev;
    }
}

HashNode *hashTable[HASH_TABLE_SIZE];

// Fungsi hash untuk kata
int hashFunction(const char *str){
    int hash = 0;
    for (int i = 0; str[i]; i++)
        hash = (hash * 31 + tolower((unsigned char)str[i])) % HASH_TABLE_SIZE;
    return hash;
}

// Fungsi untuk menambahkan ke hash table
void insertHash(const char *ind, const char *eng){
    int idx = hashFunction(ind);
    HashNode *temp = hashTable[idx];

    while (temp){
        if (_stricmp(temp->ind, ind) == 0 && _stricmp(temp->eng, eng) == 0){
            return;
        }
        temp = temp->next;
    }

    HashNode *node = (HashNode *)malloc(sizeof(HashNode));
    strcpy(node->ind, ind);
    strcpy(node->eng, eng);
    node->next = hashTable[idx];
    hashTable[idx] = node;
}

// Mencari kata di hash table
char *searchHash(const char *ind){
    int idx = hashFunction(ind);
    HashNode *temp = hashTable[idx];
    while (temp){
        if (strcasecmp(temp->ind, ind) == 0)
            return temp->eng;
        temp = temp->next;
    }
    return NULL;
}

// Struct membuat node BST baru
BSTNode* newBSTNode(const char *word, const char *translation){
    BSTNode* node = (BSTNode*)malloc(sizeof(BSTNode));
    strcpy(node->word, word);
    strcpy(node->translation, translation);
    node->left = node->right = NULL;
    return node;
}

// Struct memasukkan kata ke BST (untuk dictionary, setiap kata sudah unik)
BSTNode* insertBST(BSTNode* node, const char *word, const char *translation){
    if (node == NULL) return newBSTNode(word, translation);
    
    int cmp = strcasecmp(word, node->word);
    if (cmp < 0){
        node->left = insertBST(node->left, word, translation);
    } else if (cmp > 0){
        node->right = insertBST(node->right, word, translation);
    }
    // Jika cmp == 0, kata sudah ada, tidak perlu insert (skip)
    return node;
}

// Struct menghitung total kata dalam BST
int countWordsBST(BSTNode* root){
    if (root == NULL) return 0;
    return 1 + countWordsBST(root->left) + countWordsBST(root->right);
}

// Fungsi untuk membebaskan memori BST
void freeBST(BSTNode* root){
    if (root == NULL) return;
    freeBST(root->left);
    freeBST(root->right);
    free(root);
}

// Menampilkan BST dalam urutan alfabetis (in-order traversal)
void inOrderBST(BSTNode* root){
    if (root == NULL) return;
    inOrderBST(root->left);
    printf("%-20s    %s\n", root->word, root->translation);
    inOrderBST(root->right);
}

// Fungsi untuk menghitung jumlah kata menggunakan BST
void countWordsInDictionary(){
    BSTNode* root = NULL;
    Word* temp = dictionary;
    
    // Membangun BST dari linked list dictionary
    while (temp != NULL){
        root = insertBST(root, temp->ind, temp->eng);
        temp = temp->next;
    }
    
    int totalWords = countWordsBST(root);
    
    printf("\nTotal words in dictionary: %d\n", totalWords);
    
    // Penting: Membebaskan memori BST setelah digunakan
    freeBST(root);
}

// Fungsi untuk menampilkan kata dalam urutan alfabetis menggunakan BST
void displayWordsAlphabetically(){
    BSTNode* root = NULL;
    Word* temp = dictionary;
    
    if (dictionary == NULL){
        printf("Dictionary is empty!\n");
        return;
    }
    
    printf("\nBuilding BST for alphabetical sorting...\n");
    
    // Membangun BST dari linked list dictionary
    while (temp != NULL){
        root = insertBST(root, temp->ind, temp->eng);
        temp = temp->next;
    }
    
    printf("\n=== Words in Alphabetical Order ===\n");
    printf("%-20s    %s\n", "Indonesian", "English");
    printf("%-20s    %s\n", "----------", "-------");
    inOrderBST(root);
    
    // Membebaskan memori BST setelah digunakan
    freeBST(root);
}


// Memuat kata dari file ke dictionary
void loadWordsFromFile(){
    FILE *file = fopen("words.txt", "r");
    if (!file){
        char cwd[1024];
        getcwd(cwd, sizeof(cwd));
        fprintf(stderr, "Failed to open file in directory: %s\n", cwd);
        perror("Error");
        return;
    }

    char ind[MAX_WORD_LEN], eng[MAX_WORD_LEN];
    char loweredInd[MAX_WORD_LEN], loweredEng[MAX_WORD_LEN];
    
    while (fscanf(file, "%499s %499s", ind, eng) == 2) {
        if (strlen(ind) >= MAX_WORD_LEN || strlen(eng) >= MAX_WORD_LEN) {
            fprintf(stderr, "Skipped long word: %s %s\n", ind, eng);
            continue;
        }

        toLowerStr(loweredInd, ind);
        toLowerStr(loweredEng, eng);

        if (searchHash(loweredInd)) {
            continue;
        }

        insertWord(loweredInd, loweredEng, false);
        insertHash(loweredInd, loweredEng);
    }

    fclose(file);
}

// Function untuk mencari kata melalui dua jalur, memilih kata dari search log atau memasukkan kata baru
void searchWord(){
    int choice;
    char line[MAX_WORD_LEN];

    displaySearchLog();
    printf("\nEnter search log number or 0 to enter a new word: ");

    if (fgets(line, sizeof(line), stdin) != NULL){
        line[strcspn(line, "\n")] = '\0';
        if (sscanf(line, "%d", &choice) != 1){
            printf("Invalid input. Enter a valid number.\n");
            return;
        }
    } else{
        printf("Failed to read input.\n");
        return;
    }

    char ind[MAX_WORD_LEN], loweredInd[MAX_WORD_LEN];

    if (choice == 0){
        printf("Enter Indonesian word: ");
        if (fgets(ind, sizeof(ind), stdin) == NULL) 
		{
            printf("Failed to read input.\n");
            return;
        }
        ind[strcspn(ind, "\n")] = '\0';
    }else {
        char *logWord = getSearchLogItem(choice);
        if (!logWord) 
		{
            printf("Invalid choice.\n");
            return;
        }
        strcpy(ind, logWord);
    }

    enqueue(ind);
    toLowerStr(loweredInd, ind);
    char *eng = searchHash(loweredInd);
    if (eng) 
	{
        printf("%s -> %s\n", ind, eng);
    } else {
        printf("Word not found.\n");
    }
}

// Function untuk menampilkan seluruh entri kamus yang awalan Bahasa Indonesianya cocok dengan prefix
void prefixSearch(const char *prefix){
    Word *temp = dictionary;
    bool found = false;
    printf("Words starting with \"%s\":\n", prefix);
    while (temp){
        if (strncasecmp(temp->ind, prefix, strlen(prefix)) == 0){
            printf("%s -> %s\n", temp->ind, temp->eng);
            found = true;
        }
        temp = temp->next;
    }
    if (!found){
        printf("No matches found.\n");
    }
}

// Function untuk menghapus satu entri dari struktur hash table saja (tanpa menyentuh linked list kamus)
void deleteFromHash(const char *ind) {
    int idx = hashFunction(ind);
    HashNode *temp = hashTable[idx], *prev = NULL;
    while (temp) {
        if (strcasecmp(temp->ind, ind) == 0) {
            if (prev)
                prev->next = temp->next;
            else
                hashTable[idx] = temp->next;
            free(temp);
            return;
        }
        prev = temp;
        temp = temp->next;
    }
}

// Function untuk menghapus entri dari kamus dan menyiapkan fitur undo
void deleteWord(){
    char ind[MAX_WORD_LEN];
    printf("\nEnter Indonesian word to delete: ");
    scanf("%s", ind);
    Word *deleted = findAndRemoveWord(ind);
    if (deleted) {
        pushUndo(deleted);
        printf("Deleted %s -> %s\n", deleted->ind, deleted->eng);
        saveWordsToFile();
    } else {
        printf("Word not found.\n");
    }
}

// Function untuk membatalkan penghapusan terakhir
void undoDelete() {
    Word *restored = popUndo();
    if (restored) {
        insertWord(restored->ind, restored->eng, true);
        insertHash(restored->ind, restored->eng);
        printf("\nRestored %s -> %s\n", restored->ind, restored->eng);
        saveWordsToFile();
    } else {
        printf("\nNo word to undo.\n");
    }
}

// Function untuk memperbarui terjemahan Bahasa Inggris
void editWord(){
    char ind[MAX_WORD_LEN], loweredInd[MAX_WORD_LEN], newEng[MAX_WORD_LEN], loweredEng[MAX_WORD_LEN];
    printf("\nEnter Indonesian word to edit: ");
    scanf("%s", ind);
    toLowerStr(loweredInd, ind);
    Word *temp = dictionary;
    while (temp){
        if (_stricmp(temp->ind, loweredInd) == 0){
            printf("Current translation: %s\n", temp->eng);
            printf("Enter new English translation: ");
            scanf("%s", newEng); 
			toLowerStr(loweredEng, newEng);
			
            saveVersion(ind, temp->eng);
            strcpy(temp->eng, loweredEng);
            
            
            int idx = hashFunction(loweredInd);
            HashNode *hashTemp = hashTable[idx];
            while (hashTemp) {
                if (strcasecmp(hashTemp->ind, loweredInd) == 0) {
                    strcpy(hashTemp->eng, loweredEng);
                    break;
                }
                hashTemp = hashTemp->next;
            }
            
            saveWordsToFile();
            
            printf("Updated successfully.\n");
            return;
        }
        temp = temp->next;
    }
    printf("Word not found.\n");
}

void menu(){
puts(",------.  ,--.        ,--.  ,--.");                                        
puts("|  .-.  \\ `--' ,---.,-'  '-.`--' ,---. ,--,--,  ,--,--.,--.--.,--. ,--."); 
puts("|  |  \\  :,--.| .--''-.  .-',--.| .-. ||      \\' ,-.  ||  .--' \\  '  /");  
puts("|  '--'  /|  |\\ `--.  |  |  |  |' '-' '|  ||  |\\ '-'  ||  |     \\   '");   
puts("`-------' `--' `---'  `--'  `--' `---' `--''--' `--`--'`--'   .-'  /");    
puts(",--.           ,--.                             ,--.          `---'        ,------.               ,--.,--.       ,--.      ");   
puts("|  |,--,--,  ,-|  | ,---. ,--,--,  ,---.  ,---. `--' ,--,--.    ,-----.    |  .---',--,--,  ,---. |  |`--' ,---. |  ,---. "); 
puts("|  ||      \\' .-. || .-. ||      \\| .-. :(  .-' ,--.' ,-.  |    '-----'    |  `--, |      \\| .-. ||  |,--.(  .-' |  .-.  |"); 
puts("|  ||  ||  |\\ `-' |' '-' '|  ||  |\\   --..-'  `)|  |\\ '-'  |               |  `---.|  ||  |' '-' '|  ||  |.-'  `)|  | |  |"); 
puts("`--'`--''--' `---'  `---' `--''--' `----'`----' `--' `--`--'               `------'`--''--'.`-  / `--'`--'`----' `--' `--'"); 
puts("                                                                                           `---'                        ");
printf("\n");
puts("Full screen please.");
}

int main() {
	menu();
    loadWordsFromFile();
    int choice;
    do {
        printf("\n");
        printf("+---------------------------------------------------------+\n");
        printf("|                   DICTIONARY MENU                       |\n");
        printf("|---------------------------------------------------------|\n");
        printf("|  1. Insert Word                                         |\n");
        printf("|  2. Show All Words                                      |\n");
        printf("|  3. Show Words Alphabetically (BST)                     |\n");
        printf("|  4. Show Version History                                |\n");
        printf("|  5. Edit Word                                           |\n");
        printf("|  6. Search Word                                         |\n");
        printf("|  7. Delete Word                                         |\n");
        printf("|  8. Undo Delete                                         |\n");
        printf("|  9. Count Words (BST)                                   |\n");
        printf("|  10. Exit                                               |\n");
        printf("|---------------------------------------------------------|\n");
        printf("Choose: ");
        scanf("%d", &choice);

        switch (choice) {
        	case 1: {
			    char kataInd[100]; 
			    char kataEng[100];
			    char loweredInd[100];
			    char loweredEng[100];
			    
			    printf("\nEnter the Indonesian word you want (one word): "); 
			    scanf("%s", kataInd);
			    printf("Enter the meaning of the word in English (one word): "); 
			    scanf("%s", kataEng);
			    
			    toLowerStr(loweredInd, kataInd);
			    toLowerStr(loweredEng, kataEng);
			    
			    insertWord(loweredInd, loweredEng, true);
			    insertHash(loweredInd, loweredEng);
			    
			    FILE *file = fopen("words.txt", "a");
			    if (file) {
			        fprintf(file, "%s %s\n", loweredInd, loweredEng);
			        fclose(file);
			        printf("Word saved to file successfully.\n");
			        printf("Added: %s -> %s\n", loweredInd, loweredEng);
			    } else {
			        perror("Failed to open words.txt for appending");
			    }
			    break;
			}
			case 2: displayWords(); break;
			case 3: displayWordsAlphabetically(); break;
			case 4: {
                char ind[MAX_WORD_LEN];
                printf("\nEnter Indonesian word: ");
                scanf("%s", ind);
                displayVersionHistory(ind);
                break;
            }
            case 5: editWord(); break;
            case 6: {
            	int op;
            	printf("1. Full Word(s)"
					   "\n2. Words starting with...");
				printf("\n\nChoose: ");
				scanf("%d", &op);
				while ((getchar()) != '\n');  // flush newline
				if(op == 1) {
	    			searchWord();
				} else {
					char prefix[MAX_WORD_LEN];
					printf("Enter prefix: ");
					scanf("%s", prefix);
					prefixSearch(prefix);
				} 
					break;
			}
            case 7: deleteWord(); break; 
            case 8: undoDelete(); break;
            case 9: countWordsInDictionary(); break;
			case 10: printf("Exiting...\n"); break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 10);
    return 0;
}
