#include "search_engine.h"

#include <stdio.h>

// todo implement main menu display helper
void display_main_menu(void)
{
    printf("Main menu helper is not implemented yet.\n");
}

// todo implement collection stats display
void display_collection_stats(const Document docs[], int doc_count, const InvertedIndex *index)
{
    (void)docs;
    (void)doc_count;
    (void)index;
    printf("Collection statistics are not implemented yet.\n");
}

// todo implement search results display
void display_search_results(const SearchResult results[], int result_count, const Document docs[], int doc_count, int top_k)
{
    (void)results;
    (void)result_count;
    (void)docs;
    (void)doc_count;
    (void)top_k;
    printf("Search results display is not implemented yet.\n");
}

// todo implement document preview viewer
void display_document_preview(const Document *doc, const char *query)
{
    (void)doc;
    (void)query;
    printf("Document preview is not implemented yet.\n");
}
