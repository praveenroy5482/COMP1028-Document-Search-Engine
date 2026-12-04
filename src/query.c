// query.c
// owner: zhao zhenke
// module 4: query parsing, deterministic scoring and ranking
//
// ranking rule used everywhere in this file:
//   higher score first, equal scores -> smaller doc_id first
// doc_id is unique, so every list has exactly one correct order

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "search_engine.h"

// ---------- ranking ----------

// returns 1 if first must appear before second in the ranked list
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
    // equal scores: tie-break on doc_id so the order never depends on input order
    return first->doc_id < second->doc_id;
}

// merges the sorted halves results[left..middle] and results[middle+1..right]
// buffer must hold at least right - left + 1 results
static void merge_halves(SearchResult results[], SearchResult buffer[],
                         int left, int middle, int right)
{
    int left_position = left;
    int right_position = middle + 1;
    int buffer_position = 0;
    int copy_position;

    // take the better-ranked front element of the two halves each time
    while (left_position <= middle && right_position <= right)
    {
        if (ranks_before(&results[right_position], &results[left_position]))
        {
            buffer[buffer_position] = results[right_position];
            right_position++;
        }
        else
        {
            buffer[buffer_position] = results[left_position];
            left_position++;
        }
        buffer_position++;
    }

    // one half is used up, copy what is left of the other
    while (left_position <= middle)
    {
        buffer[buffer_position] = results[left_position];
        left_position++;
        buffer_position++;
    }
    while (right_position <= right)
    {
        buffer[buffer_position] = results[right_position];
        right_position++;
        buffer_position++;
    }

    for (copy_position = 0; copy_position < buffer_position; copy_position++)
    {
        results[left + copy_position] = buffer[copy_position];
    }
}

// recursive merge sort on results[left..right]
static void merge_sort_range(SearchResult results[], SearchResult buffer[], int left, int right)
{
    int middle;

    if (left >= right)
    {
        return;
    }
    // written this way instead of (left + right) / 2 so it cannot overflow
    middle = left + (right - left) / 2;
    merge_sort_range(results, buffer, left, middle);
    merge_sort_range(results, buffer, middle + 1, right);
    merge_halves(results, buffer, left, middle, right);
}

// fallback if the buffer cannot be allocated: same order, O(n^2) but needs no extra memory
static void insertion_sort_range(SearchResult results[], int left, int right)
{
    SearchResult current;
    int outer;
    int inner;

    for (outer = left + 1; outer <= right; outer++)
    {
        current = results[outer];
        inner = outer - 1;
        while (inner >= left && ranks_before(&current, &results[inner]))
        {
            results[inner + 1] = results[inner];
            inner--;
        }
        results[inner + 1] = current;
    }
}

// sorts results[left..right] into ranked order (both ends inclusive)
// one buffer is allocated here and shared by every recursive call
void merge_sort_results(SearchResult results[], int left, int right)
{
    SearchResult *buffer;

    if (results == NULL || left >= right)
    {
        return;
    }

    buffer = malloc((size_t)(right - left + 1) * sizeof(SearchResult));
    if (buffer == NULL)
    {
        insertion_sort_range(results, left, right);
        return;
    }
    merge_sort_range(results, buffer, left, right);
    free(buffer);
}

// ---------- query parsing ----------

#define MAX_TERMS_IN_QUERY 128
#define MAX_DOC_TERMS 200000
#define STOPWORD_FILE "data/stopwords.txt"

// holds the words of one document while the linear scan reads it
// it is a global array because it is too big to put on the stack
static char document_terms[MAX_DOC_TERMS][MAX_WORD_LEN];

// the same stopword list the index uses, loaded once the first time a query is parsed
// normalize_and_tokenize does not remove stopwords, so the query has to do it itself,
// otherwise the linear scan would count words like "the" that the index never stored
static char query_stopwords[MAX_STOPWORDS][MAX_WORD_LEN];
static int query_stopword_count = 0;
static int stopwords_loaded = 0;

static void load_query_stopwords(void)
{
    if (stopwords_loaded == 0)
    {
        query_stopword_count = load_stopwords(STOPWORD_FILE, query_stopwords, MAX_STOPWORDS);
        if (query_stopword_count < 0)
        {
            query_stopword_count = 0;
        }
        stopwords_loaded = 1;
    }
}

// splits the query with the same tokenizer that is used for the documents
// stopwords are dropped and a repeated term is only kept once,
// so "the energy energy" works like "energy"
// returns the number of different terms in the query
static int parse_query(const char *query, char query_terms[][MAX_WORD_LEN])
{
    char raw_terms[MAX_TERMS_IN_QUERY][MAX_WORD_LEN];
    int raw_count;
    int term_count = 0;
    int raw_position;
    int check_position;
    int already_have;

    if (query == NULL)
    {
        return 0;
    }

    load_query_stopwords();
    raw_count = normalize_and_tokenize(query, raw_terms, MAX_TERMS_IN_QUERY);

    for (raw_position = 0; raw_position < raw_count; raw_position++)
    {
        // a stopword is treated as if we already have it, so it is skipped
        already_have = 0;
        if (is_stopword(raw_terms[raw_position], query_stopwords, query_stopword_count))
        {
            already_have = 1;
        }

        // look if we already have this term
        for (check_position = 0; check_position < term_count; check_position++)
        {
            if (strcmp(query_terms[check_position], raw_terms[raw_position]) == 0)
            {
                already_have = 1;
            }
        }

        if (already_have == 0)
        {
            strcpy(query_terms[term_count], raw_terms[raw_position]);
            term_count++;
        }
    }
    return term_count;
}

// ---------- helpers for building results ----------

// sets one result back to empty
static void clear_result(SearchResult *result, int doc_id)
{
    result->doc_id = doc_id;
    result->score = 0.0;
    result->matched_terms = 0;
    result->matched_list[0] = '\0';
}

// adds a term to the matched list of a result, for example "renewable, energy"
// if the list is full the term is not added, but the score is still correct
static void add_matched_term(SearchResult *result, const char *term)
{
    int used_length;
    int space_left;
    int needed_length;

    used_length = (int)strlen(result->matched_list);
    space_left = (int)sizeof(result->matched_list) - used_length - 1;
    needed_length = (int)strlen(term) + 2; // +2 for ", "

    if (needed_length > space_left)
    {
        return;
    }

    if (used_length > 0)
    {
        strcat(result->matched_list, ", ");
    }
    strcat(result->matched_list, term);
}

// sorts every matching document, then copies the best max_results of them into results
// sorting first and cutting after means the top results are always the right ones
static int copy_top_results(SearchResult all_results[], int all_count,
                            SearchResult results[], int max_results)
{
    int copy_count;
    int position;

    if (all_count > 1)
    {
        merge_sort_results(all_results, 0, all_count - 1);
    }

    copy_count = all_count;
    if (copy_count > max_results)
    {
        copy_count = max_results;
    }

    for (position = 0; position < copy_count; position++)
    {
        results[position] = all_results[position];
    }
    return copy_count;
}

// ---------- method a: linear scan ----------

// baseline search: reads the text of every document for every query, no index used
// score = sum of the query-term frequencies in the document (same formula as the index search)
int search_linear_scan(const Document docs[], int doc_count, const char *query,
                       SearchResult results[], int max_results)
{
    char query_terms[MAX_TERMS_IN_QUERY][MAX_WORD_LEN];
    SearchResult *all_results;
    int term_count;
    int all_count = 0;
    int doc_position;
    int word_count;
    int word_position;
    int term_position;
    int frequency;
    int result_count;

    if (docs == NULL || doc_count <= 0 || results == NULL || max_results <= 0)
    {
        return 0;
    }

    // empty query or only punctuation / stopwords -> nothing to search for
    term_count = parse_query(query, query_terms);
    if (term_count == 0)
    {
        return 0;
    }

    // at most every document matches, so doc_count places are enough
    all_results = malloc((size_t)doc_count * sizeof(SearchResult));
    if (all_results == NULL)
    {
        printf("Error: out of memory in linear scan\n");
        return 0;
    }

    for (doc_position = 0; doc_position < doc_count; doc_position++)
    {
        // empty files have no text, so they can never match
        if (docs[doc_position].content != NULL)
        {
            word_count = normalize_and_tokenize(docs[doc_position].content,
                                                document_terms, MAX_DOC_TERMS);

            clear_result(&all_results[all_count], docs[doc_position].doc_id);

            // count how many times each query term is in this document
            for (term_position = 0; term_position < term_count; term_position++)
            {
                frequency = 0;
                for (word_position = 0; word_position < word_count; word_position++)
                {
                    if (strcmp(document_terms[word_position], query_terms[term_position]) == 0)
                    {
                        frequency++;
                    }
                }

                if (frequency > 0)
                {
                    all_results[all_count].score += frequency;
                    all_results[all_count].matched_terms++;
                    add_matched_term(&all_results[all_count], query_terms[term_position]);
                }
            }

            // only keep the document if at least one term matched
            if (all_results[all_count].score > 0.0)
            {
                all_count++;
            }
        }
    }

    result_count = copy_top_results(all_results, all_count, results, max_results);
    free(all_results);
    return result_count;
}

// ---------- main search: inverted index ----------

// looks up each query term in the hash table and walks its posting list
// use_tfidf = 0: score = sum of the query-term frequencies in the document
// use_tfidf = 1: every frequency is multiplied by the idf of its term first,
//                idf = log((doc_count + 1) / (doc_freq + 1)) + 1
//                so a rare term counts more than a term that is in almost every document
int search_inverted_index(const InvertedIndex *index, const Document docs[], int doc_count,
                          const char *query, int use_tfidf, SearchResult results[], int max_results)
{
    char query_terms[MAX_TERMS_IN_QUERY][MAX_WORD_LEN];
    const TermNode *found_terms[MAX_TERMS_IN_QUERY];
    double term_weights[MAX_TERMS_IN_QUERY];
    const PostingNode *posting;
    SearchResult *all_results;
    int *position_of_doc;
    int term_count;
    int term_position;
    int doc_position;
    int largest_doc_id = 0;
    int doc_id;
    int all_count = 0;
    int position;
    int result_count;

    if (index == NULL || docs == NULL || doc_count <= 0 || results == NULL || max_results <= 0)
    {
        return 0;
    }

    term_count = parse_query(query, query_terms);
    if (term_count == 0)
    {
        return 0;
    }

    // step 1: find every term once and work out how much it is worth
    for (term_position = 0; term_position < term_count; term_position++)
    {
        found_terms[term_position] = lookup_term_hash(index, query_terms[term_position]);
        term_weights[term_position] = 1.0;
        if (use_tfidf != 0 && found_terms[term_position] != NULL)
        {
            term_weights[term_position] = log((double)(doc_count + 1)
                                              / (double)(found_terms[term_position]->doc_freq + 1)) + 1.0;
        }
    }

    // step 2: position_of_doc[doc_id] tells where that document is in all_results
    // -1 means the document has not been added yet
    for (doc_position = 0; doc_position < doc_count; doc_position++)
    {
        if (docs[doc_position].doc_id > largest_doc_id)
        {
            largest_doc_id = docs[doc_position].doc_id;
        }
    }

    position_of_doc = malloc((size_t)(largest_doc_id + 1) * sizeof(int));
    all_results = malloc((size_t)(largest_doc_id + 1) * sizeof(SearchResult));
    if (position_of_doc == NULL || all_results == NULL)
    {
        printf("Error: out of memory in index search\n");
        free(position_of_doc);
        free(all_results);
        return 0;
    }

    for (doc_id = 0; doc_id <= largest_doc_id; doc_id++)
    {
        position_of_doc[doc_id] = -1;
    }

    // step 3: add the (weighted) frequencies of every term to its documents
    for (term_position = 0; term_position < term_count; term_position++)
    {
        if (found_terms[term_position] != NULL)
        {
            posting = found_terms[term_position]->postings;
            while (posting != NULL)
            {
                doc_id = posting->doc_id;
                if (doc_id >= 0 && doc_id <= largest_doc_id)
                {
                    // first time we see this document, give it a new place
                    if (position_of_doc[doc_id] == -1)
                    {
                        position_of_doc[doc_id] = all_count;
                        clear_result(&all_results[all_count], doc_id);
                        all_count++;
                    }

                    position = position_of_doc[doc_id];
                    all_results[position].score += posting->term_freq * term_weights[term_position];
                    all_results[position].matched_terms++;
                    add_matched_term(&all_results[position], query_terms[term_position]);
                }
                posting = posting->next;
            }
        }
    }

    // step 4: rank and keep the best ones
    result_count = copy_top_results(all_results, all_count, results, max_results);

    free(position_of_doc);
    free(all_results);
    return result_count;
}
