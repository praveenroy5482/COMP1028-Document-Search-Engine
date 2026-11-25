#ifndef SEARCH_ENGINE_H
#define SEARCH_ENGINE_H

// shared limits and array sizes for the search engine
#define MAX_WORD_LEN 64
#define MAX_PATH_LEN 260
#define MAX_TITLE_LEN 128
#define HASH_TABLE_SIZE 4099
#define MAX_DOCS 2000
#define MAX_STOPWORDS 256
#define MAX_TOKENS 4096
#define MAX_RESULTS 2000

// stores metadata and raw text for one loaded document
typedef struct Document
{
    int doc_id;
    char filename[MAX_PATH_LEN];
    char title[MAX_TITLE_LEN];
    int total_terms;
    int unique_terms;
    long file_size;
    char *content;
} Document;

// linked list node storing how often a word appears in one document
typedef struct PostingNode
{
    int doc_id;
    int term_freq;
    struct PostingNode *next;
} PostingNode;

// stores one indexed word and links to its posting list and hash bucket
typedef struct TermNode
{
    char term[MAX_WORD_LEN];
    int doc_freq;
    PostingNode *postings;
    struct TermNode *next;
    struct TermNode *bucket_next;
} TermNode;

// holds both the linked list and hash table views of the inverted index
typedef struct InvertedIndex
{
    TermNode *list_head;
    TermNode *buckets[HASH_TABLE_SIZE];
    int unique_terms;
    int total_postings;
    long memory_bytes;
    double build_time_ms;
} InvertedIndex;

// stores one ranked match returned by a search query
typedef struct SearchResult
{
    int doc_id;
    double score;
    int matched_terms;
    char matched_list[256];
} SearchResult;

// module 1 functions for loading and freeing document collections
int load_documents_from_folder(const char *folder_path, Document docs[], int max_docs);
int load_cranfield_trec(const char *file_path, Document docs[], int max_docs);
void free_documents(Document docs[], int doc_count);

// module 2 functions for stopwords, tokenization, and term counts
int load_stopwords(const char *file_path, char stopwords[][MAX_WORD_LEN], int max_stopwords);
int is_stopword(const char *word, const char stopwords[][MAX_WORD_LEN], int stopword_count);
int normalize_and_tokenize(const char *text, char tokens[][MAX_WORD_LEN], int max_tokens);
void compute_document_term_counts(Document *doc, const char stopwords[][MAX_WORD_LEN], int stopword_count);

// module 3 functions for building, querying, and freeing the inverted index
void init_inverted_index(InvertedIndex *index);
int hash_term(const char *term);
int insert_posting(InvertedIndex *index, const char *term, int doc_id);
int build_inverted_index(InvertedIndex *index, const Document docs[], int doc_count, const char stopwords[][MAX_WORD_LEN], int stopword_count);
TermNode *lookup_term_list(const InvertedIndex *index, const char *term);
TermNode *lookup_term_hash(const InvertedIndex *index, const char *term);
void free_inverted_index(InvertedIndex *index);

// module 4 functions for searching and sorting ranked results
int search_inverted_index(const InvertedIndex *index, const Document docs[], int doc_count, const char *query, int use_tfidf, SearchResult results[], int max_results);
int search_linear_scan(const Document docs[], int doc_count, const char *query, SearchResult results[], int max_results);
void merge_sort_results(SearchResult results[], int left, int right);

// module 5 functions for binary index persistence and report exports
int save_index_binary(const char *file_path, const InvertedIndex *index, const Document docs[], int doc_count);
int load_index_binary(const char *file_path, InvertedIndex *index, Document docs[], int *doc_count_out);
int export_results_txt(const char *file_path, const char *query, const SearchResult results[], int result_count, const Document docs[], int doc_count);
int export_results_csv(const char *file_path, const char *query, const SearchResult results[], int result_count, const Document docs[], int doc_count);

// module 6 functions for query category tests and timing benchmarks
void run_query_category_tests(const InvertedIndex *index, const Document docs[], int doc_count);
void run_performance_benchmark(const InvertedIndex *index, const Document docs[], int doc_count);

// module 7 functions for console menus, statistics, and document previews
void display_main_menu(void);
void display_collection_stats(const Document docs[], int doc_count, const InvertedIndex *index);
void display_search_results(const SearchResult results[], int result_count, const Document docs[], int doc_count, int top_k);
void display_document_preview(const Document *doc, const char *query);

#endif
