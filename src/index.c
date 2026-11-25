#include "search_engine.h"

#include <stdio.h>

// todo initialize inverted index heads, hash buckets, and counters
void init_inverted_index(InvertedIndex *index)
{
    (void)index;
}

// todo compute polynomial hash bucket index for a term
int hash_term(const char *term)
{
    (void)term;
    return 0;
}

// todo insert or update a posting node for a term and document id
int insert_posting(InvertedIndex *index, const char *term, int doc_id)
{
    (void)index;
    (void)term;
    (void)doc_id;
    return 0;
}

// todo build the inverted index across all loaded documents
int build_inverted_index(InvertedIndex *index, const Document docs[], int doc_count, const char stopwords[][MAX_WORD_LEN], int stopword_count)
{
    (void)index;
    (void)docs;
    (void)doc_count;
    (void)stopwords;
    (void)stopword_count;
    return 0;
}

// todo find a term node by traversing the linked list
TermNode *lookup_term_list(const InvertedIndex *index, const char *term)
{
    (void)index;
    (void)term;
    return NULL;
}

// todo find a term node using the hash table bucket
TermNode *lookup_term_hash(const InvertedIndex *index, const char *term)
{
    (void)index;
    (void)term;
    return NULL;
}

// todo free all term nodes and posting nodes in the inverted index
void free_inverted_index(InvertedIndex *index)
{
    (void)index;
}
