#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "search_engine.h"

// prints the console menu options for the user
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

// reads a full input line safely so invalid text never loops the menu
static int get_menu_choice(void)
{
    char input[64];
    int choice = -1;
    char extra;

    printf("Enter your choice (1-9): ");

    // returns exit choice if standard input reaches end of file
    if (fgets(input, (int)sizeof(input), stdin) == NULL)
    {
        return 9;
    }

    // flushes leftover characters when the user types more than the buffer
    if (strchr(input, '\n') == NULL)
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
        {
        }
    }

    // accepts only a single integer between 1 and 9
    if (sscanf(input, "%d %c", &choice, &extra) != 1 || choice < 1 || choice > 9)
    {
        return -1;
    }

    return choice;
}

int main(void)
{
    // sets up memory for the documents array and inverted index
    Document *docs = calloc(MAX_DOCS, sizeof(Document));
    if (docs == NULL)
    {
        printf("Memory allocation failed for documents.\n");
        return 1;
    }

    InvertedIndex *index = malloc(sizeof(InvertedIndex));
    if (index == NULL)
    {
        free(docs);
        docs = NULL;
        printf("Memory allocation failed for index.\n");
        return 1;
    }

    // initializes empty index pointers and loads stopwords if ready
    init_inverted_index(index);

    char stopwords[MAX_STOPWORDS][MAX_WORD_LEN];
    int stopword_count = load_stopwords("data/stopwords.txt", stopwords, MAX_STOPWORDS);
    int doc_count = 0;
    int running = 1;

    // runs the main menu loop until the user chooses exit
    while (running)
    {
        print_menu();
        int choice = get_menu_choice();

        // routes each valid menu choice to its matching module hook
        switch (choice)
        {
            case 1:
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
            case 2:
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
            case 3:
                display_collection_stats(docs, doc_count, index);
                break;
            case 4:
                if (doc_count == 0)
                {
                    printf("Please load documents first.\n");
                }
                else
                {
                    printf("Search module is not implemented yet.\n");
                }
                break;
            case 5:
                if (doc_count == 0)
                {
                    printf("Please load documents first.\n");
                }
                else
                {
                    display_document_preview(&docs[0], "");
                }
                break;
            case 6:
                printf("Report export is not implemented yet.\n");
                break;
            case 7:
                printf("Binary index persistence is not implemented yet.\n");
                break;
            case 8:
                run_performance_benchmark(index, docs, doc_count);
                break;
            case 9:
                printf("Exiting search engine.\n");
                running = 0;
                break;
            default:
                printf("Invalid choice. Please enter a number from 1 to 9.\n");
                break;
        }
    }

    // frees all heap memory before exiting the program
    free_inverted_index(index);
    free(index);
    index = NULL;

    free_documents(docs, doc_count);
    free(docs);
    docs = NULL;

    return 0;
}
