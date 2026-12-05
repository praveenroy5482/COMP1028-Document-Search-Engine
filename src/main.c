#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "search_engine.h"                //shared structs, limits, and module prototypes

//prints the numbered console menu options for the user
static void print_menu(void)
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

//safely reads a line from stdin and validates a menu number from 1 to 9
static int get_menu_choice(void)
{
    char input[64];                //buffer holding the raw line typed by the user
    int choice = -1;               //parsed menu option, defaults to invalid
    char extra;                    //catches trailing junk like "1abc"

    printf("Enter your choice (1-9): ");

    if (fgets(input, (int)sizeof(input), stdin) == NULL)                //exits cleanly if input hits eof
    {
        return 9;
    }

    if (strchr(input, '\n') == NULL)                //flushes leftover chars when line exceeds buffer
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
        {
        }
    }

    //accepts only a single integer between 1 and 9
    if (sscanf(input, "%d %c", &choice, &extra) != 1 || choice < 1 || choice > 9)
    {
        return -1;
    }

    return choice;
}

//allocates heap structures, runs the menu loop, and frees memory on exit
int main(void)
{
    Document *docs = calloc(MAX_DOCS, sizeof(Document));                //zero-initialized doc array on heap
    if (docs == NULL)
    {
        printf("Memory allocation failed for documents.\n");
        return 1;
    }

    InvertedIndex *index = malloc(sizeof(InvertedIndex));               //index container on heap
    if (index == NULL)
    {
        free(docs);
        docs = NULL;
        printf("Memory allocation failed for index.\n");
        return 1;
    }

    init_inverted_index(index);                //clears list head, hash buckets, and counters

    char stopwords[MAX_STOPWORDS][MAX_WORD_LEN];
    int stopword_count = load_stopwords("data/stopwords.txt", stopwords, MAX_STOPWORDS);                //returns 0 while stubbed
    int doc_count = 0;
    int running = 1;

    //repeats menu prompt and action dispatch until the user chooses exit
    while (running)
    {
        print_menu();
        int choice = get_menu_choice();

        switch (choice)
        {
            case 1:                //calls src/loader.c to load stage 1 text files
            {
                int loaded = load_documents_from_folder("data/stage1_sample", docs, MAX_DOCS);
                if (loaded > 0)
                {
                    doc_count = loaded;
                    printf("Loaded %d documents.\n", doc_count);
                }
                else
                {
                    printf("Document loader is not implemented yet.\n");
                }
                break;
            }
            case 2:                //calls src/index.c to build the inverted index
                if (doc_count == 0)
                {
                    printf("Please load documents first.\n");
                }
                else if (build_inverted_index(index, docs, doc_count, stopwords, stopword_count))
                {
                    printf("Inverted index built successfully.\n");
                }
                else
                {
                    printf("Index builder is not implemented yet.\n");
                }
                break;
            case 3:                //calls src/ui.c to show collection and index stats
                display_collection_stats(docs, doc_count, index);
                break;
            case 4:                //placeholder hook for src/query.c keyword search
                if (doc_count == 0)
                {
                    printf("Please load documents first.\n");
                }
                else if (index->unique_terms == 0)
                {
                    printf("Please build the index first.\n");
                }
                else
                {
                    char query[256];
                    char mode_input[32];
                    int use_tfidf = 1;
                    SearchResult *results;
                    int result_count;

                    printf("Enter search query: ");
                    if (fgets(query, (int)sizeof(query), stdin) != NULL)
                    {
                        if (strchr(query, '\n') == NULL)
                        {
                            int c;
                            while ((c = getchar()) != '\n' && c != EOF)
                            {
                            }
                        }
                        query[strcspn(query, "\r\n")] = '\0';

                        printf("Use TF-IDF scoring? (1 = yes, 0 = no): ");
                        if (fgets(mode_input, (int)sizeof(mode_input), stdin) != NULL)
                        {
                            int parsed_mode = 1;
                            char extra;

                            if (strchr(mode_input, '\n') == NULL)
                            {
                                int c;
                                while ((c = getchar()) != '\n' && c != EOF)
                                {
                                }
                            }
                            if (sscanf(mode_input, "%d %c", &parsed_mode, &extra) == 1 && (parsed_mode == 0 || parsed_mode == 1))
                            {
                                use_tfidf = parsed_mode;
                            }
                        }

                        results = malloc(MAX_RESULTS * sizeof(SearchResult));
                        if (results == NULL)
                        {
                            printf("Memory allocation failed for search results.\n");
                        }
                        else
                        {
                            result_count = search_inverted_index(index, docs, doc_count, query, use_tfidf, results, MAX_RESULTS);
                            display_search_results(results, result_count, docs, doc_count, 10);
                            free(results);
                            results = NULL;
                        }
                    }
                }
                break;
            case 5:                //calls src/ui.c to preview the first loaded document
                if (doc_count == 0)
                {
                    printf("Please load documents first.\n");
                }
                else
                {
                    display_document_preview(&docs[0], "");
                }
                break;
            case 6:                //placeholder hook for src/storage.c report export
                printf("Report export is not implemented yet.\n");
                break;
            case 7:                //placeholder hook for src/storage.c binary persistence
                printf("Binary index persistence is not implemented yet.\n");
                break;
            case 8:                //calls src/benchmark.c timing comparison suite
                run_query_category_tests(index, docs, doc_count);
                run_performance_benchmark(index, docs, doc_count);
                break;
            case 9:                //stops the menu loop so cleanup runs below
                printf("Exiting search engine.\n");
                running = 0;
                break;
            default:               //catches -1 returned for bad or out-of-range input
                printf("Invalid choice. Please enter a number from 1 to 9.\n");
                break;
        }
    }

    //frees all heap allocations and resets pointers before exiting
    free_inverted_index(index);
    free(index);
    index = NULL;

    free_documents(docs, doc_count);
    free(docs);
    docs = NULL;

    return 0;
}
