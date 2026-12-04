// benchmark.c
// owner: zhao zhenke
// module 6: query category tests, performance benchmark and retrieval quality
//
// part 1 run_query_category_tests:
//   the same queries go through all three search methods, every document must get
//   the same score from each method, and each query category has its own rule
// part 2 run_performance_benchmark:
//   measured query latency, throughput, term lookup cost, memory and hash statistics
// part 3 run_retrieval_evaluation:
//   precision@10, recall@10 and mrr on the cranfield queries and relevance judgements
//
// method a = linear scan of the raw text   (search_linear_scan in query.c)
// method b = inverted index, terms found through the linked list   (lookup_term_list in index.c)
// method c = inverted index, terms found through the hash table    (lookup_term_hash in index.c)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include "search_engine.h"

#define METHOD_COUNT 3
#define MAX_QUERY_TERMS 64
#define MAX_QUERY_TEXT 512
#define MAX_TEST_CASES 16
#define SAMPLE_TERM_COUNT 30
#define MULTI_TERM_QUERY_COUNT 10
#define MAX_WORKLOAD_QUERIES (2 + SAMPLE_TERM_COUNT + MULTI_TERM_QUERY_COUNT)
#define MIN_TIMING_SECONDS 0.02
#define MAX_TIMING_REPETITIONS 1000000L
#define SCORE_TOLERANCE 0.000001

typedef enum
{
    METHOD_LINEAR_SCAN,
    METHOD_LIST_INDEX,
    METHOD_HASH_INDEX
} search_method;

static const char *method_names[METHOD_COUNT] =
{
    "A Linear Scan",
    "B Linked-List Index",
    "C Hash-Table Index"
};

typedef enum
{
    CHECK_EXACT_COUNT,      // number of results must equal expected_count
    CHECK_MINIMUM_COUNT,    // number of results must be at least expected_count
    CHECK_SAME_AS_REFERENCE // every score must equal the scores of reference_query
} check_type;

typedef struct
{
    char category[32];
    char query[MAX_QUERY_TEXT];
    check_type check;
    int expected_count;
    char reference_query[MAX_QUERY_TEXT];
} query_test_case;

// test terms are picked from the index itself, so nothing is hard-coded for one corpus
typedef struct
{
    char common_term[MAX_WORD_LEN];
    char rare_term[MAX_WORD_LEN];
    char middle_term[MAX_WORD_LEN];
    char absent_term[MAX_WORD_LEN];
    int common_frequency;
    int rare_frequency;
    int middle_frequency;
} selected_terms;

// shared inputs and working buffers, so helper functions need fewer parameters
typedef struct
{
    const InvertedIndex *index;
    const Document *docs;
    int doc_count;
    int score_size;        // largest doc_id + 1, so a score array can be indexed by doc_id
    double *scores;        // working scores for methods b and c
    SearchResult *results; // ranked output of the latest search
} benchmark_state;

// measured numbers for one search method
typedef struct
{
    double total_seconds;
    double average_seconds;
    double worst_seconds;
    char worst_query[MAX_QUERY_TEXT];
    double common_seconds;
    double rare_seconds;
} method_result;

// ---------- setup ----------

static double seconds_between(clock_t start, clock_t end)
{
    return (double)(end - start) / CLOCKS_PER_SEC;
}

static void finish_benchmark_state(benchmark_state *state)
{
    free(state->scores);
    free(state->results);
    state->scores = NULL;
    state->results = NULL;
}

// allocates the working buffers on the heap (the results array is too big for the stack)
static int start_benchmark_state(benchmark_state *state, const InvertedIndex *index,
                                 const Document docs[], int doc_count)
{
    int position;
    int largest_doc_id = 0;

    state->index = index;
    state->docs = docs;
    state->doc_count = doc_count;
    state->scores = NULL;
    state->results = NULL;

    for (position = 0; position < doc_count; position++)
    {
        if (docs[position].doc_id > largest_doc_id)
        {
            largest_doc_id = docs[position].doc_id;
        }
    }
    state->score_size = largest_doc_id + 1;

    state->scores = malloc((size_t)state->score_size * sizeof(double));
    state->results = malloc((size_t)MAX_RESULTS * sizeof(SearchResult));
    if (state->scores == NULL || state->results == NULL)
    {
        printf("Error: out of memory for benchmark buffers\n");
        finish_benchmark_state(state);
        return 0;
    }
    return 1;
}

// ---------- the three search methods ----------

// splits the query with normalize_and_tokenize from tokenizer.c and drops repeated terms
static int normalize_query(const char *query, char query_terms[][MAX_WORD_LEN])
{
    char raw_terms[MAX_QUERY_TERMS][MAX_WORD_LEN];
    int raw_count;
    int unique_count = 0;
    int raw_index;
    int unique_index;
    int duplicate;

    raw_count = normalize_and_tokenize(query, raw_terms, MAX_QUERY_TERMS);
    for (raw_index = 0; raw_index < raw_count; raw_index++)
    {
        duplicate = 0;
        for (unique_index = 0; unique_index < unique_count; unique_index++)
        {
            if (strcmp(query_terms[unique_index], raw_terms[raw_index]) == 0)
            {
                duplicate = 1;
            }
        }
        if (!duplicate)
        {
            strcpy(query_terms[unique_count], raw_terms[raw_index]);
            unique_count++;
        }
    }
    return unique_count;
}

// methods b and c: score = sum of query-term frequencies in the document
// the only difference between b and c is how each query term is found in the index
static int index_search(benchmark_state *state, const char *query, search_method method)
{
    char query_terms[MAX_QUERY_TERMS][MAX_WORD_LEN];
    const TermNode *term_entry;
    const PostingNode *posting;
    int term_count;
    int term_index;
    int doc_id;
    int result_count = 0;

    term_count = normalize_query(query, query_terms);
    for (doc_id = 0; doc_id < state->score_size; doc_id++)
    {
        state->scores[doc_id] = 0.0;
    }

    for (term_index = 0; term_index < term_count; term_index++)
    {
        if (method == METHOD_LIST_INDEX)
        {
            term_entry = lookup_term_list(state->index, query_terms[term_index]);
        }
        else
        {
            term_entry = lookup_term_hash(state->index, query_terms[term_index]);
        }
        // walk the posting list of this term and add its frequencies
        if (term_entry != NULL)
        {
            for (posting = term_entry->postings; posting != NULL; posting = posting->next)
            {
                if (posting->doc_id >= 0 && posting->doc_id < state->score_size)
                {
                    state->scores[posting->doc_id] += posting->term_freq;
                }
            }
        }
    }

    // keep every document with a positive score, then rank with merge_sort_results from query.c
    for (doc_id = 0; doc_id < state->score_size && result_count < MAX_RESULTS; doc_id++)
    {
        if (state->scores[doc_id] > 0.0)
        {
            state->results[result_count].doc_id = doc_id;
            state->results[result_count].score = state->scores[doc_id];
            state->results[result_count].matched_terms = 0;
            state->results[result_count].matched_list[0] = '\0';
            result_count++;
        }
    }
    if (result_count > 1)
    {
        merge_sort_results(state->results, 0, result_count - 1);
    }
    return result_count;
}

// the only place that chooses between the three methods
// every method writes ranked results into state->results and returns how many
static int run_search_method(benchmark_state *state, search_method method, const char *query)
{
    int result_count;

    switch (method)
    {
        case METHOD_LINEAR_SCAN:
            result_count = search_linear_scan(state->docs, state->doc_count, query,
                                              state->results, MAX_RESULTS);
            break;
        case METHOD_LIST_INDEX:
        case METHOD_HASH_INDEX:
            result_count = index_search(state, query, method);
            break;
        default:
            result_count = 0;
            break;
    }
    return result_count;
}

// runs a search and copies its result scores into scores_out[doc_id] for comparison
static int search_and_capture(benchmark_state *state, search_method method, const char *query,
                              double *scores_out)
{
    int result_count = run_search_method(state, method, query);
    int doc_id;
    int result_index;

    for (doc_id = 0; doc_id < state->score_size; doc_id++)
    {
        scores_out[doc_id] = 0.0;
    }
    for (result_index = 0; result_index < result_count; result_index++)
    {
        doc_id = state->results[result_index].doc_id;
        if (doc_id >= 0 && doc_id < state->score_size)
        {
            scores_out[doc_id] = state->results[result_index].score;
        }
    }
    return result_count;
}

// returns 1 if two score arrays agree for every document
static int same_scores(const double *first_scores, const double *second_scores, int score_size)
{
    int doc_id;

    for (doc_id = 0; doc_id < score_size; doc_id++)
    {
        if (fabs(first_scores[doc_id] - second_scores[doc_id]) > SCORE_TOLERANCE)
        {
            return 0;
        }
    }
    return 1;
}

// ---------- choosing test terms ----------

// index terms are always shorter than MAX_WORD_LEN, so strcpy is safe here
static void copy_term(char *destination, const char *term)
{
    strcpy(destination, term);
}

// walks the flat term list to pick the most common, the rarest and a middle term
static void select_terms(const InvertedIndex *index, selected_terms *terms)
{
    const TermNode *current;
    int target_frequency;
    int distance;
    int best_distance = -1;

    terms->common_term[0] = '\0';
    terms->rare_term[0] = '\0';
    terms->middle_term[0] = '\0';
    terms->common_frequency = 0;
    terms->rare_frequency = 0;
    terms->middle_frequency = 0;

    // pass 1: most common and rarest term (ties keep the first term in the list)
    for (current = index->list_head; current != NULL; current = current->next)
    {
        if (current->doc_freq > terms->common_frequency)
        {
            copy_term(terms->common_term, current->term);
            terms->common_frequency = current->doc_freq;
        }
        if (terms->rare_term[0] == '\0' || current->doc_freq < terms->rare_frequency)
        {
            copy_term(terms->rare_term, current->term);
            terms->rare_frequency = current->doc_freq;
        }
    }

    // pass 2: the term whose document frequency is closest to halfway between them
    target_frequency = (terms->common_frequency + terms->rare_frequency) / 2;
    for (current = index->list_head; current != NULL; current = current->next)
    {
        distance = abs(current->doc_freq - target_frequency);
        if (best_distance < 0 || distance < best_distance)
        {
            best_distance = distance;
            copy_term(terms->middle_term, current->term);
            terms->middle_frequency = current->doc_freq;
        }
    }

    // a made-up word, lengthened until it is really not in the index
    strcpy(terms->absent_term, "quantumbanana");
    while (lookup_term_hash(index, terms->absent_term) != NULL
           && strlen(terms->absent_term) < MAX_WORD_LEN - 2)
    {
        strcat(terms->absent_term, "q");
    }
}

// ---------- part 1: query category tests ----------

static void set_test_case(query_test_case *test_case, const char *category, const char *query,
                          check_type check, int expected_count, const char *reference_query)
{
    strcpy(test_case->category, category);
    strcpy(test_case->query, query);
    test_case->check = check;
    test_case->expected_count = expected_count;
    strcpy(test_case->reference_query, reference_query);
}

// builds "first separator second" into destination
static void join_terms(char *destination, const char *first, const char *separator, const char *second)
{
    strcpy(destination, first);
    strcat(destination, separator);
    strcat(destination, second);
}

static void to_upper_case(char *text)
{
    int position;

    for (position = 0; text[position] != '\0'; position++)
    {
        text[position] = (char)toupper((unsigned char)text[position]);
    }
}

// categories follow section 6.3 of the coursework brief, plus extra edge cases
static int build_test_cases(const selected_terms *terms, query_test_case cases[])
{
    char query_buffer[MAX_QUERY_TEXT];
    char reference_buffer[MAX_QUERY_TEXT];
    int count = 0;

    // single terms: number of results must equal the doc_freq stored in the index
    set_test_case(&cases[count], "Single term", terms->middle_term,
                  CHECK_EXACT_COUNT, terms->middle_frequency, "");
    count++;
    set_test_case(&cases[count], "Common term", terms->common_term,
                  CHECK_EXACT_COUNT, terms->common_frequency, "");
    count++;
    set_test_case(&cases[count], "Rare term", terms->rare_term,
                  CHECK_EXACT_COUNT, terms->rare_frequency, "");
    count++;

    // multiple terms: any-term matching, so at least as many results as the common term alone
    join_terms(query_buffer, terms->common_term, " ", terms->rare_term);
    set_test_case(&cases[count], "Multiple terms", query_buffer,
                  CHECK_MINIMUM_COUNT, terms->common_frequency, "");
    count++;

    set_test_case(&cases[count], "No match", terms->absent_term, CHECK_EXACT_COUNT, 0, "");
    count++;

    // punctuation: "a-b" must behave exactly like "a b"
    join_terms(query_buffer, terms->middle_term, "-", terms->rare_term);
    join_terms(reference_buffer, terms->middle_term, " ", terms->rare_term);
    set_test_case(&cases[count], "Punctuation", query_buffer,
                  CHECK_SAME_AS_REFERENCE, 0, reference_buffer);
    count++;

    // repeated term: "a a" must behave exactly like "a"
    join_terms(query_buffer, terms->middle_term, " ", terms->middle_term);
    set_test_case(&cases[count], "Repeated term", query_buffer,
                  CHECK_SAME_AS_REFERENCE, 0, terms->middle_term);
    count++;

    // upper case and extra spaces must not change anything
    strcpy(query_buffer, "   ");
    strcat(query_buffer, terms->middle_term);
    strcat(query_buffer, "   ");
    to_upper_case(query_buffer);
    set_test_case(&cases[count], "Case + spaces", query_buffer,
                  CHECK_SAME_AS_REFERENCE, 0, terms->middle_term);
    count++;

    set_test_case(&cases[count], "Empty query", "", CHECK_EXACT_COUNT, 0, "");
    count++;
    set_test_case(&cases[count], "Only punctuation", "?!...,;", CHECK_EXACT_COUNT, 0, "");
    count++;

    return count;
}

// checks the category rule on the baseline (linear scan) result
static int check_test_case(benchmark_state *state, const query_test_case *test_case,
                           int result_count, const double *scores, double *reference_scores)
{
    int passed = 0;

    switch (test_case->check)
    {
        case CHECK_EXACT_COUNT:
            passed = (result_count == test_case->expected_count);
            break;
        case CHECK_MINIMUM_COUNT:
            passed = (result_count >= test_case->expected_count);
            break;
        case CHECK_SAME_AS_REFERENCE:
            search_and_capture(state, METHOD_LINEAR_SCAN, test_case->reference_query, reference_scores);
            passed = same_scores(scores, reference_scores, state->score_size);
            break;
        default:
            passed = 0;
            break;
    }
    return passed;
}

static void print_expectation(const query_test_case *test_case)
{
    switch (test_case->check)
    {
        case CHECK_EXACT_COUNT:
            printf("results = %d", test_case->expected_count);
            break;
        case CHECK_MINIMUM_COUNT:
            printf("results >= %d", test_case->expected_count);
            break;
        case CHECK_SAME_AS_REFERENCE:
            printf("same scores as \"%s\"", test_case->reference_query);
            break;
        default:
            break;
    }
}

void run_query_category_tests(const InvertedIndex *index, const Document docs[], int doc_count)
{
    benchmark_state state;
    selected_terms terms;
    query_test_case cases[MAX_TEST_CASES];
    double *score_arrays[METHOD_COUNT + 1];
    int result_counts[METHOD_COUNT];
    char quoted_query[32];
    int case_count;
    int case_index;
    int method;
    int array_index;
    int memory_ok = 1;
    int consistent;
    int check_passed;
    int passed_count = 0;

    printf("\n=== Query Category Tests ===\n");
    if (index == NULL || docs == NULL || doc_count <= 0 || index->unique_terms == 0)
    {
        printf("Load documents and build the index first.\n");
        return;
    }
    if (!start_benchmark_state(&state, index, docs, doc_count))
    {
        return;
    }

    // one score array per method, plus a spare one for reference queries
    for (array_index = 0; array_index < METHOD_COUNT + 1; array_index++)
    {
        score_arrays[array_index] = malloc((size_t)state.score_size * sizeof(double));
        if (score_arrays[array_index] == NULL)
        {
            memory_ok = 0;
        }
    }

    if (!memory_ok)
    {
        printf("Error: out of memory for score arrays\n");
    }
    else
    {
        select_terms(index, &terms);
        case_count = build_test_cases(&terms, cases);

        printf("Terms chosen from the index: common \"%s\" (df=%d), middle \"%s\" (df=%d), rare \"%s\" (df=%d)\n\n",
               terms.common_term, terms.common_frequency, terms.middle_term, terms.middle_frequency,
               terms.rare_term, terms.rare_frequency);
        printf("%-17s %-24s %7s %7s %7s  %-5s %-6s %s\n",
               "Category", "Query", "Linear", "List", "Hash", "Agree", "Result", "Expectation");

        for (case_index = 0; case_index < case_count; case_index++)
        {
            for (method = 0; method < METHOD_COUNT; method++)
            {
                result_counts[method] = search_and_capture(&state, (search_method)method,
                                                           cases[case_index].query, score_arrays[method]);
            }

            // rule 1: all three methods must give every document the same score
            consistent = same_scores(score_arrays[METHOD_LINEAR_SCAN], score_arrays[METHOD_LIST_INDEX], state.score_size)
                      && same_scores(score_arrays[METHOD_LINEAR_SCAN], score_arrays[METHOD_HASH_INDEX], state.score_size);

            // rule 2: the category-specific expectation
            check_passed = check_test_case(&state, &cases[case_index], result_counts[METHOD_LINEAR_SCAN],
                                           score_arrays[METHOD_LINEAR_SCAN], score_arrays[METHOD_COUNT]);
            if (consistent && check_passed)
            {
                passed_count++;
            }

            // show the query in quotes, cut to fit the column
            strcpy(quoted_query, "\"");
            strncat(quoted_query, cases[case_index].query, 20);
            strcat(quoted_query, "\"");

            printf("%-17s %-24s %7d %7d %7d  %-5s %-6s ",
                   cases[case_index].category, quoted_query,
                   result_counts[METHOD_LINEAR_SCAN], result_counts[METHOD_LIST_INDEX],
                   result_counts[METHOD_HASH_INDEX],
                   consistent ? "yes" : "NO", (consistent && check_passed) ? "PASS" : "FAIL");
            print_expectation(&cases[case_index]);
            printf("\n");
        }
        printf("\nSummary: %d / %d query category tests passed\n", passed_count, case_count);
    }

    for (array_index = 0; array_index < METHOD_COUNT + 1; array_index++)
    {
        free(score_arrays[array_index]);
    }
    finish_benchmark_state(&state);
}

// ---------- part 2: performance benchmark ----------

// fixed, repeatable workload drawn from the vocabulary:
// most common term (worst case), rarest term, evenly spaced terms and three-term queries
static int build_workload(const InvertedIndex *index, const selected_terms *terms,
                          char workload[][MAX_QUERY_TEXT], char sample_terms[][MAX_WORD_LEN],
                          int *sample_count_out)
{
    const TermNode *current;
    int sample_count = 0;
    int query_count = 0;
    int position = 0;
    int step;
    int sample_index;

    strcpy(workload[query_count], terms->common_term);
    query_count++;
    strcpy(workload[query_count], terms->rare_term);
    query_count++;

    step = index->unique_terms / SAMPLE_TERM_COUNT;
    if (step < 1)
    {
        step = 1;
    }
    for (current = index->list_head;
         current != NULL && sample_count < SAMPLE_TERM_COUNT;
         current = current->next)
    {
        if (position % step == 0)
        {
            copy_term(sample_terms[sample_count], current->term);
            sample_count++;
        }
        position++;
    }

    for (sample_index = 0; sample_index < sample_count; sample_index++)
    {
        strcpy(workload[query_count], sample_terms[sample_index]);
        query_count++;
    }

    for (sample_index = 0; sample_index < MULTI_TERM_QUERY_COUNT && sample_count >= 3; sample_index++)
    {
        join_terms(workload[query_count], sample_terms[sample_index % sample_count], " ",
                   sample_terms[(sample_index + 10) % sample_count]);
        strcat(workload[query_count], " ");
        strcat(workload[query_count], sample_terms[(sample_index + 20) % sample_count]);
        query_count++;
    }

    *sample_count_out = sample_count;
    return query_count;
}

// does one full search, or only the term lookup when lookup_only is 1
static unsigned long perform_once(benchmark_state *state, search_method method, const char *text,
                                  int lookup_only)
{
    const TermNode *found;

    if (!lookup_only)
    {
        return (unsigned long)run_search_method(state, method, text);
    }
    if (method == METHOD_LIST_INDEX)
    {
        found = lookup_term_list(state->index, text);
    }
    else
    {
        found = lookup_term_hash(state->index, text);
    }
    return (found != NULL) ? (unsigned long)found->doc_freq : 0UL;
}

// repeats the operation `repetitions` times and returns the total seconds
static double time_batch(benchmark_state *state, search_method method, const char *text,
                         int lookup_only, long repetitions, unsigned long *checksum)
{
    clock_t start = clock();
    long run;

    for (run = 0; run < repetitions; run++)
    {
        *checksum += perform_once(state, method, text, lookup_only);
    }
    return seconds_between(start, clock());
}

// clock() is too coarse to time one fast operation,
// so double the repetitions until the batch takes long enough, then divide
static double time_operation(benchmark_state *state, search_method method, const char *text,
                             int lookup_only, unsigned long *checksum)
{
    long repetitions = 1;
    double elapsed = time_batch(state, method, text, lookup_only, repetitions, checksum);

    while (elapsed < MIN_TIMING_SECONDS && repetitions < MAX_TIMING_REPETITIONS)
    {
        repetitions = repetitions * 2;
        elapsed = time_batch(state, method, text, lookup_only, repetitions, checksum);
    }
    return elapsed / (double)repetitions;
}

// all methods must return the same number of results for every workload query
static int check_workload_agreement(benchmark_state *state, char workload[][MAX_QUERY_TEXT], int query_count)
{
    int query_index;
    int method;
    int baseline_count;
    int all_agree = 1;

    for (query_index = 0; query_index < query_count; query_index++)
    {
        baseline_count = run_search_method(state, METHOD_LINEAR_SCAN, workload[query_index]);
        for (method = 1; method < METHOD_COUNT; method++)
        {
            if (run_search_method(state, (search_method)method, workload[query_index]) != baseline_count)
            {
                all_agree = 0;
            }
        }
    }
    return all_agree;
}

static void print_hash_statistics(const InvertedIndex *index)
{
    const TermNode *current;
    int bucket;
    int chain_length;
    int longest_chain = 0;
    int used_buckets = 0;

    for (bucket = 0; bucket < HASH_TABLE_SIZE; bucket++)
    {
        chain_length = 0;
        for (current = index->buckets[bucket]; current != NULL; current = current->bucket_next)
        {
            chain_length++;
        }
        if (chain_length > 0)
        {
            used_buckets++;
        }
        if (chain_length > longest_chain)
        {
            longest_chain = chain_length;
        }
    }
    printf("Hash table: %d buckets, %d used, load factor %.2f, longest chain %d terms\n",
           HASH_TABLE_SIZE, used_buckets, (double)index->unique_terms / HASH_TABLE_SIZE, longest_chain);
}

static void print_memory_report(const InvertedIndex *index, const Document docs[], int doc_count)
{
    long raw_text_bytes = 0;
    long node_bytes;
    long hash_extra_bytes;
    int position;

    for (position = 0; position < doc_count; position++)
    {
        raw_text_bytes += docs[position].file_size;
    }
    node_bytes = (long)index->unique_terms * (long)sizeof(TermNode)
               + (long)index->total_postings * (long)sizeof(PostingNode);
    // the hash table needs the bucket array plus one bucket_next pointer per term
    hash_extra_bytes = (long)sizeof(index->buckets) + (long)index->unique_terms * (long)sizeof(TermNode *);

    printf("Memory: raw text %ld KB (needed by linear scan), index nodes %ld KB (estimated), "
           "%ld KB (reported by index.c)\n",
           raw_text_bytes / 1024, node_bytes / 1024, index->memory_bytes / 1024);
    printf("Extra memory for hash-table access: %ld KB (bucket array + bucket_next pointers)\n",
           hash_extra_bytes / 1024);
}

void run_performance_benchmark(const InvertedIndex *index, const Document docs[], int doc_count)
{
    benchmark_state state;
    selected_terms terms;
    char workload[MAX_WORKLOAD_QUERIES][MAX_QUERY_TEXT];
    char sample_terms[SAMPLE_TERM_COUNT][MAX_WORD_LEN];
    method_result results[METHOD_COUNT];
    double hit_lookup_seconds[METHOD_COUNT];
    double miss_lookup_seconds[METHOD_COUNT];
    double latency;
    double saving_per_query;
    unsigned long checksum = 0;
    int sample_count;
    int query_count;
    int query_index;
    int method;

    printf("\n=== Performance Benchmark ===\n");
    if (index == NULL || docs == NULL || doc_count <= 0 || index->unique_terms == 0)
    {
        printf("Load documents and build the index first.\n");
        return;
    }
    if (!start_benchmark_state(&state, index, docs, doc_count))
    {
        return;
    }

    select_terms(index, &terms);
    query_count = build_workload(index, &terms, workload, sample_terms, &sample_count);

    printf("Corpus: %d documents, %d unique terms, %d postings, index built in %.1f ms\n",
           doc_count, index->unique_terms, index->total_postings, index->build_time_ms);
    printf("Workload: %d queries (most common term, rarest term, %d sampled terms, %d three-term queries)\n",
           query_count, sample_count, query_count - 2 - sample_count);
    printf("All methods return the same number of results: %s\n",
           check_workload_agreement(&state, workload, query_count) ? "yes" : "NO");

    // 1. full query latency of each method
    for (method = 0; method < METHOD_COUNT; method++)
    {
        results[method].total_seconds = 0.0;
        results[method].worst_seconds = 0.0;
        results[method].worst_query[0] = '\0';
        for (query_index = 0; query_index < query_count; query_index++)
        {
            latency = time_operation(&state, (search_method)method, workload[query_index], 0, &checksum);
            results[method].total_seconds += latency;
            if (latency > results[method].worst_seconds)
            {
                results[method].worst_seconds = latency;
                strcpy(results[method].worst_query, workload[query_index]);
            }
            if (query_index == 0)
            {
                results[method].common_seconds = latency;
            }
            if (query_index == 1)
            {
                results[method].rare_seconds = latency;
            }
        }
        results[method].average_seconds = results[method].total_seconds / query_count;
    }

    printf("\n%-20s %12s %12s %12s %10s\n", "Method", "Avg (ms)", "Worst (ms)", "Queries/s", "Speed-up");
    for (method = 0; method < METHOD_COUNT; method++)
    {
        printf("%-20s %12.4f %12.4f %12.0f %9.1fx\n",
               method_names[method], results[method].average_seconds * 1000.0,
               results[method].worst_seconds * 1000.0, 1.0 / results[method].average_seconds,
               results[METHOD_LINEAR_SCAN].average_seconds / results[method].average_seconds);
    }

    // 2. term lookup only: this isolates the linked list versus the hash table
    for (method = METHOD_LIST_INDEX; method < METHOD_COUNT; method++)
    {
        hit_lookup_seconds[method] = 0.0;
        for (query_index = 0; query_index < sample_count; query_index++)
        {
            hit_lookup_seconds[method] += time_operation(&state, (search_method)method,
                                                         sample_terms[query_index], 1, &checksum);
        }
        hit_lookup_seconds[method] /= sample_count;
        miss_lookup_seconds[method] = time_operation(&state, (search_method)method, terms.absent_term, 1, &checksum);
    }
    printf("\nTerm lookup only (microseconds):\n");
    printf("%-20s %18s %18s\n", "Method", "found (average)", "not found");
    for (method = METHOD_LIST_INDEX; method < METHOD_COUNT; method++)
    {
        printf("%-20s %18.3f %18.3f\n", method_names[method],
               hit_lookup_seconds[method] * 1000000.0, miss_lookup_seconds[method] * 1000000.0);
    }

    // 3. query selectivity: a term in many documents versus a term in one document
    printf("\nQuery selectivity (ms per query):\n");
    printf("%-20s %18s %18s\n", "Method", "common term", "rare term");
    printf("%-20s %18s %18s\n", "", terms.common_term, terms.rare_term);
    printf("%-20s %18d %18d\n", "(documents matched)", terms.common_frequency, terms.rare_frequency);
    for (method = 0; method < METHOD_COUNT; method++)
    {
        printf("%-20s %18.4f %18.4f\n", method_names[method],
               results[method].common_seconds * 1000.0, results[method].rare_seconds * 1000.0);
    }

    // 4. break-even: how many queries before building the index has paid for itself
    printf("\nBreak-even point (index build time / time saved per query):\n");
    for (method = METHOD_LIST_INDEX; method < METHOD_COUNT; method++)
    {
        saving_per_query = results[METHOD_LINEAR_SCAN].average_seconds - results[method].average_seconds;
        if (saving_per_query > 0.0)
        {
            printf("  %-20s pays off after about %.0f queries\n", method_names[method],
                   (index->build_time_ms / 1000.0) / saving_per_query);
        }
        else
        {
            printf("  %-20s never pays off on this workload\n", method_names[method]);
        }
    }

    // 5. memory and hash table health
    printf("\n");
    print_memory_report(index, docs, doc_count);
    print_hash_statistics(index);
    printf("Worst query for each method:\n");
    for (method = 0; method < METHOD_COUNT; method++)
    {
        printf("  %-20s \"%s\"\n", method_names[method], results[method].worst_query);
    }
    // printing the checksum uses every result, so the compiler cannot skip the timed work
    printf("Checksum: %lu\n", checksum);

    finish_benchmark_state(&state);
}

// ---------- part 3: retrieval quality on cranfield ----------
//
// uses three files of the cranfield collection:
//   collection file (cran.all.1400): only read to find the <docno> of each document, in order
//   query file (cran.qry):           <num> and <title> of every test query
//   qrels file (cranqrel):           one line per relevant pair, "query_id 0 docno relevance"
// the loader gives out doc_id in the same order as the documents are in the collection file,
// so the k-th <docno> in the file belongs to docs[k]
//
// for every query that has at least one relevant document:
//   precision@10 = relevant documents in the top 10 / 10
//   recall@10    = relevant documents in the top 10 / all relevant documents of the query
//   reciprocal rank = 1 / rank of the first relevant document (0 if none is returned)
// the program prints the average of each one, once for plain scoring and once for tf-idf

#define EVAL_MAX_QUERIES 400
#define EVAL_QUERY_TEXT 1024
#define EVAL_MAX_QRELS 5000
#define EVAL_LINE_LENGTH 1024
#define EVAL_TOP_K 10

// everything read from the three files, kept in global arrays because they are big
static int eval_docnos[MAX_DOCS];
static int eval_query_numbers[EVAL_MAX_QUERIES];
static char eval_query_texts[EVAL_MAX_QUERIES][EVAL_QUERY_TEXT];
static int eval_qrel_query[EVAL_MAX_QRELS];
static int eval_qrel_docno[EVAL_MAX_QRELS];

// reads the <docno> of every document in the collection file, in file order
// returns how many were found, or -1 if the file cannot be opened
static int read_docnos(const char *collection_path)
{
    FILE *file;
    char line[EVAL_LINE_LENGTH];
    char *tag;
    int count = 0;

    file = fopen(collection_path, "r");
    if (file == NULL)
    {
        return -1;
    }

    while (fgets(line, EVAL_LINE_LENGTH, file) != NULL)
    {
        tag = strstr(line, "<docno>");
        if (tag != NULL && count < MAX_DOCS)
        {
            eval_docnos[count] = atoi(tag + 7); // 7 = length of "<docno>"
            count++;
        }
    }

    fclose(file);
    return count;
}

// adds one line of query text to the end of a query, with a space in between
static void append_query_text(char *query_text, const char *line)
{
    if (strlen(query_text) + strlen(line) + 2 < EVAL_QUERY_TEXT)
    {
        strcat(query_text, " ");
        strcat(query_text, line);
    }
}

// reads every <num> and the <title> text after it
// returns how many queries were read, or -1 if the file cannot be opened
static int read_queries(const char *query_path)
{
    FILE *file;
    char line[EVAL_LINE_LENGTH];
    char *tag;
    char *text_start;
    int count = 0;
    int inside_title = 0;
    int full = 0;

    file = fopen(query_path, "r");
    if (file == NULL)
    {
        return -1;
    }

    while (full == 0 && fgets(line, EVAL_LINE_LENGTH, file) != NULL)
    {
        // a new query starts at <num>
        tag = strstr(line, "<num>");
        if (tag != NULL)
        {
            if (count == EVAL_MAX_QUERIES)
            {
                full = 1;
            }
            else
            {
                eval_query_numbers[count] = atoi(tag + 5); // 5 = length of "<num>"
                eval_query_texts[count][0] = '\0';
                count++;
            }
        }

        // the query text is everything between <title> and </title>, maybe over many lines
        text_start = line;
        tag = strstr(line, "<title>");
        if (tag != NULL)
        {
            inside_title = 1;
            text_start = tag + 7; // 7 = length of "<title>"
        }

        if (full == 0 && inside_title == 1 && count > 0)
        {
            tag = strstr(text_start, "</title>");
            if (tag != NULL)
            {
                *tag = '\0'; // cut the line at </title>
                inside_title = 0;
            }
            append_query_text(eval_query_texts[count - 1], text_start);
        }
    }

    if (full == 1)
    {
        printf("Warning: only the first %d queries were read\n", EVAL_MAX_QUERIES);
    }
    fclose(file);
    return count;
}

// reads the relevance judgements, only pairs with a relevance above 0 are kept
// returns how many were kept, or -1 if the file cannot be opened
static int read_qrels(const char *qrels_path)
{
    FILE *file;
    int query_id;
    int unused_column;
    int docno;
    int relevance;
    int count = 0;

    file = fopen(qrels_path, "r");
    if (file == NULL)
    {
        return -1;
    }

    while (count < EVAL_MAX_QRELS
           && fscanf(file, "%d %d %d %d", &query_id, &unused_column, &docno, &relevance) == 4)
    {
        if (relevance > 0)
        {
            eval_qrel_query[count] = query_id;
            eval_qrel_docno[count] = docno;
            count++;
        }
    }

    fclose(file);
    return count;
}

// the cranfield query file numbers its queries 1, 2, 4, 8, ... but some qrels files
// number them 1, 2, 3, ... in file order instead
// returns 1 if every qrels query id is one of the <num> values, otherwise 0
static int qrels_use_query_numbers(int query_count, int qrel_count)
{
    int qrel_position;
    int query_position;
    int found;

    for (qrel_position = 0; qrel_position < qrel_count; qrel_position++)
    {
        found = 0;
        for (query_position = 0; query_position < query_count; query_position++)
        {
            if (eval_query_numbers[query_position] == eval_qrel_query[qrel_position])
            {
                found = 1;
            }
        }
        if (found == 0)
        {
            return 0;
        }
    }
    return 1;
}

// runs every query with one scoring method and prints the averages
// docno_of_doc_id[doc_id] gives the cranfield docno of a document
// relevant_flags must have room for largest_docno + 1 numbers
static void evaluate_scoring(const InvertedIndex *index, const Document docs[], int doc_count,
                             int use_tfidf, const int docno_of_doc_id[], int largest_doc_id,
                             int largest_docno, int relevant_flags[], SearchResult results[],
                             int query_count, int qrel_count, int use_query_numbers)
{
    double precision_sum = 0.0;
    double recall_sum = 0.0;
    double reciprocal_rank_sum = 0.0;
    int evaluated_count = 0;
    int query_position;
    int query_id;
    int qrel_position;
    int relevant_total;
    int relevant_in_top;
    int first_relevant_rank;
    int result_count;
    int rank;
    int doc_id;
    int docno;

    for (query_position = 0; query_position < query_count; query_position++)
    {
        if (use_query_numbers == 1)
        {
            query_id = eval_query_numbers[query_position];
        }
        else
        {
            query_id = query_position + 1;
        }

        // mark the relevant documents of this query
        for (docno = 0; docno <= largest_docno; docno++)
        {
            relevant_flags[docno] = 0;
        }
        relevant_total = 0;
        for (qrel_position = 0; qrel_position < qrel_count; qrel_position++)
        {
            if (eval_qrel_query[qrel_position] == query_id)
            {
                relevant_total++;
                docno = eval_qrel_docno[qrel_position];
                if (docno >= 0 && docno <= largest_docno)
                {
                    relevant_flags[docno] = 1;
                }
            }
        }

        // queries without any relevant document cannot be scored, so they are skipped
        if (relevant_total > 0)
        {
            result_count = search_inverted_index(index, docs, doc_count, eval_query_texts[query_position],
                                                 use_tfidf, results, MAX_RESULTS);
            relevant_in_top = 0;
            first_relevant_rank = 0;

            for (rank = 0; rank < result_count; rank++)
            {
                doc_id = results[rank].doc_id;
                docno = -1;
                if (doc_id >= 0 && doc_id <= largest_doc_id)
                {
                    docno = docno_of_doc_id[doc_id];
                }

                if (docno >= 0 && docno <= largest_docno && relevant_flags[docno] == 1)
                {
                    if (rank < EVAL_TOP_K)
                    {
                        relevant_in_top++;
                    }
                    if (first_relevant_rank == 0)
                    {
                        first_relevant_rank = rank + 1;
                    }
                }
            }

            precision_sum += (double)relevant_in_top / EVAL_TOP_K;
            recall_sum += (double)relevant_in_top / relevant_total;
            if (first_relevant_rank > 0)
            {
                reciprocal_rank_sum += 1.0 / first_relevant_rank;
            }
            evaluated_count++;
        }
    }

    if (use_tfidf == 1)
    {
        printf("%-22s", "TF-IDF scoring");
    }
    else
    {
        printf("%-22s", "Plain tf scoring");
    }

    if (evaluated_count == 0)
    {
        printf("no query has relevance judgements\n");
    }
    else
    {
        printf("%10d %14.4f %14.4f %10.4f\n", evaluated_count,
               precision_sum / evaluated_count, recall_sum / evaluated_count,
               reciprocal_rank_sum / evaluated_count);
    }
}

// part 3 entry point
// the documents must be the cranfield collection loaded from collection_path,
// and the index must already be built from them
void run_retrieval_evaluation(const InvertedIndex *index, const Document docs[], int doc_count,
                              const char *collection_path, const char *query_path, const char *qrels_path)
{
    int docno_count;
    int query_count;
    int qrel_count;
    int use_query_numbers;
    int largest_doc_id = 0;
    int largest_docno = 0;
    int position;
    int *docno_of_doc_id;
    int *relevant_flags;
    SearchResult *results;

    printf("\n=== Retrieval Quality (Cranfield) ===\n");
    if (index == NULL || docs == NULL || doc_count <= 0 || index->unique_terms == 0
        || collection_path == NULL || query_path == NULL || qrels_path == NULL)
    {
        printf("Load the Cranfield documents and build the index first.\n");
        return;
    }

    // read the three files
    docno_count = read_docnos(collection_path);
    if (docno_count < 0)
    {
        printf("Error: cannot open %s\n", collection_path);
        return;
    }
    if (docno_count != doc_count)
    {
        printf("Error: %s has %d documents but %d are loaded, load the Cranfield collection first\n",
               collection_path, docno_count, doc_count);
        return;
    }

    query_count = read_queries(query_path);
    if (query_count <= 0)
    {
        printf("Error: no queries could be read from %s\n", query_path);
        return;
    }

    qrel_count = read_qrels(qrels_path);
    if (qrel_count <= 0)
    {
        printf("Error: no relevance judgements could be read from %s\n", qrels_path);
        return;
    }

    // build the doc_id -> docno table
    for (position = 0; position < doc_count; position++)
    {
        if (docs[position].doc_id > largest_doc_id)
        {
            largest_doc_id = docs[position].doc_id;
        }
        if (eval_docnos[position] > largest_docno)
        {
            largest_docno = eval_docnos[position];
        }
    }

    docno_of_doc_id = malloc((size_t)(largest_doc_id + 1) * sizeof(int));
    relevant_flags = malloc((size_t)(largest_docno + 1) * sizeof(int));
    results = malloc((size_t)MAX_RESULTS * sizeof(SearchResult));
    if (docno_of_doc_id == NULL || relevant_flags == NULL || results == NULL)
    {
        printf("Error: out of memory for the evaluation\n");
        free(docno_of_doc_id);
        free(relevant_flags);
        free(results);
        return;
    }

    for (position = 0; position <= largest_doc_id; position++)
    {
        docno_of_doc_id[position] = -1;
    }
    for (position = 0; position < doc_count; position++)
    {
        if (docs[position].doc_id >= 0)
        {
            docno_of_doc_id[docs[position].doc_id] = eval_docnos[position];
        }
    }

    use_query_numbers = qrels_use_query_numbers(query_count, qrel_count);

    printf("Documents: %d, queries: %d, relevant pairs: %d\n", doc_count, query_count, qrel_count);
    if (use_query_numbers == 1)
    {
        printf("Qrels query ids match the <num> values in the query file\n");
    }
    else
    {
        printf("Qrels query ids are 1, 2, 3, ... in query file order (they do not match <num>)\n");
    }

    printf("\n%-22s%10s %14s %14s %10s\n", "Scoring", "Queries", "Precision@10", "Recall@10", "MRR");
    evaluate_scoring(index, docs, doc_count, 0, docno_of_doc_id, largest_doc_id, largest_docno,
                     relevant_flags, results, query_count, qrel_count, use_query_numbers);
    evaluate_scoring(index, docs, doc_count, 1, docno_of_doc_id, largest_doc_id, largest_docno,
                     relevant_flags, results, query_count, qrel_count, use_query_numbers);

    free(docno_of_doc_id);
    free(relevant_flags);
    free(results);
}
