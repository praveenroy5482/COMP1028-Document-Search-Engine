#include "search_engine.h"

#include <stdio.h>

// todo implement main menu display helper
void display_main_menu(void)
{
    printf("\n=============================================\n");
    printf(" COMP1028 Document Search Engine\n");
    printf("=============================================\n");
    printf(" 1. Load Documents\n");
    printf(" 2. Build Index\n");
    printf(" 3. Show Statistics\n");
    printf(" 4. Search Query\n");
    printf(" 5. View Document\n");
    printf(" 6. Save Report\n");
    printf(" 7. Save/Load Index\n");
    printf(" 8. Run Benchmarks\n");
    printf(" 9. Exit\n");
    printf("---------------------------------------------\n");
}
// todo implement collection stats display
void display_collection_stats(const Document docs[], int doc_count, const InvertedIndex *index)
{
     int i;
    int shown;
    long total_terms = 0;   // all non-stopword words in all documents
    long total_size = 0;    // all file sizes added together

    // if there are no documents, there is nothing to show
    if (docs == NULL || doc_count <= 0)
    {
        printf("No documents loaded yet.\n");
        return;
    }

    // add up the numbers from every document
    for (i = 0; i < doc_count; i++)
    {
        total_terms += docs[i].total_terms;
        total_size += docs[i].file_size;
    }

    printf("\n===== Collection Statistics =====\n");
    printf("Documents        : %d\n", doc_count);
    printf("Total terms      : %ld\n", total_terms);
    printf("Total file size  : %ld bytes\n", total_size);
    printf("Average terms    : %.2f per document\n", (double)total_terms / doc_count);

    // index statistics (only if the index exists)
    printf("\n===== Index Statistics =====\n");
    if (index == NULL || index->unique_terms == 0)
    {
        printf("The index is not built yet. Please choose option 2 first.\n");
    }
    else
    {
        printf("Unique terms     : %d\n", index->unique_terms);
        printf("Total postings   : %d\n", index->total_postings);
        printf("Memory used      : %.2f KB\n", index->memory_bytes / 1024.0);
        printf("Build time       : %.2f ms\n", index->build_time_ms);
    }

    // per-document statistics (show only the first 10 so the screen is not too long)
    printf("\n===== Per-Document Statistics =====\n");
    printf("%-6s %-30s %-8s %-8s\n", "ID", "File", "Terms", "Unique");

    shown = doc_count < 10 ? doc_count : 10;
    for (i = 0; i < shown; i++)
    {
        printf("%-6d %-30s %-8d %-8d\n",
               docs[i].doc_id, docs[i].filename,
               docs[i].total_terms, docs[i].unique_terms);
    }
    if (doc_count > shown)
    {
        printf("... and %d more documents\n", doc_count - shown);
    }
    printf("=================================\n");
}
    
// todo implement search results display
void display_search_results(const SearchResult results[], int result_count, const Document docs[], int doc_count, int top_k)
{
    int i;
    int shown;
    long total_terms = 0;     // all non-stopword words in all documents
    long total_size = 0;      // all file sizes added together

    // if there are no documents, there is nothing to show
    if (docs == NULL || doc_count <= 0)
    {
        printf("No documents loaded yet.\n");
        return;
    }

    // add up the numbers from every document
    for (i = 0; i < doc_count; i++)
    {
        total_terms += docs[i].total_terms;
        total_size += docs[i].file_size;
    }

    printf("\n===== Collection Statistics =====\n");
    printf("Documents        : %d\n", doc_count);
    printf("Total terms      : %ld\n", total_terms);
    printf("Total file size  : %ld bytes\n", total_size);
    printf("Average terms    : %.2f per document\n", (double)total_terms / doc_count);

    // index statistics (only if the index exists)
    printf("\n===== Index Statistics =====\n");
    if (index == NULL || index->unique_terms == 0)
    {
        printf("The index is not built yet. Please choose option 2 first.\n");
    }
    else
    {
        printf("Unique terms     : %d\n", index->unique_terms);
        printf("Total postings   : %d\n", index->total_postings);
        printf("Memory used      : %.2f KB\n", index->memory_bytes / 1024.0);
        printf("Build time       : %.2f ms\n", index->build_time_ms);
    }

    // per-document statistics (show only the first 10 so the screen is not too long)
    printf("\n===== Per-Document Statistics =====\n");
    printf("%-6s %-30s %-8s %-8s\n", "ID", "File", "Terms", "Unique");

    shown = doc_count < 10 ? doc_count : 10;
    for (i = 0; i < shown; i++)
    {
        printf("%-6d %-30s %-8d %-8d\n",
               docs[i].doc_id, docs[i].filename,
               docs[i].total_terms, docs[i].unique_terms);
    }
    if (doc_count > shown)
    {
        printf("... and %d more documents\n", doc_count - shown);
    }
    printf("=================================\n");
}

// todo implement document preview viewer
void display_document_preview(const SearchResult results[], int result_count, const Document docs[], int doc_count, int top_k)
{
    int a, b;
    int display;
    const char *name;

    // no results: tell the user clearly
    if (results == NULL || result_count <= 0)
    {
        printf("No documents matched your query.\n");
        return;
    }

    // show at most top_k results
    display = result_count;
    if (top_k > 0 && top_k < display)
    {
        display = top_k;
    }

    printf("\nTop %d of %d matching documents:\n", display, result_count);
    printf("%-5s %-30s %-10s %s\n", "Rank", "File", "Score", "Matched Terms");

    for (a = 0; a < display; a++)
    {
        // find the document that has this doc_id, so we can print its file name
        name = "(unknown)";
        for (b = 0; b < doc_count; b++)
        {
            if (docs[b].doc_id == results[a].doc_id)
            {
                name = docs[b].filename;
                break;
            }
        }

        printf("%-5d %-30s %-10.2f %s\n",
               a + 1, name, results[a].score, results[a].matched_list);
    }
}
