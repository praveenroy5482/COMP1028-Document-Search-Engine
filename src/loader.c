#include "search_engine.h"

// todo implement folder document loading for stage 1 text files
int load_documents_from_folder(const char *folder_path, Document docs[], int max_docs)
{
    (void)folder_path;
    (void)docs;
    (void)max_docs;
    return 0;
}

// todo implement cranfield trec document loading for stage 2 validation
int load_cranfield_trec(const char *file_path, Document docs[], int max_docs)
{
    (void)file_path;
    (void)docs;
    (void)max_docs;
    return 0;
}

// todo free dynamic content buffers inside the documents array
void free_documents(Document docs[], int doc_count)
{
    (void)docs;
    (void)doc_count;
}
