// test_merge_sort.c
// small standalone test for merge_sort_results in src/query.c
// build: gcc -Wall -Wextra -std=c11 -Iinclude tests/test_merge_sort.c src/query.c -o test_merge_sort.exe -lm

#include <stdio.h>
#include <string.h>
#include "search_engine.h"

#define TEST_RESULT_COUNT 6

static void print_results(const char *label, const SearchResult results[], int result_count)
{
    int position;

    printf("%s\n", label);
    for (position = 0; position < result_count; position++)
    {
        printf("  rank %d: doc_id = %d, score = %.1f\n",
               position + 1, results[position].doc_id, results[position].score);
    }
}

int main(void)
{
    // doc 2, 5 and 9 share the score 3.0, so the doc_id tie-break decides their order
    int doc_ids[TEST_RESULT_COUNT] = {7, 2, 9, 4, 5, 1};
    double scores[TEST_RESULT_COUNT] = {1.0, 3.0, 3.0, 5.0, 3.0, 2.0};
    int expected_order[TEST_RESULT_COUNT] = {4, 2, 5, 9, 1, 7};
    SearchResult results[TEST_RESULT_COUNT];
    int position;
    int passed = 1;

    for (position = 0; position < TEST_RESULT_COUNT; position++)
    {
        results[position].doc_id = doc_ids[position];
        results[position].score = scores[position];
        results[position].matched_terms = 0;
        results[position].matched_list[0] = '\0';
    }

    print_results("Before sorting:", results, TEST_RESULT_COUNT);
    merge_sort_results(results, 0, TEST_RESULT_COUNT - 1);
    print_results("After sorting:", results, TEST_RESULT_COUNT);

    for (position = 0; position < TEST_RESULT_COUNT; position++)
    {
        if (results[position].doc_id != expected_order[position])
        {
            passed = 0;
        }
    }
    printf("Test %s\n", passed ? "PASSED" : "FAILED");
    return passed ? 0 : 1;
}