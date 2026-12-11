#include "search_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>

static int loader_err(const char *msg)
{
    fprintf(stderr, "loader error: %s\n", msg);
    return -1;
}

static int combine_path(const char *folder, const char *fname, char fullpath[MAX_PATH_LEN])
{
    size_t flen = strlen(folder);
    if (flen + strlen(fname) + 2 > MAX_PATH_LEN)
    {
        return loader_err("path too long");
    }
    strcpy(fullpath, folder);
    fullpath[flen] = '/';
    strcpy(fullpath + flen + 1, fname);
    return 0;
}

static int read_single_file(const char *path, Document *doc)
{
    FILE *fp = fopen(path, "r");
    if (fp == NULL)
    {
        fprintf(stderr, "cannot open %s\n", path);
        return -1;
    }
    char temp_buf[1024];
    size_t total_size = 0;
    size_t cap = 1024;
    doc->content = malloc(cap);
    if (doc->content == NULL)
    {
        fclose(fp);
        return loader_err("malloc fail");
    }
    doc->content[0] = '\0';

    while (fgets(temp_buf, sizeof(temp_buf), fp) != NULL)
    {
        size_t line_len = strlen(temp_buf);
        if (total_size + line_len + 1 >= cap)
        {
            cap *= 2;
            char *new_mem = realloc(doc->content, cap);
            if (new_mem == NULL)
            {
                free(doc->content);
                fclose(fp);
                return loader_err("realloc failed");
            }
            doc->content = new_mem;
        }
        strcat(doc->content, temp_buf);
        total_size += line_len;
    }
    doc->file_size = total_size;
    fclose(fp);
    return 0;
}

int load_documents_from_folder(const char *folder_path, Document docs[], int max_docs)
{
    DIR *dir = opendir(folder_path);
    if (dir == NULL)
    {
        return loader_err("cannot open target folder");
    }
    struct dirent *entry;
    int doc_count = 0;

    while ((entry = readdir(dir)) != NULL && doc_count < max_docs)
    {
        int name_len = strlen(entry->d_name);
        if (name_len > 4 && strcmp(entry->d_name + name_len - 4, ".txt") == 0)
        {
            char full_path[MAX_PATH_LEN];
            if (combine_path(folder_path, entry->d_name, full_path) != 0)
                continue;

            Document *curr_doc = &docs[doc_count];
            if (read_single_file(full_path, curr_doc) == 0)
            {
                curr_doc->doc_id = doc_count;
                strncpy(curr_doc->title, entry->d_name, MAX_TITLE_LEN - 5);
                curr_doc->title[MAX_TITLE_LEN -1] = '\0';
                strcpy(curr_doc->filename, full_path);
                doc_count++;
            }
        }
    }
    closedir(dir);
    return doc_count;
}

void free_documents(Document docs[], int doc_count)
{
    int i;
    for(i = 0; i < doc_count; i++)
    {
        free(docs[i].content);
        docs[i].content = NULL;
    }
}

int load_cranfield_trec(const char *file_path, Document docs[], int max_docs)
{
    FILE *fp = fopen(file_path, "r");
    if (fp == NULL)
    {
        return loader_err("cannot open cranfield file");
    }

    char line[2048];
    int doc_count = 0;
    int in_doc = 0;
    int in_title = 0;
    int in_text = 0;
    long len = 0;
    long cap = 0;

    while (fgets(line, (int)sizeof(line), fp) != NULL && doc_count < max_docs)
    {
        if (!in_doc)
        {
            if (strstr(line, "<doc>") != NULL)
            {
                docs[doc_count].doc_id = doc_count;
                sprintf(docs[doc_count].filename, "cran_%d", doc_count + 1);
                docs[doc_count].title[0] = '\0';
                docs[doc_count].total_terms = 0;
                docs[doc_count].unique_terms = 0;
                docs[doc_count].file_size = 0;
                cap = 1024;
                len = 0;
                docs[doc_count].content = malloc(cap);
                if (docs[doc_count].content == NULL)
                {
                    fclose(fp);
                    free_documents(docs, doc_count);
                    return loader_err("malloc fail");
                }
                docs[doc_count].content[0] = '\0';
                in_doc = 1;
                in_title = 0;
                in_text = 0;
            }
        }
        else if (strstr(line, "</doc>") != NULL)
        {
            docs[doc_count].file_size = len;
            doc_count++;
            in_doc = 0;
            in_title = 0;
            in_text = 0;
        }
        else
        {
            const char *part = NULL;
            int plen = 0;

            if (in_title)
            {
                char *end = strstr(line, "</title>");
                part = line;
                plen = end ? (int)(end - line) : (int)strlen(line);
                if (end) in_title = 0;
            }
            else if (strstr(line, "<title>") != NULL)
            {
                char *start = strstr(line, "<title>") + 7;
                char *end = strstr(start, "</title>");
                part = start;
                plen = end ? (int)(end - start) : (int)strlen(start);
                if (!end) in_title = 1;
            }
            else if (in_text)
            {
                char *end = strstr(line, "</text>");
                part = line;
                plen = end ? (int)(end - line) : (int)strlen(line);
                if (end) in_text = 0;
            }
            else if (strstr(line, "<text>") != NULL)
            {
                char *start = strstr(line, "<text>") + 6;
                char *end = strstr(start, "</text>");
                part = start;
                plen = end ? (int)(end - start) : (int)strlen(start);
                if (!end) in_text = 1;
            }

            if (part != NULL && plen > 0)
            {
                if (in_title || strstr(line, "<title>") != NULL)
                {
                    int tlen = (int)strlen(docs[doc_count].title);
                    int i;
                    for (i = 0; i < plen && tlen < MAX_TITLE_LEN - 1; i++)
                    {
                        docs[doc_count].title[tlen++] = (part[i] == '\n' || part[i] == '\r') ? ' ' : part[i];
                    }
                    docs[doc_count].title[tlen] = '\0';
                }
                if (len + plen + 2 >= cap)
                {
                    while (len + plen + 2 >= cap) cap *= 2;
                    char *new_mem = realloc(docs[doc_count].content, cap);
                    if (new_mem == NULL)
                    {
                        free(docs[doc_count].content);
                        docs[doc_count].content = NULL;
                        fclose(fp);
                        free_documents(docs, doc_count);
                        return loader_err("realloc failed");
                    }
                    docs[doc_count].content = new_mem;
                }
                memcpy(docs[doc_count].content + len, part, plen);
                len += plen;
                docs[doc_count].content[len++] = ' ';
                docs[doc_count].content[len] = '\0';
            }
        }
    }

    if (in_doc && docs[doc_count].content != NULL)
    {
        free(docs[doc_count].content);
        docs[doc_count].content = NULL;
    }

    fclose(fp);
    return doc_count;
}
