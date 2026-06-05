/*
 * Author : sai
 * Date   : 13/10/25
 * File   : save_database.c
 *
 * Project : InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
 *
 * Description:
 *   Serialises the entire in-memory inverted index to a human-readable text
 *   file using a structured line format:
 *
 *     [bucket_index]
 *     Word is [word]  :  file count is N file(s)  :
 *       file is [filename] --- word count is M
 *       ...
 *
 * Audit fixes applied:
 *   1. scanf("%s", file_name) replaced with scanf("%63s", file_name).
 *      The FNAME_SIZE buffer is 64 bytes; an unguarded %s could overflow it.
 *
 *   2. fopen() return value checked.  The original called fprintf and fclose
 *      on an unchecked FILE* — if the path was invalid or the filesystem was
 *      read-only, both operations would dereference NULL.
 *
 *   3. write_databasefile signature corrected from FILE **databasefile to
 *      FILE *databasefile.  The original header declared FILE** but the body
 *      called fprintf(databasefile, ...) treating it as FILE* — a type
 *      mismatch that is undefined behaviour.  Every call site already passed
 *      a plain FILE*, so the fix is simply removing the extra indirection.
 */

#include "inverted_index.h"

/*
 * save_database
 *
 * Prompts for a filename, opens the file for writing, then serialises all
 * non-empty hash buckets.
 *
 * Returns SUCCESS or FAILURE.
 */
int save_database(Wlist *head[])
{
    char file_name[FNAME_SIZE];

    printf("Enter the filename to save the database: ");
    scanf("%63s", file_name);   /* width guard: FNAME_SIZE - 1 = 63 */

    FILE *fptr = fopen(file_name, "w");
    if (fptr == NULL)
    {
        printf("Error: could not open '%s' for writing: %s\n",
               file_name, strerror(errno));
        return FAILURE;
    }

    int i;
    for (i = 0; i < HASH_SIZE; i++)
    {
        if (head[i] != NULL)
            write_databasefile(head[i], fptr);
    }

    fclose(fptr);
    printf("Database saved successfully to '%s'.\n", file_name);
    return SUCCESS;
}

/*
 * write_databasefile
 *
 * Writes every Wlist node in the chain starting at `head` to `databasefile`,
 * along with its full Ltable chain.
 *
 * Signature fix: parameter changed from FILE **databasefile to FILE *databasefile.
 * The double-pointer was never dereferenced correctly in the original — fprintf
 * was called with the double-pointer value directly (UB).
 */
void write_databasefile(Wlist *head, FILE *databasefile)
{
    while (head != NULL)
    {
        int index = hash_function(head->word);

        fprintf(databasefile,
                "[%d]\nWord is [%s]  :  file count is %d file(s)  :",
                index, head->word, head->file_count);

        Ltable *ltable_ptr = head->Tlink;

        while (ltable_ptr != NULL)
        {
            fprintf(databasefile,
                    "  file is [%s] --- word count is %d",
                    ltable_ptr->file_name, ltable_ptr->word_count);
            ltable_ptr = ltable_ptr->table_link;
        }

        fprintf(databasefile, "\n");
        head = head->link;
    }
}
