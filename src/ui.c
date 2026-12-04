#include "search_engine.h"

#include <stdio.h>

// print the main menu to the console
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
// show the collection and index statistics as a table
void display_collection_stats(const Document docs[], int doc_count, const InvertedIndex *index)
{
    int i;
    int shown;
    long total_terms = 0; // all non-stopword words in all documents
    long total_size = 0;  // all file sizes added together

    // if there are no documents, tell the user clearly`
    if (docs == NULL || doc_count <= 0)
    {
        printf("No documents loaded yet.\n");
        return;
    }

    // add up the numbers from all document
    for (i = 0; i < doc_count; i++)
    {
        total_terms += docs[i].total_terms;
        total_size += docs[i].file_size;
    }
    // Part of collection statistics
    printf("\n===== Collection Statistics =====\n");
    printf("Documents        : %d\n", doc_count);
    printf("Total terms      : %ld\n", total_terms);
    printf("Total file size  : %ld bytes\n", total_size);
    printf("Average terms    : %.2f per document\n", (double)total_terms / doc_count);

    // Part of index statistics (only if the index exists)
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

    // Part of per-document statistics (show only the first 10 so the screen is not too long)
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

// show the search results in a table, with the top_k results first
void display_search_results(const SearchResult results[], int result_count, const Document docs[], int doc_count, int top_k)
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
        // find the document with this doc_id, so we can print its file name
        name = "(unknown)";
        for (b = 0; b < doc_count; b++)
        {
            if (docs[b].doc_id == results[a].doc_id)
            {
                name = docs[b].filename;
                break; // find it, no need to keep searching
            }
        }
        // rank start from 1, not 0, so we add 1 to a
        printf("%-5d %-30s %-10.2f %s\n",
               a + 1, name, results[a].score, results[a].matched_list);
    }
}

// show basic info and the first part of one document
void display_document_preview(const Document *doc, const char *query)
{
    int i;
    int limit = 300; // how many characters we show

    (void)query; // not used yet

    // check whether the document is valid
    if (doc == NULL || doc->content == NULL)
    {
        printf("No document to show.\n");
        return;
    }

    printf("\n----- Document Preview -----\n");
    printf("ID           : %d\n", doc->doc_id);
    printf("File         : %s\n", doc->filename);
    printf("Title        : %s\n", doc->title);
    printf("File size    : %ld bytes\n", doc->file_size);
    printf("Total terms  : %d\n", doc->total_terms);
    printf("Unique terms : %d\n", doc->unique_terms);
    printf("Content      :\n");

    // print characters one by one, stop at the end or reach the limit
    for (i = 0; doc->content[i] != '\0' && i < limit; i++)
    {
        putchar(doc->content[i]);
    }
    if (doc->content[i] != '\0')
    {
        printf("..."); // there is more content, but we don't show it all
    }
    printf("\n----------------------------\n");
}
