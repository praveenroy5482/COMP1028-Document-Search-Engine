#include "search_engine.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

//initializes list head, hash buckets, and index counters to empty
void init_inverted_index(InvertedIndex *index)
{
    if (index == NULL)
    {
        return;
    }

    index->list_head = NULL;
    for (int i = 0; i < HASH_TABLE_SIZE; i++)
    {
        index->buckets[i] = NULL;
    }
    index->unique_terms = 0;
    index->total_postings = 0;
    index->memory_bytes = 0;
    index->build_time_ms = 0.0;
}

//computes polynomial bucket index in 0..HASH_TABLE_SIZE-1
int hash_term(const char *term)
{
    int hash = 0;

    if (term == NULL)
    {
        return 0;
    }

    for (int i = 0; term[i] != '\0'; i++)
    {
        hash = (hash * 31 + (int)(unsigned char)term[i]) % HASH_TABLE_SIZE;
    }

    return hash;
}

//searches the flat linked list for a normalized term
TermNode *lookup_term_list(const InvertedIndex *index, const char *term)
{
    if (index == NULL || term == NULL || term[0] == '\0')
    {
        return NULL;
    }

    TermNode *cur = index->list_head;
    while (cur != NULL)
    {
        if (strcmp(cur->term, term) == 0)
        {
            return cur;
        }
        cur = cur->next;
    }

    return NULL;
}

//searches the matching hash bucket for a normalized term
TermNode *lookup_term_hash(const InvertedIndex *index, const char *term)
{
    if (index == NULL || term == NULL || term[0] == '\0')
    {
        return NULL;
    }

    TermNode *cur = index->buckets[hash_term(term)];
    while (cur != NULL)
    {
        if (strcmp(cur->term, term) == 0)
        {
            return cur;
        }
        cur = cur->bucket_next;
    }

    return NULL;
}

//adds a term-document pair or increments term_freq if already present
int insert_posting(InvertedIndex *index, const char *term, int doc_id)
{
    char clean[MAX_WORD_LEN];

    if (index == NULL || term == NULL || term[0] == '\0' || doc_id < 0)
    {
        return 0;
    }

    strncpy(clean, term, MAX_WORD_LEN - 1);
    clean[MAX_WORD_LEN - 1] = '\0';

    TermNode *node = lookup_term_hash(index, clean);
    if (node == NULL)
    {
        node = malloc(sizeof(TermNode));
        if (node == NULL)
        {
            printf("Memory allocation failed for term node.\n");
            return 0;
        }

        strcpy(node->term, clean);
        node->doc_freq = 0;
        node->postings = NULL;

        //links new term into both the flat list and the hash bucket
        node->next = index->list_head;
        index->list_head = node;

        int bucket = hash_term(clean);
        node->bucket_next = index->buckets[bucket];
        index->buckets[bucket] = node;

        index->unique_terms++;
        index->memory_bytes += (long)sizeof(TermNode);
    }

    //checks if this document already has a posting for the term
    PostingNode *cur = node->postings;
    while (cur != NULL)
    {
        if (cur->doc_id == doc_id)
        {
            cur->term_freq++;
            return 1;
        }
        cur = cur->next;
    }

    PostingNode *posting = malloc(sizeof(PostingNode));
    if (posting == NULL)
    {
        printf("Memory allocation failed for posting node.\n");
        return 0;
    }

    posting->doc_id = doc_id;
    posting->term_freq = 1;
    posting->next = node->postings;
    node->postings = posting;

    node->doc_freq++;
    index->total_postings++;
    index->memory_bytes += (long)sizeof(PostingNode);
    return 1;
}

//indexes all loaded documents without capping tokens at MAX_TOKENS
int build_inverted_index(InvertedIndex *index, const Document docs[], int doc_count, const char stopwords[][MAX_WORD_LEN], int stopword_count)
{
    char word[MAX_WORD_LEN];

    if (index == NULL || docs == NULL || doc_count <= 0)
    {
        return 0;
    }

    free_inverted_index(index);
    long start = (long)clock();

    //scans each document character by character so long documents are not truncated
    for (int i = 0; i < doc_count; i++)
    {
        if (docs[i].content != NULL)
        {
            int len = 0;
            for (int j = 0; ; j++)
            {
                unsigned char ch = (unsigned char)docs[i].content[j];
                if (isalnum(ch))
                {
                    if (len < MAX_WORD_LEN - 1)
                    {
                        word[len++] = (char)tolower(ch);
                    }
                }
                else
                {
                    if (len > 0)
                    {
                        word[len] = '\0';
                        if (!is_stopword(word, stopwords, stopword_count) && !insert_posting(index, word, docs[i].doc_id))
                        {
                            free_inverted_index(index);
                            return 0;
                        }
                        len = 0;
                    }
                    if (ch == '\0')
                    {
                        break;
                    }
                }
            }
        }
    }

    long end = (long)clock();
    index->build_time_ms = ((double)(end - start) * 1000.0) / (double)CLOCKS_PER_SEC;
    return 1;
}

//frees all term nodes and posting nodes and resets index metadata
void free_inverted_index(InvertedIndex *index)
{
    if (index == NULL)
    {
        return;
    }

    TermNode *cur_term = index->list_head;
    while (cur_term != NULL)
    {
        TermNode *next_term = cur_term->next;
        PostingNode *cur_posting = cur_term->postings;
        while (cur_posting != NULL)
        {
            PostingNode *next_posting = cur_posting->next;
            free(cur_posting);
            cur_posting = next_posting;
        }
        free(cur_term);
        cur_term = next_term;
    }

    init_inverted_index(index);
}
