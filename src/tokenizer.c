#include "search_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
// todo load and sort stopwords from file
int load_stopwords(const char *file_path, char stopwords[][MAX_WORD_LEN], int max_stopwords)
{
    FILE *fp;        // open the file
    char words[100]; // a temporary box for one word
    int count = 0;   // count how many stopwords are loaded
    int a;
    if (file_path == NULL || stopwords == NULL || max_stopwords <= 0)
    {
        return 0;
    }
    fp = fopen(file_path, "r");
    // check whether the file is opened successfully
    if (!fp)
    {
        fprintf(stderr, "Error opening stopwords file\n");
        return 0;
    }
    // read words from the file until EOF or max_stopwords is reached
    while (count < max_stopwords && fscanf(fp, "%99s", words) == 1)
    {
        if (strlen(words) >= MAX_WORD_LEN) // check whether the word is too long
        {
            fprintf(stderr, "Stopword too long: %s\n", words);
            continue;
        }
        for (a = 0; words[a] != '\0'; a++) // convert the word to lowercase
        {
            words[a] = (char)tolower((unsigned char)words[a]);
        }
        strcpy(stopwords[count], words); // copy the word to the stopwords array
        count++;
    }

    fclose(fp);   // close the file
    return count; // return the number of stopwords loaded
}
// todo check whether a word exists in the stopword list
int is_stopword(const char *word, const char stopwords[][MAX_WORD_LEN], int stopword_count)
{
    int i;
    if (word == NULL || stopwords == NULL || stopword_count <= 0)
    {
        return 0;
    }
    // compare the word with each stopword in the list
    for (i = 0; i < stopword_count; i++)
    { // strcmp return 0 if the two strings are equal
        if (strcmp(word, stopwords[i]) == 0)
        {
            return 1; // find it, return 1
        }
    }
    return 0; // not find it, return 0
}

// todo lowercase text and split on non-alphanumeric separators
int normalize_and_tokenize(const char *text, char tokens[][MAX_WORD_LEN], int max_tokens)
{
    int count = 0; // how many words we have finished
    int a = 0;     // index of the text
    int b = 0;     // index of the current token

    if (text == NULL || tokens == NULL || max_tokens <= 0)
    {
        return 0;
    }

    // loop through the text until we reach the end
    for (a = 0;; a++)
    {
        char c = text[a];

        if (isalnum((unsigned char)c))
        { // if the character is a letter or digit, add it to the current token
            if (b < MAX_WORD_LEN - 1)
            {
                tokens[count][b] = (char)tolower((unsigned char)c);
                b++;
            }
        }
        else
        { // if it is a separator, finish the current token and start a new one
            if (b > 0)
            {
                tokens[count][b] = '\0';
                count++;
                b = 0;
                // if the arry is full, return the count
                if (count >= max_tokens)
                {
                    return count;
                }
            }

            if (c == '\0') // if we reach the end of the text, break the loop
            {
                break;
            }
        }
    }

    return count;
}

// todo count total and unique non-stopword terms in one document
void compute_document_term_counts(Document *doc, const char stopwords[][MAX_WORD_LEN], int stopword_count)
{
    char (*tokens)[MAX_WORD_LEN]; // a list of words extracted from the document
    int token_count;
    int max_tokens;
    int total = 0;
    int unique = 0;
    int a, b;
    int found;
    // check whether the document and its content are valid
    if (doc != NULL)
    {
        doc->total_terms = 0;
        doc->unique_terms = 0;
    }
    if (doc == NULL || doc->content == NULL)
    {
        return;
    }

    // a word needs at least 1 letter + 1 separator, so tokens <= length/2 + 1
    max_tokens = (int)strlen(doc->content) / 2 + 1;
    tokens = malloc(max_tokens * sizeof(*tokens));
    if (tokens == NULL)
    {
        return; // not enough memory, return
    }

    // split the text into lowercase words
    token_count = normalize_and_tokenize(doc->content, tokens, max_tokens);

    // Look at every word
    for (a = 0; a < token_count; a++)
    { // check whether this word is a stopword
        if (is_stopword(tokens[a], stopwords, stopword_count))
        {
            continue;
        }

        // check whether this word already appeared among the kept words
        found = 0;
        for (b = 0; b < unique; b++)
        {
            if (strcmp(tokens[b], tokens[a]) == 0)
            {
                found = 1;
                break;
            }
        } // if we find it, we don't count it as unique
        if (!found)
        {
            // move the kept word to the front of the array, so we can count unique words later
            if (unique != a) // if total and a are the same, don't need to copy
            {
                strcpy(tokens[unique], tokens[a]);
            }
            unique++;
        }
        total++;
    }
    // save the total and unique counts to the document structure
    doc->total_terms = total;
    doc->unique_terms = unique;

    free(tokens); // give back the memory, so there is no memory leak
}