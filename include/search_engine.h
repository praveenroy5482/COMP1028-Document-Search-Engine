#ifndef SEARCH_ENGINE_H
#define SEARCH_ENGINE_H

//shared array limits and hash table size used across all modules
#define MAX_WORD_LEN 64                 //max characters allowed for one normalized word
#define MAX_PATH_LEN 260                //max file path length matching windows path limits
#define MAX_TITLE_LEN 128               //max characters stored for a document title
#define HASH_TABLE_SIZE 4099                //prime bucket count to spread word hashes evenly
#define MAX_DOCS 2000               //max documents held in the collection array
#define MAX_STOPWORDS 256               //max common words loaded from stopwords.txt
#define MAX_TOKENS 4096                 //max tokens extracted from one query or text buffer
#define MAX_RESULTS 2000                //max ranked search results returned per query

//stores metadata and loaded raw text for a single document
typedef struct Document
{
    int doc_id;         //unique id assigned sequentially when loading
    char filename[MAX_PATH_LEN];            //file name or relative path on disk
    char title[MAX_TITLE_LEN];          //title extracted from filename or trec tag
    int total_terms;            //total non-stopword words counted in this document
    int unique_terms;           //distinct non-stopword words in this document
    long file_size;         //raw file size in bytes on disk
    char *content;          //pointer to raw file text so large files stay off the stack
} Document;

//linked list node recording one document occurrence inside a term's posting chain
typedef struct PostingNode
{
    int doc_id;                     //id of a document that contains the parent term
    int term_freq;          //number of times the parent term appears in that document
    struct PostingNode *next;               //pointer to the next document occurrence for this term
} PostingNode;

//vocabulary entry for one unique word linked into both the flat list and a hash bucket
typedef struct TermNode
{
    char term[MAX_WORD_LEN];                //normalized lowercase word string
    int doc_freq;               //how many distinct documents contain this word
    PostingNode *postings;              //head pointer to this word's linked list of document occurrences
    struct TermNode *next;              //next word in the global flat linked list for traversal and cleanup
    struct TermNode *bucket_next;               //next word in the same hash bucket when different words collide
} TermNode;

//dual inverted index storing every indexed word via both a linked list and a hash table
typedef struct InvertedIndex
{
    TermNode *list_head;                //head of the flat linked list holding every unique term
    TermNode *buckets[HASH_TABLE_SIZE];                 //hash table array where each slot points to a colliding term chain
    int unique_terms;               //total distinct words currently stored in the index
    int total_postings;                 //total posting nodes created across all term chains
    long memory_bytes;              //total heap bytes allocated for all term and posting nodes
    double build_time_ms;               //elapsed time in milliseconds to build the full index
} InvertedIndex;

//stores one matching document and its computed score for ranked search output
typedef struct SearchResult
{
    int doc_id;                     //id of the matching document
    double score;                   //deterministic relevance score used to sort results
    int matched_terms;              //how many distinct query terms matched this document
    char matched_list[256];         //comma-separated summary of matched query terms
} SearchResult;

//module 1 (src/loader.c) loads stage 1 text files and stage 2 cranfield documents into memory
int load_documents_from_folder(const char *folder_path, Document docs[], int max_docs);                 //reads all .txt files from a folder
int load_cranfield_trec(const char *file_path, Document docs[], int max_docs);              //parses multi-doc trec xml tags
void free_documents(Document docs[], int doc_count);                //frees each document's heap content buffer

//module 2 (src/tokenizer.c) loads stopwords, normalizes text into tokens, and counts terms
int load_stopwords(const char *file_path, char stopwords[][MAX_WORD_LEN], int max_stopwords);               //reads and sorts stopwords
int is_stopword(const char *word, const char stopwords[][MAX_WORD_LEN], int stopword_count);                //checks if a word is ignored
int normalize_and_tokenize(const char *text, char tokens[][MAX_WORD_LEN], int max_tokens);              //lowercases and splits text on punctuation
void compute_document_term_counts(Document *doc, const char stopwords[][MAX_WORD_LEN], int stopword_count);                 //counts total and unique terms

//module 3 (src/index.c) builds, queries, and frees the dual linked-list and hash-table index
void init_inverted_index(InvertedIndex *index);                 //sets heads, buckets, and counters to empty
int hash_term(const char *term);                //maps a word to a bucket index in 0..4098
int insert_posting(InvertedIndex *index, const char *term, int doc_id);                 //adds or increments a term-document pair
int build_inverted_index(InvertedIndex *index, const Document docs[], int doc_count, const char stopwords[][MAX_WORD_LEN], int stopword_count); //indexes all loaded documents
TermNode *lookup_term_list(const InvertedIndex *index, const char *term);               //finds a term via linear linked-list scan
TermNode *lookup_term_hash(const InvertedIndex *index, const char *term);               //finds a term via o(1) average hash bucket lookup
void free_inverted_index(InvertedIndex *index);                 //frees every posting node and term node

//module 4 (src/query.c) runs keyword searches and sorts ranked results with merge sort
int search_inverted_index(const InvertedIndex *index, const Document docs[], int doc_count, const char *query, int use_tfidf, SearchResult results[], int max_results);                 //scores matching docs via index
int search_linear_scan(const Document docs[], int doc_count, const char *query, SearchResult results[], int max_results); //brute-force baseline scan without index
void merge_sort_results(SearchResult results[], int left, int right);               //sorts results by descending score and doc_id

//module 5 (src/storage.c) saves or loads binary index files and exports txt or csv reports
int save_index_binary(const char *file_path, const InvertedIndex *index, const Document docs[], int doc_count);                 //writes index and docs to output/index.bin
int load_index_binary(const char *file_path, InvertedIndex *index, Document docs[], int *doc_count_out);                //reloads saved binary index without re-parsing
int export_results_txt(const char *file_path, const char *query, const SearchResult results[], int result_count, const Document docs[], int doc_count);                 //exports formatted text report
int export_results_csv(const char *file_path, const char *query, const SearchResult results[], int result_count, const Document docs[], int doc_count);                 //exports spreadsheet csv report

//module 6 (src/benchmark.c) runs category test queries and compares search engine performance
void run_query_category_tests(const InvertedIndex *index, const Document docs[], int doc_count);                //verifies all mandatory query categories
void run_performance_benchmark(const InvertedIndex *index, const Document docs[], int doc_count);               //measures linear scan vs list vs hash speed
void run_retrieval_evaluation(const InvertedIndex *index, const Document docs[], int doc_count, const char *collection_path, const char *query_path, const char *qrels_path);                //computes precision@10, recall@10, and mrr on cranfield

//module 7 (src/ui.c) prints menus, collection stats, ranked search results, and document previews
void display_main_menu(void);               //displays formatted ui menu options
void display_collection_stats(const Document docs[], int doc_count, const InvertedIndex *index);                //prints document and index summary metrics
void display_search_results(const SearchResult results[], int result_count, const Document docs[], int doc_count, int top_k);               //prints top-k ranked matches
void display_document_preview(const Document *doc, const char *query);              //shows document snippet with matched words

#endif
