// query.c
// owner: zhao zhenke
// module 4: query search and ranking

#include <stdio.h>
#include <stdlib.h>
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

// ---------- ranking: merge sort ----------

// returns 1 if the first result should be ranked before the second one
// higher score comes first, equal scores fall back to the smaller doc_id
static int ranks_before(const SearchResult *first, const SearchResult *second)
{
    if (first->score > second->score)
    {
        return 1;
    }
    if (first->score < second->score)
    {
        return 0;
    }
    return first->doc_id < second->doc_id;
}

// merges two sorted halves results[left..middle] and results[middle+1..right]
static void merge_halves(SearchResult results[], int left, int middle, int right)
{
    int total_count = right - left + 1;
    int left_index = left;
    int right_index = middle + 1;
    int merged_index = 0;
    SearchResult *merged = malloc((size_t)total_count * sizeof(SearchResult));

    if (merged == NULL)
    {
        printf("Error: out of memory while sorting results\n");
        return;
    }

    // repeatedly take the better-ranked front item from the two halves
    while (left_index <= middle && right_index <= right)
    {
        if (ranks_before(&results[right_index], &results[left_index]))
        {
            merged[merged_index] = results[right_index];
            right_index++;
        }
        else
        {
            merged[merged_index] = results[left_index];
            left_index++;
        }
        merged_index++;
    }

    // one half is used up, copy the rest of the other half
    while (left_index <= middle)
    {
        merged[merged_index] = results[left_index];
        left_index++;
        merged_index++;
    }
    while (right_index <= right)
    {
        merged[merged_index] = results[right_index];
        right_index++;
        merged_index++;
    }

    // copy the merged run back into the original array
    for (merged_index = 0; merged_index < total_count; merged_index++)
    {
        results[left + merged_index] = merged[merged_index];
    }
    free(merged);
}

// sorts results[left..right] by descending score, ties by ascending doc_id
void merge_sort_results(SearchResult results[], int left, int right)
{
    int middle;

    // zero or one item is already sorted
    if (left >= right)
    {
        return;
    }

    middle = left + (right - left) / 2;
    merge_sort_results(results, left, middle);
    merge_sort_results(results, middle + 1, right);
    merge_halves(results, left, middle, right);
}
