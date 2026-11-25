#include "search_engine.h"

#include <stdio.h>

// todo implement binary index saving
int save_index_binary(const char *file_path, const InvertedIndex *index, const Document docs[], int doc_count)
{
    (void)file_path;
    (void)index;
    (void)docs;
    (void)doc_count;
    return 0;
}

// todo implement binary index loading
int load_index_binary(const char *file_path, InvertedIndex *index, Document docs[], int *doc_count_out)
{
    (void)file_path;
    (void)index;
    (void)docs;
    if (doc_count_out != NULL)
    {
        *doc_count_out = 0;
    }
    return 0;
}

// todo implement text report export
int export_results_txt(const char *file_path, const char *query, const SearchResult results[], int result_count, const Document docs[], int doc_count)
{
    (void)file_path;
    (void)query;
    (void)results;
    (void)result_count;
    (void)docs;
    (void)doc_count;
    return 0;
}

// todo implement csv report export
int export_results_csv(const char *file_path, const char *query, const SearchResult results[], int result_count, const Document docs[], int doc_count)
{
    (void)file_path;
    (void)query;
    (void)results;
    (void)result_count;
    (void)docs;
    (void)doc_count;
    return 0;
}
