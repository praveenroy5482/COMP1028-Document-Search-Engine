#include "search_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int storage_err(const char *msg)
{
    fprintf(stderr, "storage error: %s\n", msg);
    return 0;
}

int save_index_binary(const char *filepath, const InvertedIndex *index, const Document doc_arr[], int doc_total)
{
    FILE *fp = fopen(filepath, "wb");
    if(fp == NULL)
    {
        return storage_err("failed open file for write");
    }
    if(index == NULL || doc_arr == NULL)
    {
        fclose(fp);
        return storage_err("invalid data");
    }
    fwrite(&doc_total, sizeof(int), 1, fp);
    for(int i = 0; i < doc_total; i++)
    {
        fwrite(&doc_arr[i].doc_id, sizeof(int),1,fp);
        fwrite(&doc_arr[i].file_size, sizeof(long),1,fp);
        fwrite(&doc_arr[i].total_terms, sizeof(int),1,fp);
        fwrite(&doc_arr[i].unique_terms, sizeof(int),1,fp);
        fwrite(doc_arr[i].title, sizeof(char), MAX_TITLE_LEN, fp);
        fwrite(doc_arr[i].filename, sizeof(char), MAX_PATH_LEN, fp);
    }
    fwrite(&index->unique_terms, sizeof(int), 1, fp);
    TermNode *t = index->list_head;
    while(t != NULL)
    {
        fwrite(t->term, sizeof(char), MAX_WORD_LEN, fp);
        fwrite(&t->doc_freq, sizeof(int), 1, fp);
        PostingNode *p = t->postings;
        while(p != NULL)
        {
            fwrite(&p->doc_id, sizeof(int), 1, fp);
            fwrite(&p->term_freq, sizeof(int), 1, fp);
            p = p->next;
        }
        t = t->next;
    }
    fclose(fp);
    return 1;
}

int load_index_binary(const char *filepath, InvertedIndex *index, Document doc_arr[], int *doc_total_out)
{
    FILE *fp = fopen(filepath, "rb");
    if(fp == NULL)
    {
        return storage_err("cannot open binary file");
    }
    int total = 0;
    if(fread(&total, sizeof(int),1,fp) != 1 || total < 0 || total > MAX_DOCS)
    {
        fclose(fp);
        return storage_err("invalid binary file");
    }
    *doc_total_out = total;
    for(int i=0; i < total; i++)
    {
        if(fread(&doc_arr[i].doc_id, sizeof(int),1,fp) != 1 ||
           fread(&doc_arr[i].file_size, sizeof(long),1,fp) != 1 ||
           fread(&doc_arr[i].total_terms, sizeof(int),1,fp) != 1 ||
           fread(&doc_arr[i].unique_terms, sizeof(int),1,fp) != 1 ||
           fread(doc_arr[i].title, sizeof(char), MAX_TITLE_LEN, fp) != MAX_TITLE_LEN ||
           fread(doc_arr[i].filename, sizeof(char), MAX_PATH_LEN, fp) != MAX_PATH_LEN)
        {
            fclose(fp);
            return storage_err("corrupt doc record");
        }
        doc_arr[i].content = NULL;
    }
    free_inverted_index(index);
    int term_count = 0;
    if(fread(&term_count, sizeof(int), 1, fp) != 1 || term_count < 0)
    {
        fclose(fp);
        return storage_err("corrupt term count");
    }
    for(int i=0; i < term_count; i++)
    {
        char term[MAX_WORD_LEN];
        int df = 0;
        if(fread(term, sizeof(char), MAX_WORD_LEN, fp) != MAX_WORD_LEN ||
           fread(&df, sizeof(int), 1, fp) != 1 || df < 0)
        {
            free_inverted_index(index);
            fclose(fp);
            return storage_err("corrupt term");
        }
        term[MAX_WORD_LEN - 1] = '\0';
        for(int j=0; j < df; j++)
        {
            int did = 0, tf = 0;
            if(fread(&did, sizeof(int), 1, fp) != 1 || fread(&tf, sizeof(int), 1, fp) != 1 ||
               !insert_posting(index, term, did))
            {
                free_inverted_index(index);
                fclose(fp);
                return storage_err("corrupt posting");
            }
            TermNode *tn = lookup_term_hash(index, term);
            if(tn != NULL && tn->postings != NULL)
            {
                tn->postings->term_freq = tf;
            }
        }
    }
    fclose(fp);
    return 1;
}

int export_results_txt(const char *out_path, const char *query, const SearchResult res_list[], int res_count, const Document docs[], int doc_count)
{
    (void)query;
    FILE *fp = fopen(out_path, "w");
    if(fp == NULL)
    {
        return storage_err("cannot create output txt");
    }
    for(int k=0; k < res_count; k++)
    {
        const char *title = "";
        for(int j=0; j < doc_count; j++)
        {
            if(docs[j].doc_id == res_list[k].doc_id)
            {
                title = docs[j].title;
                break;
            }
        }
        fprintf(fp,"Rank: %d, DocID: %d, Title: %s, Score: %.3f\n",
                k+1, res_list[k].doc_id, title, res_list[k].score);
    }
    fclose(fp);
    return 1;
}

int export_results_csv(const char *out_path, const char *query, const SearchResult res_list[], int res_count, const Document docs[], int doc_count)
{
    (void)query;
    FILE *fp = fopen(out_path, "w");
    if(fp == NULL)
    {
        return storage_err("cannot create output csv");
    }
    fprintf(fp, "rank,doc_id,title,score\n");
    for(int k=0; k < res_count; k++)
    {
        const char *title = "";
        for(int j=0; j < doc_count; j++)
        {
            if(docs[j].doc_id == res_list[k].doc_id)
            {
                title = docs[j].title;
                break;
            }
        }
        fprintf(fp, "%d,%d,\"%s\",%.3f\n",
                k+1, res_list[k].doc_id, title, res_list[k].score);
    }
    fclose(fp);
    return 1;
}
