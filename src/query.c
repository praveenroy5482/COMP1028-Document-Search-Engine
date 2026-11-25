#include "search_engine.h"

// todo implement inverted index search
int search_inverted_index(const InvertedIndex *index, const Document docs[], int doc_count, const char *query, int use_tfidf, SearchResult results[], int max_results)
{
    (void)index;
    (void)docs;
    (void)doc_count;
    (void)query;
    (void)use_tfidf;
    (void)results;
    (void)max_results;
    return 0;
}

// todo implement linear scan search
int search_linear_scan(const Document docs[], int doc_count, const char *query, SearchResult results[], int max_results)
{
    (void)docs;
    (void)doc_count;
    (void)query;
    (void)results;
    (void)max_results;
    return 0;
}

// todo implement merge sort ranking
void merge_sort_results(SearchResult results[], int left, int right)
{
    (void)results;
    (void)left;
    (void)right;
}
