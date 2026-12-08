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

    SearchResult *last_results = malloc(MAX_RESULTS * sizeof(SearchResult));
    if (last_results == NULL)
    {
        free(index);
        index = NULL;
        free(docs);
        docs = NULL;
        printf("Memory allocation failed for results.\n");
        return 1;
    }

    char stopwords[MAX_STOPWORDS][MAX_WORD_LEN];
    int stopword_count = load_stopwords("data/stopwords.txt", stopwords, MAX_STOPWORDS);                //returns 0 while stubbed
    int doc_count = 0;
    char last_query[256] = "";
    int last_result_count = 0;
    int is_cranfield = 0;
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
                char src_input[32];
                int load_opt = 1;
                int loaded = 0;

                printf("Select corpus (1 = Stage 1, 2 = Cranfield, 3 = Custom folder): ");
                if (fgets(src_input, (int)sizeof(src_input), stdin) != NULL)
                {
                    int parsed = 1;
                    char extra;

                    if (strchr(src_input, '\n') == NULL)
                    {
                        int c;
                        while ((c = getchar()) != '\n' && c != EOF)
                        {
                        }
                    }
                    if (sscanf(src_input, "%d %c", &parsed, &extra) == 1 && parsed >= 1 && parsed <= 3)
                    {
                        load_opt = parsed;
                    }
                }

                if (doc_count > 0)
                {
                    free_documents(docs, doc_count);
                    free_inverted_index(index);
                    doc_count = 0;
                    last_result_count = 0;
                }

                if (load_opt == 2)
                {
                    loaded = load_cranfield_trec("data/stage2_cranfield/cran.all.1400", docs, MAX_DOCS);
                    is_cranfield = 1;
                }
                else if (load_opt == 3)
                {
                    char folder[MAX_PATH_LEN];

                    printf("Enter folder path: ");
                    if (fgets(folder, (int)sizeof(folder), stdin) != NULL)
                    {
                        if (strchr(folder, '\n') == NULL)
                        {
                            int c;
                            while ((c = getchar()) != '\n' && c != EOF)
                            {
                            }
                        }
                        folder[strcspn(folder, "\r\n")] = '\0';
                        loaded = load_documents_from_folder(folder, docs, MAX_DOCS);
                    }
                    is_cranfield = 0;
                }
                else
                {
                    loaded = load_documents_from_folder("data/stage1_sample", docs, MAX_DOCS);
                    is_cranfield = 0;
                }

                if (loaded > 0)
                {
                    doc_count = loaded;
                    for (int i = 0; i < doc_count; i++)
                    {
                        compute_document_term_counts(&docs[i], stopwords, stopword_count);
                    }
                    printf("Loaded %d documents.\n", doc_count);
                }
                else
                {
                    is_cranfield = 0;
                    printf("Failed to load documents.\n");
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

                        strcpy(last_query, query);
                        last_result_count = search_inverted_index(index, docs, doc_count, query, use_tfidf, last_results, MAX_RESULTS);
                        display_search_results(last_results, last_result_count, docs, doc_count, 10);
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
                    char idx_input[32];
                    int idx = 0;

                    printf("Enter document index (0-%d): ", doc_count - 1);
                    if (fgets(idx_input, (int)sizeof(idx_input), stdin) != NULL)
                    {
                        int parsed = 0;
                        char extra;

                        if (strchr(idx_input, '\n') == NULL)
                        {
                            int c;
                            while ((c = getchar()) != '\n' && c != EOF)
                            {
                            }
                        }
                        if (sscanf(idx_input, "%d %c", &parsed, &extra) == 1 && parsed >= 0 && parsed < doc_count)
                        {
                            idx = parsed;
                        }
                    }
                    display_document_preview(&docs[idx], last_query);
                }
                break;
            case 6:                //placeholder hook for src/storage.c report export
                if (last_result_count == 0)
                {
                    printf("Please run a search first.\n");
                }
                else if (export_results_txt("output/report.txt", last_query, last_results, last_result_count, docs, doc_count) &&
                         export_results_csv("output/report.csv", last_query, last_results, last_result_count, docs, doc_count))
                {
                    printf("Reports exported to output/report.txt and output/report.csv.\n");
                }
                else
                {
                    printf("Failed to export report.\n");
                }
                break;
            case 7:                //placeholder hook for src/storage.c binary persistence
            {
                char p_input[32];
                int p_opt = 0;

                printf("1 = Save index, 2 = Load index: ");
                if (fgets(p_input, (int)sizeof(p_input), stdin) != NULL)
                {
                    int parsed = 0;
                    char extra;

                    if (strchr(p_input, '\n') == NULL)
                    {
                        int c;
                        while ((c = getchar()) != '\n' && c != EOF)
                        {
                        }
                    }
                    if (sscanf(p_input, "%d %c", &parsed, &extra) == 1)
                    {
                        p_opt = parsed;
                    }
                }

                if (p_opt == 1)
                {
                    if (index->unique_terms == 0)
                    {
                        printf("Please build the index first.\n");
                    }
                    else if (save_index_binary("output/index.bin", index, docs, doc_count))
                    {
                        printf("Index saved to output/index.bin.\n");
                    }
                    else
                    {
                        printf("Failed to save index.\n");
                    }
                }
                else if (p_opt == 2)
                {
                    if (doc_count > 0)
                    {
                        free_documents(docs, doc_count);
                        doc_count = 0;
                    }
                    if (load_index_binary("output/index.bin", index, docs, &doc_count))
                    {
                        is_cranfield = 0;
                        last_result_count = 0;
                        printf("Loaded %d documents from output/index.bin.\n", doc_count);
                    }
                    else
                    {
                        printf("Failed to load index.\n");
                    }
                }
                else
                {
                    printf("Invalid option.\n");
                }
                break;
            }
            case 8:                //calls src/benchmark.c timing comparison suite
                run_query_category_tests(index, docs, doc_count);
                run_performance_benchmark(index, docs, doc_count);
                if (is_cranfield)
                {
                    run_retrieval_evaluation(index, docs, doc_count,
                                             "data/stage2_cranfield/cran.all.1400",
                                             "data/stage2_cranfield/cran.qry",
                                             "data/stage2_cranfield/cranqrel");
                }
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
    free(last_results);
    last_results = NULL;

    free_inverted_index(index);
    free(index);
    index = NULL;

    free_documents(docs, doc_count);
    free(docs);
    docs = NULL;

    return 0;
}
