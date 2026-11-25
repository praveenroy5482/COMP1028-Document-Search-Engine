#include "search_engine.h"

// todo load and sort stopwords from file
int load_stopwords(const char *file_path, char stopwords[][MAX_WORD_LEN], int max_stopwords)
{
    (void)file_path;
    (void)stopwords;
    (void)max_stopwords;
    return 0;
}

// todo check whether a word exists in the stopword list
int is_stopword(const char *word, const char stopwords[][MAX_WORD_LEN], int stopword_count)
{
    (void)word;
    (void)stopwords;
    (void)stopword_count;
    return 0;
}

// todo lowercase text and split on non-alphanumeric separators
int normalize_and_tokenize(const char *text, char tokens[][MAX_WORD_LEN], int max_tokens)
{
    (void)text;
    (void)tokens;
    (void)max_tokens;
    return 0;
}

// todo count total and unique non-stopword terms in one document
void compute_document_term_counts(Document *doc, const char stopwords[][MAX_WORD_LEN], int stopword_count)
{
    (void)doc;
    (void)stopwords;
    (void)stopword_count;
}
